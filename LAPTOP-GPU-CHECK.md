# GPU check on the RTX 4060 laptop: fix/shader-flat-only-lds-wave-scope

This is the real-GPU run the AnyPS5 rules require for a shader-recompiler change (AGENTS.md: same focused tests on `main` and on the change, Vulkan validation layer on, compare `VUID-` errors).

## One-time setup
1. Install the latest **LunarG Vulkan SDK for Windows** (https://vulkan.lunarg.com/sdk/home), version **1.4.335 or newer**. It provides `VK_LAYER_KHRONOS_validation` and `vulkaninfo`. An older layer gives a false `VUID-VkDeviceCreateInfo-pNext-pNext` on every test.
2. Reuse the existing checkout from the SaveData test: `Z:\Projects\Codecaps\savedata-windows-test\AnyPS5`, with WinLibs GCC 15.2.0 r7 in `..\toolchain\mingw64\bin`. If the paths differ, pass `-Repo` and `-Toolchain`.

## Run
Save `gpu-lds-check.ps1` next to the checkout, then in PowerShell:

```
powershell -ExecutionPolicy Bypass -File .\gpu-lds-check.ps1
```

It does three builds and runs, all with `ANYPS5_REQUIRE_VULKAN=1`, `ANYPS5_NO_SHADER_CACHE=1`, `VK_INSTANCE_LAYERS=VK_LAYER_KHRONOS_validation`, `VK_LOADER_DEBUG=layer`:
1. **main** (75b480e9c7): the 52 existing flat / LDS / global-atomic / barrier tests.
2. **#28316 only, plus the new test**: shows whether the missing barrier also breaks on NVIDIA. Expect a failure ("cross-lane reads ... missed the write") or a pass; both are useful.
3. **The branch** (the latest commit of `fix/shader-flat-only-lds-wave-scope` on the fork, currently 5f2a4abf4c, fetched by the script): all 53 tests. Expect all non-skipped to pass.

Run 2 uses the original runtime-only version of the new test (from 19c561d723), so it shows what the GPU does without the fix. The final test also checks the emitted barriers, and that check fails on #28316 alone by design.

The first build compiles the changed recompiler and the test executables, so it takes a while. The script does not change system settings.

## Send back
`logs-lds\SUMMARY.md` (next to the checkout), and the three logs `main.log`, `dep-only-new-test.log` and `branch.log` if anything failed or a `VUID-` appears. The summary has to show the validation layer inserted and no "not found" lines for each run.
