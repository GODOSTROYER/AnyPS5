# Status: #28556, #28572, #28551, #28552 (paused)

Completion: about 45%. Reviews, the three checks and fix commits are done. Builds and tests are incomplete, and no comments are posted.

Environment: Ubuntu 24.04.5, GCC 13.3.0, Release with `-DBUILD_TESTING=ON`, 4 cores. Upstream main is `fc294cbbb5`.

Overall:
- **Main build:** stopped at 7641/10020 steps (second ninja pass, after 2950/12968 in the first). Paused, and resumable.
- **ctest:** not run yet on main or on any PR merge. There are no test numbers.
- **pr_overlap.py:** blocked for all four PRs, because it needs GitHub API access to boykopovar/AnyPS5, which this session does not have.
- **Comments:** blocked for all four PRs. Attaching boykopovar/AnyPS5 with write access was refused by the auto-mode classifier, so none are posted or drafted.

| PR | Branch | Head (local / remote) | Build + ctest (merge) | check_conventions / debt_fold --check / headers audit | pr_overlap | Review | Fixes | Comment |
|---|---|---|---|---|---|---|---|---|
| #28556 | chore/nkwebkit-name-unknown-exports | 589e041d5d / 36050540b3 | not run | pass / pass / pass | blocked | done | 589e041d5d, local, not pushed | not posted |
| #28572 | upstream/nkwebkit-named-curl-helpers | ade41acb54 / c262ff733f | not run | pass / pass / pass | blocked | done (own commits only) | 2d1301ee61 + merge ade41acb54, local, not pushed | not posted |
| #28551 | feat/opusdec-multistream | e61157cf51 / e61157cf51 | not run | pass / pass / pass | blocked | done | e61157cf51, pushed | not posted |
| #28552 | feat/icu-resource-tracer-uprv-free | a4c1e702e4 / a4c1e702e4 | not run | pass / pass / pass | blocked | done | none | not posted |

## Findings

### #28556

- **Debt provenance.** None of the 78 renamed NIDs is in the pinned aerolib.csv@2883963a or ps5rs nids.csv@2304be51. The "Additional callable exports" entry names these as the source of its identified names.
- **Fix.** 589e041d5d adds a debt entry saying the NID match is the only evidence for these names.
- **Verified.** All 78 NIDs recompute correctly.

### #28572

- **Weak tests.**
  - The curl enum test compared results with the header's own enumerators.
  - The operator test could not tell `fastMalloc` from `std::malloc`.
- **Fix.** 2d1301ee61 adds `static_assert`s of the WebCore enum values, checks `fastMallocSize`, and frees across the MediaTimeRange operators and `fastMalloc`/`fastFree`.
- **Merge.** ade41acb54 carries #28556 into this branch.
- **Owner's call.** Duplicate enum types, and fast-allocated operators now spread over three files.

### #28551

- **Debt wording.** The debt fragment called NID `ewfq1d5iJhU` "the SHA-1 of this name". It is derived from the SHA-1 of the name plus the NID suffix.
- **Fix.** e61157cf51.
- **Owner's call.** Commit 5cb1f05c5d's message still says "initialize contexts", which a1bfd801b0 undid.

### #28552

- **No findings in the PR.**
- **Owner's call:**
  - `uenum_close` still frees through the guest `free` rather than `uprv_free`; that code was there before this PR.
  - Whether `uprv_free` belongs in `Configuration.cpp` instead of its own file.

## Next step

1. Resume the main build.
2. Run `pipeline.sh`. It runs ctest on main, then a merge build and ctest per PR.
3. Push 589e041d5d and ade41acb54 as fast-forwards if the tests pass.
4. Draft the comments for the owner to post.
