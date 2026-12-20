# Build toàn bộ project (Release, OpenMP). Chạy từ bất kỳ đâu:
#   powershell -ExecutionPolicy Bypass -File scripts/build.ps1 [-Debug] [-Clean] [-Cxx <đường dẫn g++>]
# Luôn chạy lại bước configure để CMake nhận file mới của TV1/TV2 trong src/search, src/vector.
#
# Chọn compiler: -Cxx, hoặc biến môi trường PTS_CXX, nếu không thì g++ đầu tiên trong PATH.
# Đổi compiler so với lần build trước thì thư mục build/ được tạo lại từ đầu.
# Sau khi build, script chạy test_dot_product (đổi số luồng OpenMP nhiều lần) để phát hiện
# bộ GCC có libgomp lỗi (đã gặp: MinGW-W64 GCC 12.1 msvcrt crash 0xc0000374 khi giảm số luồng).
param(
    [switch]$Debug,
    [switch]$Clean,
    [switch]$NoNative,
    [string]$Cxx = $env:PTS_CXX
)
$ErrorActionPreference = 'Stop'
$Root = Split-Path $PSScriptRoot -Parent
$Build = Join-Path $Root 'build'

if (-not $Cxx) {
    $gxx = Get-Command g++ -ErrorAction SilentlyContinue
    if (-not $gxx) { throw 'Không tìm thấy g++ trong PATH. Cài MinGW-w64 GCC >= 13 hoặc truyền -Cxx.' }
    $Cxx = $gxx.Source
}
$Cxx = (Resolve-Path $Cxx).Path -replace '\\', '/'
Write-Host "Compiler: $Cxx"

# Đổi compiler -> CMake không cho đổi trên cache cũ, xóa build/ để configure lại.
$cache = Join-Path $Build 'CMakeCache.txt'
if ((Test-Path $cache) -and -not $Clean) {
    $old = (Select-String -Path $cache -Pattern '^CMAKE_CXX_COMPILER:\w+=(.*)$' | Select-Object -First 1)
    if ($old -and ($old.Matches[0].Groups[1].Value -ne $Cxx)) {
        Write-Host "Compiler đổi từ $($old.Matches[0].Groups[1].Value) -> build lại từ đầu"
        $Clean = $true
    }
}
if ($Clean -and (Test-Path $Build)) { Remove-Item -Recurse -Force $Build }

$type = if ($Debug) { 'Debug' } else { 'Release' }
$native = if ($NoNative) { 'OFF' } else { 'ON' }
$generator = if (Get-Command ninja -ErrorAction SilentlyContinue) { 'Ninja' } else { 'MinGW Makefiles' }

cmake -S $Root -B $Build -G $generator "-DCMAKE_BUILD_TYPE=$type" "-DPTS_NATIVE=$native" "-DCMAKE_CXX_COMPILER=$Cxx"
if ($LASTEXITCODE -ne 0) { throw 'CMake configure thất bại' }
cmake --build $Build --parallel
if ($LASTEXITCODE -ne 0) { throw 'Build thất bại' }

& (Join-Path $Build 'test_dot_product.exe') | Out-Null
if ($LASTEXITCODE -ne 0) {
    throw ("Kiểm tra OpenMP thất bại (mã $LASTEXITCODE). Bộ GCC '$Cxx' có thể có libgomp lỗi khi đổi số luồng. " +
           'Dùng GCC >= 13 (vd. WinLibs/Strawberry ucrt): scripts/build.ps1 -Cxx <đường dẫn g++.exe>')
}

& (Join-Path $Build 'pts_bench.exe') --build-info
