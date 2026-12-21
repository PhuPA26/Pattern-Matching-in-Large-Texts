# Ghi lại môi trường thực nghiệm (yêu cầu của đề: CPU, số lõi, RAM, OS, compiler, cờ tối ưu, phiên bản thư viện).
#   powershell -ExecutionPolicy Bypass -File scripts/collect_env.ps1
# Kết quả: results/environment.md
$ErrorActionPreference = 'Stop'
$Root = Split-Path $PSScriptRoot -Parent
$Out = Join-Path $Root 'results/environment.md'

function First-Line([scriptblock]$cmd) {
    try { (& $cmd 2>&1 | Select-Object -First 1).ToString().Trim() } catch { 'không có' }
}

$cpu = Get-CimInstance Win32_Processor | Select-Object -First 1
$cs = Get-CimInstance Win32_ComputerSystem
$os = Get-CimInstance Win32_OperatingSystem
$mem = @(Get-CimInstance Win32_PhysicalMemory)
$disk = $null
try { $disk = Get-PhysicalDisk | Select-Object FriendlyName, MediaType, BusType } catch {}
$power = First-Line { powercfg /getactivescheme }

$buildInfo = @()
$bench = Join-Path $Root 'build/pts_bench.exe'
if (Test-Path $bench) { $buildInfo = & $bench --build-info }

# Compiler thực sự đã dùng để build (đọc từ CMakeCache), không phải g++ đầu tiên trong PATH.
$cxx = 'g++'
$cache = Join-Path $Root 'build/CMakeCache.txt'
if (Test-Path $cache) {
    $hit = Select-String -Path $cache -Pattern '^CMAKE_CXX_COMPILER:\w+=(.*)$' | Select-Object -First 1
    if ($hit) { $cxx = $hit.Matches[0].Groups[1].Value }
}

$ramGiB = [math]::Round($cs.TotalPhysicalMemory / 1GB, 1)
$speeds = ($mem | ForEach-Object { $_.ConfiguredClockSpeed } | Sort-Object -Unique) -join ', '

$lines = @(
    '# Môi trường thực nghiệm',
    '',
    "Thu thập lúc: $(Get-Date -Format 'yyyy-MM-dd HH:mm:ss') bằng scripts/collect_env.ps1",
    '',
    '| Mục | Giá trị |',
    '|---|---|',
    "| CPU | $($cpu.Name.Trim()) |",
    "| Số lõi vật lý | $($cpu.NumberOfCores) |",
    "| Số luồng logic | $($cpu.NumberOfLogicalProcessors) |",
    "| Xung nhịp tối đa (MHz) | $($cpu.MaxClockSpeed) |",
    "| L2 / L3 cache (KB) | $($cpu.L2CacheSize) / $($cpu.L3CacheSize) |",
    "| RAM | $ramGiB GiB ($($mem.Count) thanh, $speeds MT/s) |",
    "| Hệ điều hành | $($os.Caption) $($os.Version) (build $($os.BuildNumber)), $($os.OSArchitecture) |",
    "| Ổ đĩa | $(($disk | ForEach-Object { "$($_.FriendlyName) [$($_.MediaType), $($_.BusType)]" }) -join '; ') |",
    "| Chế độ nguồn | $power |",
    "| Compiler | $(First-Line { & $cxx --version }) ($cxx) |",
    "| CMake | $(First-Line { cmake --version }) |",
    "| Python | $(First-Line { python --version }) |",
    "| matplotlib / numpy | $(First-Line { python -c 'import matplotlib, numpy; print(matplotlib.__version__, numpy.__version__)' }) |",
    ''
)
if ($buildInfo) {
    $lines += '## Thông tin build (pts_bench --build-info)'
    $lines += ''
    $lines += '```text'
    $lines += $buildInfo
    $lines += '```'
    $lines += ''
}
$lines += '## Ghi chú cần điền tay khi chạy thực nghiệm'
$lines += ''
$lines += '- Máy cắm sạc hay chạy pin; có tắt ứng dụng nặng khác không.'
$lines += '- Lượt chạy là cache nóng (tệp đã nằm trong page cache của Windows) hay đọc lạnh.'
$lines += '- CPU lai (P-core + E-core) nếu có: Windows tự xếp luồng, nên speedup khi vượt số P-core có thể không tuyến tính.'

New-Item -ItemType Directory -Force (Split-Path $Out) | Out-Null
$lines | Set-Content -Path $Out -Encoding UTF8
Write-Host "Đã ghi $Out"
Get-Content $Out -Encoding UTF8
