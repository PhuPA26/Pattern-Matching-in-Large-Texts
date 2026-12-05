# Chạy thí nghiệm tích vô hướng (bài chung A1), ghi CSV vào results/raw/.
#   powershell -ExecutionPolicy Bypass -File scripts/run_dot_benchmark.ps1
#   powershell -ExecutionPolicy Bypass -File scripts/run_dot_benchmark.ps1 -Sizes 1M,10M,50M -Threads 1,2,4,8,12
#
# Bộ nhớ cần ~ 16 byte x n (hai vector double): n = 50M -> ~800 MB.
param(
    [string]$Sizes = '1000000,10000000,50000000',
    [string]$Threads = '1,2,4,8',
    [int]$Repeat = 5,
    [int]$Warmup = 1,
    [string]$Csv = '',
    [string]$Note = '',
    [switch]$AllowStub
)
$ErrorActionPreference = 'Stop'
$Root = Split-Path $PSScriptRoot -Parent
$Bench = Join-Path $Root 'build/pts_bench_dot.exe'
if (-not (Test-Path $Bench)) { throw 'Chưa build. Chạy scripts/build.ps1 trước.' }

$info = & (Join-Path $Root 'build/pts_bench.exe') --build-info
$stubs = $info | Where-Object { $_ -match '^impl\.DotProduct.*=stub$' }
if ($stubs -and -not $AllowStub) {
    throw "Còn dùng STUB: $($stubs -join ', '). Chờ code thật, hoặc thêm -AllowStub để chạy thử."
}

if (-not $Csv) {
    $stamp = Get-Date -Format 'yyyyMMdd_HHmmss'
    $Csv = Join-Path $Root "results/raw/dot_runs_$stamp.csv"
}

$failed = 0
foreach ($n in $Sizes.Split(',')) {
    $common = @('--n', $n, '--repeat', $Repeat, '--warmup', $Warmup, '--csv', $Csv)
    if ($Note) { $common += @('--note', $Note) }
    & $Bench @common --mode seq
    if ($LASTEXITCODE -ne 0) { $failed++ }
    foreach ($t in $Threads.Split(',')) {
        & $Bench @common --mode par --threads $t
        if ($LASTEXITCODE -ne 0) { $failed++ }
    }
}
Write-Host "Kết quả: $Csv"
if ($failed -gt 0) { exit 1 }
