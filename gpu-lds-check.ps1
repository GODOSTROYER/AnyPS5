param(
    [string]$Repo = "Z:\Projects\Codecaps\savedata-windows-test\AnyPS5",
    [string]$Toolchain = "Z:\Projects\Codecaps\savedata-windows-test\toolchain\mingw64\bin"
)
$ErrorActionPreference = "Stop"
$env:PATH = "$Toolchain;$env:PATH"
Set-Location $Repo
$logs = Join-Path (Split-Path $Repo) "logs-lds"
New-Item -ItemType Directory -Force $logs | Out-Null

$pattern = '^agc_driver_(flat_|global_atomics|lds_|mubuf_load_lds|divergent_device_atomic_barrier)|^(agc_subgroup_barrier|spanned_uniformity|agc_spirv_lds_atomic_lock)$'
$existing = @(
 'agc_driver_divergent_device_atomic_barrier_tests','agc_driver_flat_aperture_lds_bounds_tests','agc_driver_flat_aperture_sources_tests',
 'agc_driver_flat_apertures_tests','agc_driver_flat_cache_bits_tests','agc_driver_flat_d16_loads_tests','agc_driver_flat_loads_tests',
 'agc_driver_flat_loads_x2_x3_tests','agc_driver_flat_loads_x4_tests','agc_driver_flat_store_tests','agc_driver_global_atomics64_tests',
 'agc_driver_global_atomics_float_tests','agc_driver_global_atomics_lanes_tests','agc_driver_global_atomics_tests','agc_driver_lds_add_f32_tests',
 'agc_driver_lds_addtid_tests','agc_driver_lds_addtid_unused_fields_tests','agc_driver_lds_atomics64_tests','agc_driver_lds_atomics_tests',
 'agc_driver_lds_beyond_device_limit_tests','agc_driver_lds_condxchg_tests','agc_driver_lds_float_atomic_modes_tests','agc_driver_lds_integer_atomics_tests',
 'agc_driver_lds_mask_waterfall_tests','agc_driver_lds_mixed_width_atomics_tests','agc_driver_lds_read_write_tests','agc_driver_lds_src2_tests',
 'agc_driver_lds_subword_store_branch_tests','agc_driver_lds_tree_reduction_tests','agc_driver_mubuf_load_lds_subword_tests','agc_driver_mubuf_load_lds_tests',
 'agc_spirv_lds_atomic_lock_tests','agc_subgroup_barrier_tests','spanned_uniformity_tests')
$newTest = 'agc_driver_flat_only_lds_wave_scope_tests'

function Use-Validation {
    $env:ANYPS5_REQUIRE_VULKAN = "1"
    $env:ANYPS5_NO_SHADER_CACHE = "1"
    $env:VK_INSTANCE_LAYERS = "VK_LAYER_KHRONOS_validation"
    $env:VK_LOADER_DEBUG = "layer"
}

function Build-And-Run([string]$name, [string[]]$targets, [string]$regex) {
    git submodule update --init --recursive | Out-Null
    cmake -S . -B build | Out-File "$logs\$name-configure.log"
    cmake --build build --target @targets 2>&1 | Out-File "$logs\$name-build.log"
    if ($LASTEXITCODE -ne 0) { throw "build failed for $name, see $logs\$name-build.log" }
    Use-Validation
    ctest --test-dir build -R $regex -V --timeout 120 2>&1 | Out-File "$logs\$name.log"
}

git remote get-url fork 2>$null | Out-Null
if ($LASTEXITCODE -ne 0) { git remote add fork https://github.com/GODOSTROYER/AnyPS5 }
git fetch origin main
git fetch fork fix/shader-flat-only-lds-wave-scope
$dep = "aa6c79e5bd"
$runtimeTest = "19c561d723"
$fix = (git rev-parse fork/fix/shader-flat-only-lds-wave-scope).Trim()

git checkout --detach 75b480e9c7
Build-And-Run "main" $existing $pattern

git checkout --detach $dep
git checkout $runtimeTest -- core/libs/prx/libSceAgcDriver/tests/execution/FlatOnlyLdsWaveScope.cpp
Build-And-Run "dep-only-new-test" @($newTest) '^agc_driver_flat_only_lds_wave_scope$'
git reset --hard $dep | Out-Null

git checkout --detach $fix
Build-And-Run "branch" ($existing + $newTest) $pattern

$summary = foreach ($name in "main","dep-only-new-test","branch") {
    $text = Get-Content "$logs\$name.log" -Raw
    $inserted = ([regex]::Matches($text, 'Insert instance layer "VK_LAYER_KHRONOS_validation"')).Count
    $missing = ([regex]::Matches($text, 'was not found but was requested by env var VK_INSTANCE_LAYERS')).Count
    $vuids = ([regex]::Matches($text, 'VUID-[A-Za-z0-9_-]+') | ForEach-Object Value | Sort-Object -Unique) -join ", "
    $result = ([regex]::Match($text, '\d+% tests passed, \d+ tests failed out of \d+')).Value
    "## $name`n- $result`n- validation layer inserted: $inserted times; layer-not-found lines: $missing`n- distinct VUIDs: $(if ($vuids) { $vuids } else { 'none' })`n"
}
$vk = (vulkaninfo --summary 2>$null | Select-String -Pattern 'deviceName|driverVersion|apiVersion' | ForEach-Object { $_.Line.Trim() }) -join "; "
$header = "# GPU check for fix/shader-flat-only-lds-wave-scope`n`nGPU: $vk`nOS: $((Get-CimInstance Win32_OperatingSystem).Caption) $((Get-CimInstance Win32_OperatingSystem).BuildNumber)`nGCC: $((gcc --version | Select-Object -First 1))`nValidation layer: $((Get-ChildItem Env:VULKAN_SDK -ErrorAction SilentlyContinue).Value)`n"
($header + "`n" + ($summary -join "`n")) | Out-File "$logs\SUMMARY.md"
Get-Content "$logs\SUMMARY.md"
git checkout --detach $fix | Out-Null
