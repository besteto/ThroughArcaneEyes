# Copyright (c) 2026 Helen Allien Poe. See LICENSE.
# Runs one editor Python script headless (the pythonscript commandlet) and judges the log.
#   editor-py.ps1 <script>      a name under Tools/Python (with or without .py) or a path to a .py file
# No script = the list of scripts under Tools/Python.
# Exit code: log-triage's (0 clean, 1 errors or project warnings, 2 no evidence or blocked).
param(
    [string]$Script
)

$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'Common.ps1')

$scriptFolder = Join-Path $ProjectRoot 'Tools\Python'
if (-not $Script) {
    Write-Host "Scripts in Tools/Python:"
    Get-ChildItem -LiteralPath $scriptFolder -Filter '*.py' -File | ForEach-Object { Write-Host "  $($_.BaseName)" }
    exit 1
}

$scriptPath = $null
foreach ($candidate in @($Script, (Join-Path $scriptFolder $Script), (Join-Path $scriptFolder "$Script.py"))) {
    if (Test-Path -LiteralPath $candidate -PathType Leaf) { $scriptPath = (Resolve-Path -LiteralPath $candidate).Path; break }
}
if (-not $scriptPath) { throw "No such script: $Script (looked in $scriptFolder too)" }

# Asset scripts save packages. An open editor holds the same packages and would lose or fight the change.
$editors = Get-ProjectEditor
if ($editors.Count -gt 0) {
    Write-Host "SCRIPT BLOCKED - close the $ProjectName editor first (PID $(($editors | ForEach-Object { $_.ProcessId }) -join ', '))"
    exit 2
}

$log = New-LogPath 'Python'
Write-Host "Running $scriptPath headless"
$exitCode = Invoke-HeadlessEditor "-run=pythonscript -script=`"$scriptPath`"" $log

# What the script itself said, so "created" and "skipping" lines are in front of the reader.
if (Test-Path -LiteralPath $log) {
    $started = $false
    foreach ($line in [System.IO.File]::ReadLines($log)) {
        if ($line -match 'LogPythonScriptCommandlet: Display: Running Python script') { $started = $true; continue }
        if ($started -and $line -match '\]LogPython: (?!Error:|Warning:)(.*)$') { Write-Host "  $($Matches[1])" }
    }
}

& (Join-Path $PSScriptRoot 'log-triage.ps1') -Path $log
$verdict = $LASTEXITCODE
if ($verdict -eq 0 -and $exitCode -ne 0) {
    Write-Host "SCRIPT FAILED - the commandlet exited with $exitCode though the log shows no error"
    exit 1
}
exit $verdict
