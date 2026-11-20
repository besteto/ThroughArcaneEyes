# Copyright (c) 2026 Helen Allien Poe. See LICENSE.
# Boots the game headless on one map, quits, and judges the log: GameInstance::Init and world
# BeginPlay run, so missing Blueprint assignments and broken wiring show up without opening the editor.
#   boot.ps1 [map]      default /Game/Maps/WorldNull
# Exit code: log-triage's (0 clean, 1 errors or project warnings, 2 no evidence).
param(
    [string]$Map = '/Game/Maps/WorldNull'
)

$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'Common.ps1')

$log = New-LogPath 'Boot'
Write-Host "Booting $Map headless"
[void](Invoke-HeadlessEditor "$Map -game -ExecCmds=`"quit`"" $log)

# The game instance logs this once its Init ran. If the GameInstanceClass path in DefaultEngine.ini
# is wrong the engine falls back to the base class without a word, and only this line's absence shows it.
& (Join-Path $PSScriptRoot 'log-triage.ps1') -Path $log -Require '\[GI\] Registered HUD viewmodel'
exit $LASTEXITCODE
