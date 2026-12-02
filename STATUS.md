# PR 28046 peer review status (boykopovar/AnyPS5, "fix(libSceAjm.native): decode the whole input of a PS5 Opus run job")

Completion: about 45% of the brief. Paused.

## Steps

| Step | State |
|---|---|
| Merge PR head `256b5f3322` into upstream main `fc294cbbb5` | Done: local merge `11f73b2baf`, branch `review-merge` |
| Build (Release, `-DBUILD_TESTING=ON`, Ubuntu 24.04, GCC 13.3, Ninja, ccache) | Stopped by the pause at step 11340 of 12969, with no compile failures so far |
| ctest on the merge | Not run |
| ctest on main | Not run |
| `tools/check_conventions.py` | Passed |
| `tools/debt_fold.py --check` | Passed |
| `core/libs/tests/test_public_headers.py --audit-only` | Passed (413 libraries, 35101 exports) |
| Review | Mostly done: one finding verified, one candidate still to check |
| Comment | Not posted; a draft is below |

## Review so far

1. Verified, minor, in the PR description only: it says `OPUS_STEREO` is "the existing two-packet stereo vector". The vector holds four length-prefixed packets of 960 samples each (70, 63, 68 and 67 bytes, TOC 0x7C). `TestOpusWholeInput` counts the packets itself, so the test code is correct.
2. Candidate, not yet verified: the `|| Resampling(instance)` exception at `Ajm.cpp:1486` keeps resampling Opus instances at one packet per job.
   - The PS5 ATRAC9 path (`Ajm.cpp:907`) has no such exception.
   - The PR's stated reason is the `TestResampleOpus` assertion `decimated.afterFirstJob.samples == 2`, not a console measurement.
   - Next: remove the exception, see which assertions fail, then keep the finding or drop it.

The existing reviews (three approvals, one of which includes a negative control, plus tester comments and a bot walkthrough) do not raise either point.

## Blocker

Posting the comment needs write access to boykopovar/AnyPS5. The auto-mode permission check denied `add_repo` with write access, and `gh` gets HTTP 403 on that repository. The user has to allow it, or post the comment themselves.

## Next steps

1. Finish the build.
2. Run ctest on the merge.
3. Check out upstream main, rebuild it and run ctest there.
4. Compare the failures between the two runs.
5. Optionally verify candidate 2.
6. Post the comment once write access is granted.

## Draft comment (not posted)

> Tested `256b5f3322` merged into main (`fc294cbbb5`), with the whole ctest suite on Linux (Ubuntu 24.04, GCC 13.3, Release): N/M passed; the failing tests also fail on main: <list>. `tools/check_conventions.py`, `tools/debt_fold.py --check` and `core/libs/tests/test_public_headers.py --audit-only` pass.
>
> Review: no findings in the code. One small correction to the description: `OPUS_STEREO` holds four 960-sample packets (70, 63, 68 and 67 bytes), not two; `TestOpusWholeInput` counts them, so the test itself is right.
