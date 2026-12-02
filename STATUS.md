# Status: boykopovar/AnyPS5 PR 24572 (paused)

Completion: about 35% of the brief.

| Step | State |
|---|---|
| Fetch PR head 72fa74750e, merge into upstream main fc294cbbb5 | Done, clean (local merge 19f756cb0f, not pushed) |
| Release build with -DBUILD_TESTING=ON | Paused at step 6344 of 12969 |
| Full ctest on the merge and on main | Not run |
| GPU validation runs (lavapipe + validation layer 1.4.335 built from source) | Layer ready; tests not run |
| check_conventions.py | Exit 0; one warning about the length of the fix-stencil-replay-multisample.md debt entry, which was already too long on main |
| debt_fold.py --check | Exit 0 |
| test_public_headers.py --audit-only | Pass (413 libraries, 35101 exports) |
| Code review | Mostly done, no verified findings yet; mutation checks on the new tests not run |
| Comment | Not drafted, not posted |

Relation to PR 24735: it is stacked on 24572. It merges the 24572 branch up to 4a3fd665, but not the four test commits after that.

Review notes:
- The CPU reads of the records and the record count go through the flush hook, the same as the existing CPU path.
- The captured-records path never carries stencil-export draws, so the new Require there is unreachable.
- The overflow guard matches the direct-draw check.
- Moving NoteDepthSurfaceWrite only drops the mark on paths that draw nothing.
- The debt fragment matches the code.
- Left out because earlier reviews already raised them: strip faceDynamic parity, the replay work budget, no-primitive depth marking, and the CPU-read sync question.

Blocker: the session's permission check refused push access to boykopovar/AnyPS5, so this session cannot post the PR comment.

Next step:
1. Resume the build with `cmake --build build --parallel 4`.
2. Run ctest on the merge.
3. Check out main in the same tree, rebuild incrementally, and run ctest again.
4. Run the focused GPU tests with validation on both.
5. Run the mutation checks.
6. Draft the comment.
