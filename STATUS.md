# Status: review of boykopovar/AnyPS5 PR 28057 (paused)

Completion: about 45%

PR head `f5ea642` is merged locally into upstream main `fdf873a7d2` as the local branch `review-merge` (merge commit `223eaea75f`, in /home/user/anyps5).

| Step | State |
| --- | --- |
| Build (Release, BUILD_TESTING=ON, Ubuntu 24.04.5, GCC 13.3.0) | Paused at step 10767 of 12969. Resumes incrementally. |
| ctest on the merge | Not run |
| ctest on main | Not run |
| check_conventions.py | Passed |
| debt_fold.py --check | Passed |
| test_public_headers.py --audit-only | Passed (413 libraries, 35101 exports) |
| Review | Done: no findings |
| Comment | Not posted. Draft below. |

## Review notes

- The cited FreeBSD 11.4 `kern_fsync` (vfs_syscalls.c L3097-3137) only asks for `CAP_FSYNC`, so a read-only descriptor can be synced, as the PR says.
- The new tests fail on main, where `RefuseArchivedFile` throws `NotImplemented`.
- The placeholder descriptor is backed by `/dev/null`, and host `fsync` on it fails with `EINVAL` on Linux, so the new early `return 0` is needed and is tested.
- The `fopen` stream gives a materialized descriptor, so the test also covers the second half of the new condition.
- The change follows the AGENTS.md rules and the debt fragment format.

## Blockers

- Posting the comment needs push access to boykopovar/AnyPS5. My request for it was refused, and this session has read access through git only.
- The ctest results are still needed.

## Draft comment

> Tested `f5ea642` merged into main, with the whole ctest suite on Linux (Ubuntu 24.04, GCC 13.3, Release): N/M passed; the failing tests also fail on main: …. `check_conventions.py`, `debt_fold.py --check` and `test_public_headers.py --audit-only` pass on the merge.
>
> Review: no findings.

## Next step

1. Finish the build.
2. Run ctest on `review-merge`.
3. Check out upstream main, rebuild incrementally and run ctest again.
4. Compare the failures, fill in the draft, and post it once access is granted.
