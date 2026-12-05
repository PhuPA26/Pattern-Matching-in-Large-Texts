# Tạo dữ liệu thử nghiệm vào data/generated/ (không đưa lên Git).
#   powershell -ExecutionPolicy Bypass -File scripts/generate_data.ps1
#   powershell -ExecutionPolicy Bypass -File scripts/generate_data.ps1 -Datasets english200,dna200 -Sizes 1M,10M,50M,100M
#
# 1) Bản cắt đầu (prefix) của corpus thật ở nhiều kích thước -> khảo sát theo quy mô dữ liệu.
#    Đáp án vị trí của corpus gốc vẫn dùng được cho prefix.
# 2) Văn bản ngẫu nhiên có seed cố định (bảng chữ cái nhỏ -> nhiều khớp chồng lấn).
param(
    [string]$Datasets = 'english200,dna200',
    [string]$Sizes = '1M,10M,50M,100M',
    [switch]$Random
)
$ErrorActionPreference = 'Stop'
$Root = Split-Path $PSScriptRoot -Parent
$Gen = Join-Path $Root 'build/pts_datagen.exe'
if (-not (Test-Path $Gen)) { throw 'Chưa build. Chạy scripts/build.ps1 trước.' }
$OutDir = Join-Path $Root 'data/generated'
New-Item -ItemType Directory -Force $OutDir | Out-Null

$manifest = Get-Content (Join-Path $Root 'data/benchmark_manifest.json') -Raw -Encoding UTF8 | ConvertFrom-Json

foreach ($id in $Datasets.Split(',')) {
    $entry = $manifest.datasets | Where-Object { $_.id -eq $id }
    if (-not $entry) { throw "Không có dataset '$id' trong data/benchmark_manifest.json" }
    $src = Join-Path $Root $entry.path
    foreach ($size in $Sizes.Split(',')) {
        $out = Join-Path $OutDir "$id.$($size)iB.txt"
        if (Test-Path $out) { Write-Host "Đã có $out"; continue }
        & $Gen prefix --in $src --bytes $size --out $out
        if ($LASTEXITCODE -ne 0) { throw "Lỗi tạo $out" }
    }
}

if ($Random) {
    # Bảng chữ cái 2 ký hiệu + mẫu cấy định kỳ: trường hợp nhiều khớp, chồng lấn.
    foreach ($size in $Sizes.Split(',')) {
        $out = Join-Path $OutDir "random2.$($size)iB.txt"
        if (-not (Test-Path $out)) {
            & $Gen random --bytes $size --alphabet 2 --seed 20261029 --plant abaababaab --every 4093 --out $out
            if ($LASTEXITCODE -ne 0) { throw "Lỗi tạo $out" }
        }
    }
}
