# Copyright (c) 2026 Helen Allien Poe. See LICENSE.
# Builds the project with UnrealBuildTool.
#   build.ps1 [-Target Editor|Game] [-Config DebugGame|Development|Shipping] [extra UBT flags]
# Default is the editor in Development. Extra flags go to UBT as given, e.g. -DisableUnity.
# "-Target Game -Config Shipping" compiles the game as a package would: it catches editor-only
# code that leaked out of an #if WITH_EDITOR block, which the editor target never sees.
# Exit code: 0 built, 2 the project's editor is open, anything else is UBT's own failure code.
param(
    [string]$Target = 'Editor',
    [string]$Config = 'Development'
)

$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'Common.ps1')

if ($Target -notin 'Editor', 'Game') { throw "-Target is Editor or Game, not '$Target'." }
if ($Config -notin 'DebugGame', 'Development', 'Shipping') { throw "-Config is DebugGame, Development or Shipping, not '$Config'." }
if ($Target -eq 'Editor' -and $Config -eq 'Shipping') { throw 'The editor has no Shipping build. Use -Target Game -Config Shipping.' }

if ($Target -eq 'Editor') {
    $editors = Get-ProjectEditor
    if ($editors.Count -gt 0) {
        $list = ($editors | ForEach-Object { "$($_.Name) [$($_.ProcessId)]" }) -join ', '
        Write-Host "BUILD BLOCKED - this project is open in $list. Close it and build again: it holds the module DLLs, and Live Coding makes UBT refuse."
        exit 2
    }
}

$targetName = if ($Target -eq 'Editor') { "${ProjectName}Editor" } else { $ProjectName }
$buildBat = Join-Path (Get-EngineRoot) 'Engine\Build\BatchFiles\Build.bat'
$log = New-LogPath 'Build'

Write-Host "Building $targetName Win64 $Config"
& $buildBat $targetName Win64 $Config "-Project=$ProjectFile" -WaitMutex "-log=$log" @args
$exitCode = $LASTEXITCODE

if ($exitCode -eq 0) {
    Write-Host "BUILD OK - $targetName Win64 $Config"
    Write-Host "log: $log"
    exit 0
}
Write-Host "BUILD FAILED (exit $exitCode) - $targetName Win64 $Config"
& (Join-Path $PSScriptRoot 'log-triage.ps1') -Path $log
exit $exitCode
