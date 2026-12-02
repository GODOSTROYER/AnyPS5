# Status: review of boykopovar/AnyPS5#21776 (paused)

About 40% complete.

## Steps
- Merge: done. PR head `d0ac694b30` merges cleanly into upstream main `fc294cbbb5`.
- Build of the merge (Release, `-DBUILD_TESTING=ON`): stopped by the pause at step 9676 of 12971. Main is not built yet.
- ctest on the merge and on main: not run.
- GPU-focused tests with validation: not run. Prepared: Mesa 25.2.8 lavapipe (llvmpipe, subgroup size 8) and Khronos validation layer 1.4.335, built from source. The loader log shows it inserting the layer. `agc_driver_waterfall_images` skips on a subgroup smaller than 32, so on lavapipe it will skip.
- The three checks on the merge: done, all pass.
  - `tools/check_conventions.py`: all checks passed.
  - `tools/debt_fold.py --check`: exit 0.
  - `core/libs/tests/test_public_headers.py --audit-only`: exit 0 (413 libraries, 35101 exports).
- Review: done. The IR fold in `ResourceTracker.cpp` is clean. Two findings, both checked against the code:
  1. `ResourceMaterializer.cpp:1187`: `LaneRecords` reads guest memory directly instead of through `ReadRuns`, which every other column uses (8-dword descriptor scope, retry loop, `wordsRead` accounting). Fix: `ReadRuns(runs, read, column.dwordCount)`.
  2. `ResourceMaterializer.cpp:2443`: the `LaneModes` check skips `NullCode` keys. Null and inactive lanes take the `invalid` switch branch while the other lanes run the implicit-LOD sample, so a quad that mixes them samples in non-uniform control flow. Fix: count those lanes in the check, or name the case in the debt fragment.
- Comment: drafted, not posted.

## Blockers
- Posting: this session has only read access to boykopovar/AnyPS5. Attaching it with write access (needed for `gh pr comment`) was denied, so the comment can't be posted from here without the user's approval.
- The fleet pause.

## Next step
1. Resume the merge build (ccache).
2. Build main.
3. Run full ctest on both.
4. Run the focused GPU tests with validation on both and compare the `VUID-` errors.
5. Fill in the draft comment and post it.
