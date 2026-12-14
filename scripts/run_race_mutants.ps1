# Kiểm tra độ nhạy của tests/test_race_condition.cpp bằng cách CỐ Ý cài lỗi (TV2).
# Mỗi đột biến sửa một dòng trong BẢN SAO của code TV2 (build/mutants/), build cùng
# test_race_condition bằng g++ rồi chạy. Code trong src/ không bị sửa.
# Kết quả mong đợi: mọi đột biến đều FAIL hoặc crash (test phát hiện được).
#
#   powershell -ExecutionPolicy Bypass -File scripts/run_race_mutants.ps1
#
# Cần g++ có OpenMP trong PATH (ví dụ C:\msys64\ucrt64\bin). Mỗi đột biến chạy tối đa 180 s.
$ErrorActionPreference = 'Continue'
$Root = (Split-Path $PSScriptRoot -Parent) -replace '\\', '/'
$Out = "$Root/build/mutants"
New-Item -ItemType Directory -Force $Out | Out-Null

$mutants = @(
    @{ Name = 'M1 KMPParallel: moi luong push_back vao CUNG mot vector'; File = 'src/search/KMPParallel.cpp'
       Old = 'parts[static_cast<size_t>(omp_get_thread_num())];'; New = 'parts[0];' },
    @{ Name = 'M2 KMPParallel: schedule(dynamic) (sai gia dinh thu tu)'; File = 'src/search/KMPParallel.cpp'
       Old = '#pragma omp for schedule(static)'; New = '#pragma omp for schedule(dynamic)' },
    @{ Name = 'M3 KMPStreaming: bo dem dung chung (static)'; File = 'src/search/KMPStreaming.cpp'
       Old = '        std::vector<char> buffer;'; New = '        static std::vector<char> buffer;' },
    @{ Name = 'M4 DotProduct: bo reduction, sum dung chung'; File = 'src/vector/DotProductParallel.cpp'
       Old = 'reduction(+ : sum)'; New = 'shared(sum)' }
)

$sources = @('src/io/FileReader.cpp', 'src/utils/NaiveSearch.cpp', 'src/benchmark/Benchmark.cpp',
             'src/search/KMPSequential.cpp', 'src/search/KMPParallel.cpp', 'src/search/KMPStreaming.cpp',
             'src/vector/DotProductSequential.cpp', 'src/vector/DotProductParallel.cpp')

# Đột biến làm crash thì TempDir của test không kịp tự xóa: ghi nhớ để dọn.
$tempBefore = @(Get-ChildItem $env:TEMP -Directory -Filter 'pts_race_*' -ErrorAction SilentlyContinue | ForEach-Object FullName)

$detected = 0
for ($i = 0; $i -lt $mutants.Count; $i++) {
    $m = $mutants[$i]
    $n = $i + 1
    $src = [IO.File]::ReadAllText("$Root/$($m.File)")
    if (-not $src.Contains($m.Old)) { "$($m.Name): KHONG TIM THAY DONG CAN SUA (code da doi?)"; continue }
    $mutPath = "$Out/mutant$n.cpp"
    [IO.File]::WriteAllText($mutPath, $src.Replace($m.Old, $m.New), (New-Object Text.UTF8Encoding $false))

    $files = $sources | ForEach-Object { if ($_ -eq $m.File) { $mutPath } else { "$Root/$_" } }
    $exe = "$Out/mutant$n.exe"
    # Response file: tránh PowerShell 5.1 làm mất dấu " trong -D...=\"...\"
    $rsp = "-std=c++17 -O2 -fopenmp -I$Root/include -DPTS_DATA_DIR=\`"$Root/data\`" " +
           "-DPTS_BUILD_TYPE=\`"mutant\`" -DPTS_CXX_FLAGS=\`"mutant\`" " +
           ($files -join ' ') + " $Root/tests/test_race_condition.cpp -lpsapi -o $exe"
    [IO.File]::WriteAllText("$Out/mutant$n.rsp", $rsp)
    g++ "@$Out/mutant$n.rsp" 2>$null
    if ($LASTEXITCODE -ne 0) { "$($m.Name): BUILD LOI"; continue }

    $p = Start-Process -FilePath $exe -WorkingDirectory $Out -NoNewWindow -PassThru `
         -RedirectStandardOutput "$Out/mutant$n.out.txt" -RedirectStandardError "$Out/mutant$n.err.txt"
    $null = $p.Handle  # cần giữ handle để đọc được ExitCode trên PowerShell 5.1
    if (-not $p.WaitForExit(180000)) { $p.Kill(); "$($m.Name): TREO qua 180 s -> PHAT HIEN"; $detected++; continue }
    $code = $p.ExitCode
    $summary = (Get-Content "$Out/mutant$n.out.txt" | Select-String 'PASS|FAIL') -join ' '
    if ($code -ne 0) { $detected++; $verdict = 'PHAT HIEN' } else { $verdict = 'KHONG PHAT HIEN' }
    "{0}: exit={1} (0x{1:X8}) {2} -> {3}" -f $m.Name, $code, $summary, $verdict
}

Get-ChildItem $env:TEMP -Directory -Filter 'pts_race_*' -ErrorAction SilentlyContinue |
    Where-Object { $tempBefore -notcontains $_.FullName } |
    ForEach-Object { Remove-Item -Recurse -Force $_.FullName }

"Phat hien $detected/$($mutants.Count) dot bien. Chi tiet: $Out/mutant*.out.txt, mutant*.err.txt"
if ($detected -ne $mutants.Count) { exit 1 }
