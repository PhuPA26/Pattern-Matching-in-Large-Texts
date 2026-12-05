# Build toàn bộ project (Release, OpenMP). Chạy từ bất kỳ đâu:
#   powershell -ExecutionPolicy Bypass -File scripts/build.ps1 [-Debug] [-Clean]
# Luôn chạy lại bước configure để CMake nhận file mới của TV1/TV2 trong src/search, src/vector.
param(
    [switch]$Debug,
    [switch]$Clean,
    [switch]$NoNative
)
$ErrorActionPreference = 'Stop'
$Root = Split-Path $PSScriptRoot -Parent
$Build = Join-Path $Root 'build'

if ($Clean -and (Test-Path $Build)) { Remove-Item -Recurse -Force $Build }

$type = if ($Debug) { 'Debug' } else { 'Release' }
$native = if ($NoNative) { 'OFF' } else { 'ON' }
$generator = if (Get-Command ninja -ErrorAction SilentlyContinue) { 'Ninja' } else { 'MinGW Makefiles' }

cmake -S $Root -B $Build -G $generator "-DCMAKE_BUILD_TYPE=$type" "-DPTS_NATIVE=$native"
if ($LASTEXITCODE -ne 0) { throw 'CMake configure thất bại' }
cmake --build $Build --parallel
if ($LASTEXITCODE -ne 0) { throw 'Build thất bại' }

& (Join-Path $Build 'pts_bench.exe') --build-info
