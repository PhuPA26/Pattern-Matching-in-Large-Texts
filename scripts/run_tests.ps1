# Chạy toàn bộ kiểm thử (cần build trước bằng scripts/build.ps1).
#   powershell -ExecutionPolicy Bypass -File scripts/run_tests.ps1
$ErrorActionPreference = 'Stop'
$Root = Split-Path $PSScriptRoot -Parent
ctest --test-dir (Join-Path $Root 'build') --output-on-failure
exit $LASTEXITCODE
