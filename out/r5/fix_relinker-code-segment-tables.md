### What
<!-- New tool or workflow change? Say who uses it and for what task. Give one example with the input, steps and result in Tested. -->
OpenSSL's `nistz256` assembly (P-256) keeps a 151,552-byte table of curve points in the code segment, between functions. The relinker takes data there as a table only within 64 KB of the next unwind function, only when the function right before it loads its address, and never in the last gap of the segment. It reads this table as instructions and refuses the image with `Forbidden syscall instruction` or `Unsupported 0F 79 opcode without SSE4A prefix`. A title with this OpenSSL code linked in would fail to relink this way. No title is confirmed to contain this table; #7547 (`ubiservices.prx`) is only a similar case that is handled already.

In images without `PT_SCE_DYNLIBDATA`, the relinker now also takes a range outside the unwind functions as data when:

- a fully decoded function loads its address with `LEA`, and nothing branches to it;
- every path followed from that address ends at an invalid instruction, with no return, jump, call, system call or interrupt on the way. Having no unwind entry is not enough;
- it holds no recognisable system call stub.

The range ends at the next address that an unwind function, branch, RIP-relative operand, relocation, dynamic symbol or entry point names, so the code after a table is still scanned and converted. Only gaps that are refused today are looked at. The remaining gaps are in the debt fragment.

### Tested
<!-- OS, title or homebrew, what was checked. "Not tested" is a valid answer. A performance change: the summary lines of main and of this PR from the same machine and scene, with the traces attached, captured as the Performance report issue form describes. -->
Linux x86-64, GCC 13, relinker-only Release build of `main` (41bdba9fe8d) and of this change.

- `code_segment_tables` (new, about 1 s, small synthetic images as executable and as guest module, for Linux, Windows and macOS output): tables over 64 KB, read by another function, in the last gap and with a decodable start, which stay unchanged while the code after them is converted. Stubs without unwind info that hold a system call are still refused and an `EXTRQ` stub is still converted, also right after a table and in the last gap. Fails on `main`, passes here, 25 runs in a row and once under ASan and UBSan. Removing the evidence rule, the end of the range, the branch check, the stub check, the symbols or the relocations each makes it fail.
- `ctest --test-dir build`: 1401 of 1401 tests pass here and 1400 of 1400 on `main` (10 of those needed a git checkout and were rerun from one).
- `relinker` from `main` and from this change on 606 files (Ubuntu system libraries with an entry point filled in, and test images built from OpenSSL objects), 7 option sets each: all 2,614 conversions that succeed on `main` give byte-identical output. 20 that `main` refuses now succeed, all of them on images with this table or a synthetic one (Ubuntu's `libcrypto.so.3` among them). The other 1,608 are refused by both.
- Unwind entries of 60 of those libraries hidden at random from the new function, half and then 90% of them, twice each, with every gap looked at: no hidden function was taken as data in 256,257 cases.
- A large image that is refused either way can take longer to refuse (`liblldb-18`: 0.9 s to 13.6 s). An OpenSSL test image that relinks on `main` took 0.24 s and 0.23 s.
- `x86_64-w64-mingw32-g++-posix` and `clang++-18` with `-fsyntax-only` on the changed sources.

Merged locally with `main` at `d4408d3655`, which includes #32089: no conflicts, and all 1401 relinker tests pass.

Not run: Windows, macOS, a console, any title.

### Checklist
<!-- Rules behind each item: https://github.com/boykopovar/AnyPS5/blob/main/CONTRIBUTING.md -->
- [x] Based on current `main`; no other open PR implements the same functions
- [x] One topic per PR; follow-ups go in a new PR
- [x] No comments in code except [technical debt](https://github.com/boykopovar/AnyPS5/blob/main/docs/dev/CONVENTIONS.md) and the licence notice of code adapted from upstream (see AGENTS.md)
- [x] Unimplemented paths throw (`NotImplemented_nid_no_patch`); silent stubs are listed under Silent stubs in their library's [technical debt](https://github.com/boykopovar/AnyPS5/tree/main/docs/dev/debt) file
- [x] No notes, investigation `.md` files or images added to the repository (attach them to this PR)
- [x] New third-party code is a submodule built from source
- [x] Generic behaviour, not specific to one title
- [x] Depends on: none <!-- #PR, or none -->
- [x] Fixes: none <!-- issue it closes as Fixes #N, or none -->
- [x] Unblocks: none <!-- title ID and Game bring-up discussion, e.g. PPSA01325 #3232, or none -->
- [x] GPUs tested: n/a <!-- for AGC, shader recompiler or VideoOut changes: vendor, model, driver and OS of each GPU the GPU tests ran on; otherwise n/a -->
- [x] AI-assisted: yes <!-- yes / no -->

<sub>Written with Claude Opus 5.6 (Claude Code).</sub>

Signed-off-by: Arnav Bule <94260402+GODOSTROYER@users.noreply.github.com>
