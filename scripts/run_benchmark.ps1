# Chạy ma trận thí nghiệm tìm kiếm, ghi CSV vào results/raw/.
#
#   # Chạy thử nhanh (kiểm tra pipeline, KHÔNG dùng cho báo cáo):
#   powershell -ExecutionPolicy Bypass -File scripts/run_benchmark.ps1 -Quick
#
#   # Chạy đầy đủ:
#   powershell -ExecutionPolicy Bypass -File scripts/run_benchmark.ps1 `
#       -Datasets english200,dna200 -Sizes 1M,10M,50M,full -Threads 1,2,4,8 -Chunks 64K,1M,4M
#
# Mỗi cấu hình chạy trong một tiến trình riêng (bộ nhớ đỉnh tách bạch).
# Size 'full' = toàn bộ corpus; các size khác dùng prefix trong data/generated/
# (tự tạo nếu chưa có). Kết thúc bằng việc in đường dẫn CSV.
param(
    [string]$Datasets = 'english200',
    [string]$Sizes = '1M,10M,50M,full',
    [string]$Modes = 'seq,par,stream',
    [string]$Threads = '1,2,4,8',
    [string]$Chunks = '64K,1M,4M',
    [string]$NumPatterns = '1',
    [int]$Repeat = 5,
    [int]$Warmup = 1,
    [string]$Csv = '',
    [string]$Note = '',
    [switch]$Quick,
    [switch]$AllowStub
)
$ErrorActionPreference = 'Stop'
$Root = Split-Path $PSScriptRoot -Parent
$Bench = Join-Path $Root 'build/pts_bench.exe'
$Gen = Join-Path $Root 'build/pts_datagen.exe'
if (-not (Test-Path $Bench)) { throw 'Chưa build. Chạy scripts/build.ps1 trước.' }

if ($Quick) {
    $Sizes = '1M'; $Threads = '1,2'; $Chunks = '64K'; $Repeat = 2; $Warmup = 0
    if (-not $Note) { $Note = 'quick-smoke' }
    # Chạy thử ghi vào build/ (không commit), không lẫn với số liệu thật trong results/raw.
    if (-not $Csv) { $Csv = Join-Path $Root 'build/smoke_search_runs.csv' }
}

# Không cho ghi số liệu stub vào results/raw trừ khi chủ động cho phép.
$info = & $Bench --build-info
$stubs = $info | Where-Object { $_ -match '^impl\.KMP.*=stub$' }
if ($stubs -and -not $AllowStub -and -not $Quick) {
    throw "Còn dùng STUB: $($stubs -join ', '). Chờ code thật của TV1/TV2, hoặc thêm -AllowStub để chạy thử (không dùng cho báo cáo)."
}

if (-not $Csv) {
    $stamp = Get-Date -Format 'yyyyMMdd_HHmmss'
    $Csv = Join-Path $Root "results/raw/search_runs_$stamp.csv"
}

$manifest = Get-Content (Join-Path $Root 'data/benchmark_manifest.json') -Raw -Encoding UTF8 | ConvertFrom-Json
$modeList = $Modes.Split(',')
$count = 0
$failed = 0

function Invoke-Bench([string[]]$benchArgs) {
    & $Bench @benchArgs
    if ($LASTEXITCODE -ne 0) {
        Write-Warning "pts_bench trả về mã $LASTEXITCODE với: $($benchArgs -join ' ')"
        $script:failed++
    }
    $script:count++
}

foreach ($id in $Datasets.Split(',')) {
    $entry = $manifest.datasets | Where-Object { $_.id -eq $id }
    if (-not $entry) { throw "Không có dataset '$id' trong data/benchmark_manifest.json" }
    $corpus = Join-Path $Root $entry.path
    $patterns = Join-Path $Root "data/patterns/$id.hex.txt"
    $truth = Join-Path $Root "data/ground_truth/positions/$id"

    foreach ($size in $Sizes.Split(',')) {
        if ($size -eq 'full') {
            $file = $corpus
        } else {
            $file = Join-Path $Root "data/generated/$id.$($size)iB.txt"
            if (-not (Test-Path $file)) {
                & $Gen prefix --in $corpus --bytes $size --out $file | Out-Null
                if ($LASTEXITCODE -ne 0) { throw "Không tạo được $file" }
            }
        }

        foreach ($np in $NumPatterns.Split(',')) {
            $common = @('--file', $file, '--dataset', $id, '--patterns-file', $patterns, '--num-patterns', $np,
                        '--truth-dir', $truth, '--repeat', $Repeat, '--warmup', $Warmup, '--csv', $Csv)
            if ($Note) { $common += @('--note', $Note) }

            if ($modeList -contains 'seq') {
                Invoke-Bench ($common + @('--mode', 'seq'))
            }
            foreach ($mode in @('par', 'stream')) {
                if (-not ($modeList -contains $mode)) { continue }
                foreach ($t in $Threads.Split(',')) {
                    foreach ($c in $Chunks.Split(',')) {
                        Invoke-Bench ($common + @('--mode', $mode, '--threads', $t, '--chunk', $c))
                    }
                }
            }
        }
    }
}

Write-Host ""
Write-Host "Đã chạy $count cấu hình, $failed lỗi. Kết quả: $Csv"
if ($failed -gt 0) { exit 1 }
