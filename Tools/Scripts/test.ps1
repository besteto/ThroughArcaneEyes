# Copyright (c) 2026 Helen Allien Poe. See LICENSE.
# Runs automation tests in a headless editor and counts the results from the run's own log.
#   test.ps1 [filter]      default filter = the project name = every project test
# Exit code: 0 all passed, 1 a test failed, 2 BLIND (no test ran, so nothing was proven).
# Project warnings are counted and listed but do not fail the run: a test may walk into a null-guard
# on purpose. One that does should say so with LOG_SCOPE_VERBOSITY_OVERRIDE, so the count stays at 0.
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
$warnings = New-Object System.Collections.Generic.List[string]
$lineNumber = 0
if (Test-Path -LiteralPath $log) {
    foreach ($line in [System.IO.File]::ReadLines($log)) {
        $lineNumber++
        if ($line -match "${ProjectLogCategory}: Warning:") { $warnings.Add("${lineNumber}: $($line.Trim())") }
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
foreach ($entry in $warnings) { Write-Host "WARN  $entry" }
Write-Host "TESTS passed=$passed failed=$($failed.Count) warnings=$($warnings.Count) ($Filter)"
if ($failed.Count -gt 0) {
    & (Join-Path $PSScriptRoot 'log-triage.ps1') -Path $log
    exit 1
}
Write-Host "log: $log"
exit 0
