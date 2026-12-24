# AnyPS5: finish #28576 and #28525 (laptop, 24 Dec 2026)

Work in `Z:\Projects\Codecaps\savedata-windows-test\AnyPS5` with my primary GitHub account. Don't change code and don't push. If a step fails, stop that PR, show me the output, and carry on with the other PR.

## Step 0: fetch and check the heads
1. Run `git fetch https://github.com/GODOSTROYER/AnyPS5 notes/upstream-bodies`. Save `out/28576.md`, `out/28525.md` and `out/reply-28576.md` from FETCH_HEAD to `..\ub\` as UTF-8 without a BOM. Use Python, never PowerShell `>`.
2. Run `gh pr view <PR> --repo boykopovar/AnyPS5 --json headRefOid,isDraft` for both PRs. #28576 must start with `5204008062`, and #28525 must start with `ab4d655ace`.

Use a separate worktree and build directory for each revision you build. Use WinLibs GCC 15.2, Release, and `-DBUILD_TESTING=ON`. BUILD.md has the setup.

## Step 1: #28576 on real Windows
1. Check out `5204008062` and configure it.
2. Build `host_thread_local_tests`, `host_thread_local_unload_tests`, `host_thread_local_exit_tests`, `libc_host_thread_local_fls_retry_tests`, and the five test targets behind `jsc_wtf_json_escape`, `jsc_wtf_atom_string`, `jsc_wtf_text_break`, `jsc_wtf_stack_trace` and `jsc_wtf_temporary_file`.
3. Run `ctest --test-dir <build> -V -R "^(host_thread_local|libc_host_thread_local_fls_retry|jsc_wtf_(json_escape|atom_string|text_break|stack_trace|temporary_file))"`.
4. If everything passes:
   - In `28576.md`, add a line with the real Windows result (Windows build, compiler, passed count). Correct the "not been run on real Windows" and "Not run" sentences to match what was run.
   - In `reply-28576.md`, replace the last paragraph with one sentence giving that result.
5. If something fails, don't edit or post anything for #28576. Show me the failure.

## Step 2: publish #28576
1. `python tools/check_conventions.py --title "feat(jsc): implement WTF text, atom string, stack trace and temporary file exports" --body ..\ub\28576.md` must pass.
2. `gh pr edit 28576 --repo boykopovar/AnyPS5 --body-file ..\ub\28576.md`
3. `gh pr comment 28576 --repo boykopovar/AnyPS5 --body-file ..\ub\reply-28576.md`
4. `gh pr edit 28576 --repo boykopovar/AnyPS5 --add-reviewer oneandonlydean,MarcZX10`

## Step 3: #28525 on the RTX 4060
Run the same tests on two revisions: `main` at `69a2b3b787` and the PR at `ab4d655ace`.
1. Set `ANYPS5_REQUIRE_VULKAN=1`, `ANYPS5_NO_SHADER_CACHE=1`, `VK_INSTANCE_LAYERS=VK_LAYER_KHRONOS_validation` and `VK_LOADER_DEBUG=layer`. The validation layer must be 1.4.335 or newer.
2. In each build, build the targets behind the pattern below, then run it and save the full log:

```
ctest --test-dir <build> -V -R "^(agc_driver_(flat_|lds_|mubuf_load_lds|global_atomics|divergent_device_atomic_barrier|narrow_subgroup|spanned_ballot_sequence|split_wave_groups|wave32_subgroup|wave64_span_read_lanes|runtime_buffer_spans|read_first_lane_shared_subgroup)|agc_spirv_branch_targets|agc_spirv_lds_atomic_lock|agc_subgroup_barrier|agc_shader_spanned_shuffle_memory|spanned_uniformity)"
```

`main` has 94 of these tests. The PR has 95, because it adds `agc_driver_flat_only_lds_wave_scope`.
3. For each log, check all of these:
   - It contains `Insert instance layer "VK_LAYER_KHRONOS_validation"`.
   - It doesn't contain `was not found but was requested by env var VK_INSTANCE_LAYERS`.
   - The device is the RTX 4060.
   - Count the passed, failed and skipped tests, and the distinct `VUID-` errors.

## Step 4: publish #28525
Only if the PR has no failure that `main` doesn't have, and no new `VUID-` error:
1. In `28525.md`, replace the "Still to do on this revision" paragraph with the real result for both revisions: counts, skips, `VUID-` errors, driver, Windows build and layer version. Update the `GPUs tested` line to this revision.
2. `python tools/check_conventions.py --title "fix(shader): give programs that write LDS only through flat accesses a wave LDS scope" --body ..\ub\28525.md` must pass.
3. `gh pr edit 28525 --repo boykopovar/AnyPS5 --body-file ..\ub\28525.md`
4. `gh pr ready 28525 --repo boykopovar/AnyPS5`

Otherwise leave #28525 as a draft and show me the difference between the two logs.

## At the end
Give me one table with a row per PR: head, tests on each revision (passed, failed, skipped), new `VUID-` errors, body updated, reply posted, review requested or marked ready.
