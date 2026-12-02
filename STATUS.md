# Status: review of boykopovar/AnyPS5 PR 27947 (paused)

Completion: about 35% of the brief.

| Step | State |
|---|---|
| Fetch PR head `0a8d778a10`, merge into upstream main `fc294cbbb5` | Done (clean merge, 3 files, +78/-10) |
| Release build with `-DBUILD_TESTING=ON` (GCC 13.3.0, Ubuntu 24.04) | Configured; merge build stopped at 6211/12969 steps by the pause |
| Full ctest on the merge | Not run |
| Full ctest on main | Not run |
| GPU validation tests | Not run. Lavapipe (Mesa 25.2.8) is installed. A validation layer 1.4.363 source build was started (the Ubuntu layer is 1.3.275, older than the 1.4.335 minimum, and the LunarG hosts are blocked) and stopped by the pause |
| `check_conventions.py`, `debt_fold.py --check`, `test_public_headers.py --audit-only` on the merge | Done: all three pass |
| Code review | Done. One candidate finding, not yet verified by experiment: `DirectSampler` (ResourceTracker.cpp:2476-2484) always passes `sampleAdjust=false`. So an `image_sample_a` whose S# comes from an SRT-evaluable heap offset, with a ballot ORed into dword 3, may now be planned through a sampler table instead of direct |
| Comment | Not posted; draft is waiting on test numbers |

## Blockers
- Posting the comment needs GitHub write access to boykopovar/AnyPS5. The push-access `add_repo` request was denied by the session's permission classifier.
- The builds are paused.

## Next steps
1. Resume both builds.
2. Run the full ctest on the merge, then the focused GPU tests with validation.
3. Verify the candidate finding by experiment.
4. Rebuild on main and repeat the tests.
5. Finish the comment and post it once write access is sorted.
