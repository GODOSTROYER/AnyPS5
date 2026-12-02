# Status: review of boykopovar/AnyPS5 PR #28590 (paused)

Completion: about 40% of the brief.

## Steps
- Merge: done. PR head `22f2bcf5c0` merged cleanly into upstream main `fc294cbbb5` (local branch `review-28590`).
- Build (Release, `-DBUILD_TESTING=ON`, GCC 13.3, Ubuntu 24.04): merge build paused at about 1,000 of 12,971 steps; main build not started.
- ctest on the merge and on main: not run.
- GPU run with validation: not run. Setup is done: lavapipe (Mesa 25.2.8) and Khronos validation layer 1.4.363.1 built locally.
- The three checks on the merge: done.
  - `check_conventions.py`: 0 errors, 1 warning (`debt-length`, 1360 characters).
  - `debt_fold.py --check`: pass.
  - `test_public_headers.py --audit-only`: pass (413 libraries, 35101 exports).
- Review: done. No correctness bugs found in the driver/recorder or SPIR-V code. Three verified findings:
  1. The debt entry `agc-merge-kill-sample-count.md:9` is over the 1000-character limit.
  2. In `PackedUnorm4444PartialWrite.cpp:571-573`, the GPU-dump half of the test returns 0 and passes when the dump block is refused, even with `ANYPS5_REQUIRE_VULKAN`. That also skips the check that samples drawn before counting started are dropped.
  3. The `ENVIRONMENT.md:665` row for `APS5_TRACE_SHADER_SAMPLES` says each line has a dump address; CPU-total lines have none, and the row leaves out the 8-program cap.
- Comment: drafted, not posted.

## Blockers
- Posting needs GitHub API access to boykopovar/AnyPS5. Attaching it with push access was denied by the permission classifier.
- Paused on request.
