### What
<!-- New tool or workflow change? Say who uses it and for what task. Give one example with the input, steps and result in Tested. -->
A title that has more than about ten `sceHttp2*` requests looking up a host at the same time gets a `NotImplemented` exception ("host DNS worker queue exhausted") on a valid request. All lookups in the process shared two threads and a queue of eight, whatever request limit the title passed to `sceHttp2Init`.

Two other effects had the same cause:

- A request that was aborted or timed out kept its place in the queue. Retrying a server whose name does not resolve could fill the queue with one request at a time.
- Two names that get no DNS answer held both threads, so requests to healthy servers waited until the system resolver gave up on them, 10 seconds here.

The change:

- Lookup threads start on demand, up to 64, and further lookups wait in the queue instead of throwing. Every waiting lookup belongs to a live request. The largest request limit recorded for a title is 32, so 64 leaves room for as many abandoned lookups again.
- A lookup that has not started is dropped when its request stops waiting for it.
- An IP literal, or a name that `ANYPS5_DNS_OVERRIDE` maps to an address, resolves on the caller's thread.

Error codes, retries and timeouts are unchanged. A lookup already inside the system resolver still can't be cancelled, so with 64 of those a new name waits until one returns. Library unload and process exit still wait for the slowest running lookup, as before; the debt entry now says how long that is.

I have no trace of a title that reached the limit. Parallel downloads at startup, or retries while DNS is down, are the likely ways.

### Tested
<!-- OS, title or homebrew, what was checked. "Not tested" is a valid answer. A performance change: the summary lines of main and of this PR from the same machine and scene, with the traces attached, captured as the Performance report issue form describes. -->
Ubuntu 24.04 x86-64, GCC 13.3.0.

Five new tests, `guest_http2_lookups_*`, hold lookups on a gate through the existing lookup hook, so none of them depends on a delay or on real DNS. All five fail on main and pass with the change, 50 times in a row each. The five also pass under ThreadSanitizer (5 runs each) and once each under AddressSanitizer and UBSan, with no reports; only libSceHttp2 and the test were instrumented.

| Test | What it covers |
|---|---|
| `burst` | 80 requests at once all complete, and never more than 64 lookups run |
| `abort` | 20 aborts and retries of one blocked name all start |
| `abandoned` | an aborted request's queued lookup never runs, a later one does |
| `stalled-hosts` | a request to another host completes while two names are blocked |
| `literal` | a request to an IP address completes while all 64 threads are blocked |

Undoing one part at a time is caught: two threads again fails all five; literals through the queue fails `literal`; keeping abandoned lookups fails `abandoned`; the old queue limit fails `burst` and `abandoned`.

`ctest --test-dir build -R guest_http2`: 42 of 42 pass with the change. On main the same 42 pass except the five new ones.

The same client program against a local DNS and HTTP server:

| Case | main | this change |
|---|---|---|
| 16 requests at once, DNS answers in 20 ms | 6 throw | all complete |
| 32 requests at once to an IP address | 2 to 7 throw | all complete |
| Healthy host while two names get no answer | 10.01 s | 0.05 s |
| 14 aborts and retries of an unanswered name | the last 4 throw | none throw |
| Process exit after 9 aborted lookups | 10.1 s | 10.4 s |

`x86_64-w64-mingw32-g++-posix -fsyntax-only` accepts the changed source and the test. Not run: Windows, macOS, a console, a title.

`tools/pr_overlap.py --branch`, 24 Dec 2026, on `b5c1807877` with `main` at `d4408d3655`, 859 open PRs: no line conflicts and no shared exports. It could not compare #16231 and #32343, which conflict with `main` themselves. I checked both by hand: neither edits `Transport.cpp`, and neither gets a new conflict from this change.

### Checklist
<!-- Rules behind each item: https://github.com/boykopovar/AnyPS5/blob/main/CONTRIBUTING.md -->
- [x] Based on current `main`; no other open PR implements the same functions
- [x] One topic per PR; follow-ups go in a new PR
- [x] No comments in code except [technical debt](https://github.com/boykopovar/AnyPS5/blob/main/docs/dev/CONVENTIONS.md) and the licence notice of code adapted from upstream (see AGENTS.md)
- [x] Unimplemented paths throw (`NotImplemented_nid_no_patch`); silent stubs are listed under Silent stubs in their library's [technical debt](https://github.com/boykopovar/AnyPS5/tree/main/docs/dev/debt) file
- [x] No notes, investigation `.md` files or images added to the repository (attach them to this PR)
- [x] New third-party code is a submodule built from source
- [x] Generic behaviour, not specific to one title
- [x] Depends on: none
- [x] Fixes: none
- [x] Unblocks: none
- [x] GPUs tested: n/a
- [x] AI-assisted: yes

<sub>Written with Claude Opus 5.6 (Claude Code).</sub>

Signed-off-by: Arnav Bule <94260402+GODOSTROYER@users.noreply.github.com>
