# Copyright (c) 2026 Helen Allien Poe. See LICENSE.
# Runs automation tests in a headless editor and counts the results from the run's own log.
#   test.ps1 [filter]      default filter = the project name = every project test
# Exit code: 0 all passed, 1 a test failed, 2 BLIND (no test ran, so nothing was proven).
param(
    [string]$Filter
)

$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'Common.ps1')
if (-not $Filter) { $Filter = $ProjectName }

$log = New-LogPath 'Tests'
Write-Host "Running automation tests: $Filter"
[void](Invoke-HeadlessEditor "-ExecCmds=`"Automation RunTests $Filter; Quit`"" $log)

$passed = 0
$failed = New-Object System.Collections.Generic.List[string]
if (Test-Path -LiteralPath $log) {
    foreach ($line in [System.IO.File]::ReadLines($log)) {
        if ($line -match 'Test Completed\. Result=\{(\w+)\} Name=\{[^}]*\} Path=\{([^}]*)\}') {
            if ($Matches[1] -eq 'Success') { $passed++ } else { $failed.Add($Matches[2]) }
        }
    }
}

foreach ($name in $failed) { Write-Host "FAIL $name" }
if ($passed + $failed.Count -eq 0) {
    Write-Host "TESTS BLIND - no test ran for '$Filter': a wrong filter, a stale build or a crash on start"
    & (Join-Path $PSScriptRoot 'log-triage.ps1') -Path $log
    exit 2
}
Write-Host "TESTS passed=$passed failed=$($failed.Count) ($Filter)"
if ($failed.Count -gt 0) {
    & (Join-Path $PSScriptRoot 'log-triage.ps1') -Path $log
    exit 1
}
Write-Host "log: $log"
exit 0
