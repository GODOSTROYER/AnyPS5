### What

`WaveLdsScope` counted only LDS instructions as LDS writes. A compute program whose only LDS writes are flat stores or atomics routed to the shared aperture therefore got no wave LDS barriers. Where a guest wave spans several host subgroups, or llvmpipe runs it as 8-invocation coroutines, lanes read LDS before other lanes' flat stores land.

This closes the first entry of #28316's debt fragment:
- #28316's inline "flat access routed to LDS" check moves into a helper, `WaveLdsAccessOf` (`SpirvBda.hpp`, `SpirvBdaRead.cpp`), used both for barrier placement (`SpirvFlowEmitter.cpp`, behaviour unchanged) and by `WaveLdsScope` (`SpirvEmitter.cpp`).
- `WaveLdsScope` counts flat stores and atomics only when the workgroup allocates LDS; with none, aperture LDS accesses are out of bounds and cannot write.
- Non-compute stages are unchanged.

`debt_fold.py` resolves a `remove` against the committed debt files, so this PR deletes the closed line from #28316's fragment (`fix-shader-flat-lds-wave-barrier.md`) rather than removing it in a fragment of its own. Its own fragment records two gaps:
- the cost of treating every flat store as a possible LDS write (barriers before flat accesses, and a faulting BDA access continuing with zero instead of stopping the invocation, as DS-writing programs already do);
- the existing gap for workgroups of more than one guest wave.

Happy for this to be folded into #28316 if its author prefers.

### Tested
<!-- OS, title or homebrew, what was checked. "Not tested" is a valid answer. A performance change: the summary lines of main and of this PR from the same machine and scene, with the traces attached, captured as the Performance report issue form describes. -->

Linux (Ubuntu 24.04, GCC 13.3, Release), llvmpipe (Mesa 25.2.8, LLVM 20, 8-lane subgroups):

- New execution test `agc_driver_flat_only_lds_wave_scope` (wave32, wave64, wave64 split; `flat_store_dword` and `flat_atomic_swap`; each lane reads lane i+8's slot through `flat_load_dword` and `ds_read_b32`):
  - With #28316 alone it fails: `550 mismatches in programs that write LDS only through the flat shared aperture`, made up of 544 cross-lane misses and 6 programs with no workgroup-scope `OpControlBarrier`.
  - With this change it passes 10 of 10, and with `LP_NUM_THREADS=0`, `LP_NUM_THREADS=1` and `LP_NATIVE_VECTOR_WIDTH=128`.
  - Forcing the LDS-size gate on fails its no-LDS recompile, which must emit no barrier.
- `ctest -R '^agc_driver_(flat_|global_atomics|lds_|mubuf_load_lds|divergent_device_atomic_barrier)'`: 50 tests, 39 pass, 11 skip, 0 fail. `agc_driver_flat_aperture_lds_bounds`, which fails on `main` here, passes.
- `agc_subgroup_barrier`, `spanned_uniformity` and `agc_spirv_lds_atomic_lock` pass.

GPU_RESULTS_PLACEHOLDER

`python3 tools/check_conventions.py` and `python3 tools/debt_fold.py --check` pass.

### Checklist
<!-- Rules behind each item: https://github.com/boykopovar/AnyPS5/blob/main/CONTRIBUTING.md -->
- [x] Based on current `main`; no other open PR implements the same functions
- [x] One topic per PR; follow-ups go in a new PR
- [x] No comments in code except [technical debt](https://github.com/boykopovar/AnyPS5/blob/main/docs/dev/CONVENTIONS.md) and the licence notice of code adapted from upstream (see AGENTS.md)
- [x] Unimplemented paths throw (`NotImplemented_nid_no_patch`); silent stubs are listed under Silent stubs in their library's [technical debt](https://github.com/boykopovar/AnyPS5/tree/main/docs/dev/debt) file
- [x] No notes, investigation `.md` files or images added to the repository (attach them to this PR)
- [x] New third-party code is a submodule built from source
- [x] Generic behaviour, not specific to one title
- [x] Depends on: #28316
- [x] Fixes: none
- [x] Unblocks: none
- [x] GPUs tested: GPU_LINE_PLACEHOLDER
- [x] AI-assisted: yes

<sub>Written with Claude Opus 5.5 (Claude Code).</sub>
