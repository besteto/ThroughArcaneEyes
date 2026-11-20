# Copyright (c) 2026 Helen Allien Poe. See LICENSE.
# Reads a UBT or engine log and prints the lines that matter plus one verdict line.
#   log-triage.ps1 [path] [-MaxLines 25] [-Require <regex>,...]
# No path = the newest log under Saved/Logs. -Require lists lines a healthy run must contain.
# Exit code: 0 clean, 1 errors or project warnings, 2 no evidence (missing, empty or unfinished log).
param(
    [string]$Path,
    [int]$MaxLines = 25,
    [string[]]$Require = @(),
    [string]$ProjectLog = 'LogTae'
)

$ErrorActionPreference = 'Stop'
$ProjectRoot = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)

function Stop-WithoutEvidence([string]$Why) {
    Write-Host "VERDICT: NO EVIDENCE - $Why"
    exit 2
}

if (-not $Path) {
    $newest = Get-ChildItem -LiteralPath (Join-Path $ProjectRoot 'Saved\Logs') -Filter '*.log' -File -Recurse -ErrorAction SilentlyContinue |
        Sort-Object LastWriteTime -Descending | Select-Object -First 1
    if (-not $newest) { Stop-WithoutEvidence 'no log under Saved/Logs' }
    $Path = $newest.FullName
}
if (-not (Test-Path -LiteralPath $Path -PathType Leaf)) { Stop-WithoutEvidence "no such log: $Path" }
Write-Host "log: $Path"

# A project warning is a null-guard firing (see AGENTS.md, Logging), so it counts against the run.
$errorPattern = 'error [A-Z]+\d+|fatal error|: Error:|Result=\{(?!Success)|Result: Failed|Unhandled Exception|Assertion failed|Fatal error'
# The editor's git plugin logs git's own stderr warnings at Error level; they say nothing about the run.
$noisePattern = 'SourceControl: Error: warning:'
$projectWarningPattern = "${ProjectLog}: Warning:"
$warningPattern = ': Warning:|warning [A-Z]+\d+'
# The run reached its own end. Without one of these the log was cut off or is still being written.
$finishedPattern = 'Log file closed|Engine exit requested|TEST COMPLETE\. EXIT CODE|Result: (Succeeded|Failed)|Total execution time'

$errors = New-Object System.Collections.Generic.List[string]
$projectWarnings = New-Object System.Collections.Generic.List[string]
$warningCount = 0
$lineCount = 0
$finished = $false
$missing = New-Object System.Collections.Generic.List[string]
foreach ($pattern in $Require) { $missing.Add($pattern) }

foreach ($line in [System.IO.File]::ReadLines($Path)) {
    $lineCount++
    if (-not $finished -and $line -match $finishedPattern) { $finished = $true }
    foreach ($pattern in @($missing)) {
        if ($line -match $pattern) { [void]$missing.Remove($pattern) }
    }
    if ($line -match $noisePattern) { continue }
    if ($line -cmatch $errorPattern) { $errors.Add("${lineCount}: $($line.Trim())") }
    elseif ($line -match $projectWarningPattern) { $projectWarnings.Add("${lineCount}: $($line.Trim())") }
    elseif ($line -match $warningPattern) { $warningCount++ }
}

$shown = 0
foreach ($entry in $errors) { if ($shown -ge $MaxLines) { break }; Write-Host "ERROR $entry"; $shown++ }
foreach ($entry in $projectWarnings) { if ($shown -ge $MaxLines) { break }; Write-Host "WARN  $entry"; $shown++ }
$hidden = $errors.Count + $projectWarnings.Count - $shown
if ($hidden -gt 0) { Write-Host "... $hidden more not shown" }

if ($lineCount -eq 0) { Stop-WithoutEvidence 'the log is empty' }
if ($errors.Count -gt 0) {
    Write-Host "VERDICT: FAILED - $($errors.Count) error line(s), $($projectWarnings.Count) project warning(s)"
    exit 1
}
if (-not $finished) { Stop-WithoutEvidence "$lineCount line(s) but the run never reached its end: cut off or still running" }
if ($missing.Count -gt 0) {
    Write-Host "VERDICT: FAILED - expected line(s) missing: $($missing -join ' | ')"
    exit 1
}
if ($projectWarnings.Count -gt 0) {
    Write-Host "VERDICT: PROJECT WARNINGS - $($projectWarnings.Count) (usually an unassigned Blueprint property)"
    exit 1
}
Write-Host "VERDICT: CLEAN ($warningCount engine warning(s))"
exit 0
