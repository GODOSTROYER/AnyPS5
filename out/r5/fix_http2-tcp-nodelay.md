### What
<!-- New tool or workflow change? Say who uses it and for what task. Give one example with the input, steps and result in Tested. -->
HTTP/2 downloads and small HTTPS requests made through `sceHttp2*` spend much of their time idle. The responses are correct, only slow.

`sceHttp2` writes each HTTP/2 frame and TLS record to the socket separately, and leaves Nagle's algorithm on. The second of two small writes then waits until the server acknowledges the first, and a server that delays its ACKs holds it for about 40 ms on Linux. A download sends two small window updates for every half window it reads, so it stalls there again and again. An `strace` of main shows two 42-byte sends, no data for about 42 ms, then the next half window.

The fix sets `TCP_NODELAY` on the socket before it connects, as the client in nghttp2's [tutorial](https://github.com/nghttp2/nghttp2/blob/85e300c79fb6dbcfa9c1013215c8710c1c2cd3d2/doc/sources/tutorial-client.rst) does. If the host refuses the option the request carries on, because the connection works without it.

Any https request can meet this; the large effect needs a request template with HTTP version 3 and a server that picks `h2`. I have no trace of a title that was held up by it. What option the console sets on its own sockets is not measured, and the debt entry says so.

### Tested
<!-- OS, title or homebrew, what was checked. "Not tested" is a valid answer. A performance change: the summary lines of main and of this PR from the same machine and scene, with the traces attached, captured as the Performance report issue form describes. -->
Ubuntu 24.04 x86-64, GCC 13.3.0.

- New test `guest_http2_connection_nodelay` reads the option from the socket at the moment of connecting, for http and https. It uses no timing. On main it aborts with "a connection sends small writes without waiting for an ACK"; with the change it passes, also 25 times in a row and once under AddressSanitizer and UBSan.
- `ctest --test-dir build -R guest_http2`: 38 of 38 pass with the change. On main the same 38 pass except the new one.

Request times, main and this change, same client and server. This is one Linux machine with the two ends in separate network namespaces, joined by a TUN link that adds the delay, so both ends run the normal kernel TCP. The server is a small Python HTTP/2 server. Times are lowest to highest, 5 runs at 20 ms and 3 runs elsewhere. It is not a title trace, so there is no `trace_digest` summary.

| Round trip | Request | main | this change |
|---|---|---|---|
| 10 ms | GET 5 MB, HTTP/2 | 1.83 to 8.68 s | 1.08 to 1.71 s |
| 10 ms | POST 200 bytes, HTTP/2 | 0.16 to 0.17 s | 0.06 s |
| 20 ms | GET 5 MB, HTTP/2 | 7.15 to 7.26 s | 2.04 to 2.75 s |
| 20 ms | POST 200 bytes, HTTP/2 | 0.22 to 0.24 s | 0.09 to 0.11 s |
| 20 ms | POST 3 MB, HTTP/2 | 2.08 to 2.09 s | 1.24 s |
| 50 ms | GET 5 MB, HTTP/2 | 12.65 to 12.68 s | 4.96 to 5.06 s |
| 50 ms | POST 200 bytes, HTTP/2 | 0.40 to 0.41 s | 0.21 to 0.22 s |
| none added | GET 5 MB, HTTP/2 | 6.13 to 6.90 s | 0.16 to 0.23 s |

The last row has no added delay and is not representative of what a player gains. The gain depends on the round trip and on how long the server delays its ACKs. After the change the 5 MB download time scales with the round trip, so no fixed stall is left and joining frames into fewer writes was not needed.

Not run: Windows, macOS, a console, a title.

`tools/pr_overlap.py --branch`, 24 Dec 2026, on `e354c91fcf` with `main` at `d4408d3655`, 859 open PRs: no line conflicts and no shared exports. It could not compare #16231 and #32343, which conflict with `main` themselves. I checked both by hand: neither edits `Transport.cpp`, and neither gets a new conflict from this change.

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
