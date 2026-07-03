param(
    [string]$Compiler = "gcc"
)

$ErrorActionPreference = "Stop"

$Root = Split-Path -Parent $PSScriptRoot
$Src = Join-Path $Root "c_impl"
$Exe = Join-Path $env:TEMP "cfgpda_auto_test.exe"

Push-Location $Src
try {
    & $Compiler -Wall -Wextra -std=c11 -g common.c cfg.c pda.c io_utils.c epsilon.c unit.c useless.c transform.c pda_to_cfg.c repl.c main.c test_task1.c test_task2.c test_extra.c -o $Exe
    & $Exe all
    & $Exe cfg-file (Join-Path $Root "examples/cfg_task1.txt") (Join-Path $env:TEMP "cfg_task1_output.txt")
    & $Exe cfg-file (Join-Path $Root "examples/cfg_palindrome.txt") (Join-Path $env:TEMP "cfg_palindrome_output.txt")
    & $Exe pda-file (Join-Path $Root "examples/pda_task2.txt") (Join-Path $env:TEMP "pda_task2_output.txt")
    & $Exe pda-file (Join-Path $Root "examples/pda_anbn.txt") (Join-Path $env:TEMP "pda_anbn_output.txt")
    Write-Host ""
    Write-Host "Automated tests completed: built-in tests and file-input tests have run."
}
finally {
    Pop-Location
    Remove-Item -LiteralPath $Exe -Force -ErrorAction SilentlyContinue
}
