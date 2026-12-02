# Status: review of boykopovar/AnyPS5 #28321 (paused)

Completion: about 35%.

## Steps

| Step | State |
|---|---|
| Fetch PR head `633e9ed502`, merge into upstream main `fc294cbbb5` | Done, clean merge (local `merge28321` = `7cd47f4414`) |
| Full build, main (Release, `-DBUILD_TESTING=ON`) | Paused at 6237/12969 steps, 0 failures |
| Full build, merge | Not started |
| ctest, main and merge | Not run |
| GPU procedure (lavapipe + validation layer 1.4.335 built from source) | Environment ready; focused tests not run |
| `tools/check_conventions.py` on merge | Passed |
| `tools/debt_fold.py --check` on merge | Passed (rc 0) |
| `core/libs/tests/test_public_headers.py --audit-only` on merge | Passed (413 libraries, 35101 exports) |
| Diff review | Mostly done; main finding still needs an experiment |
| Comment | Not drafted, not posted |

## Results so far

**Overlap with #28090:** #28090 and #28321 each merge cleanly into main, but conflict with each other in `ShaderResources.cpp` and `tests/execution/ImageTable.cpp`. Both remove the same `addSamplerTable` border rejection, so they are alternative fixes:
- #28321 swaps the driver sampler's border variant for each paired image.
- #28090 adds a fifth integer-border element to each table entry (ImageTableAbi v5) and picks it in SPIR-V from the image's numeric class.

**Main lead (unverified):** the `imageSamplers` masks index only direct S# (`GuestSamplers`) positions. If so, `pairSamplerBorderClass`'s `tableEntry` branch never runs for real sampler-table entries, and table border S#s keep the float border with integer T#s. The new test samples only inside the image, so it can't detect this. An experiment patch to check it is ready locally.

**Minor:** the PR adds two code comments, which AGENTS.md forbids.

**Excluded:** points CodeRabbit already raised on #28321.

## Blockers

- This session has only read access to boykopovar/AnyPS5. Push access, which `gh pr comment` needs, was denied by the permission check, so the comment can't be posted from here without the user's approval.
- The requested push of this file to `fleet-status/peer-28321` was not done. This session may push only to its designated branch without the user's explicit permission.

## Next step on resume

1. `cmake --build build --parallel 4` in `/home/user/review`.
2. Full ctest and focused `agc_driver_image_table` GPU runs with validation, on main.
3. Rebuild on `merge28321` and repeat step 2.
4. Run the experiment.
5. Draft the comment.
