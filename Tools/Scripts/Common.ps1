# Copyright (c) 2026 Helen Allien Poe. See LICENSE.
# Dot-sourced by the other scripts. The project is read from the .uproject two folders up; the log
# category below is the one value another Unreal project has to change.

$ProjectRoot = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$ProjectFile = @(Get-ChildItem -LiteralPath $ProjectRoot -Filter '*.uproject' -File)[0].FullName
if (-not $ProjectFile) { throw "No .uproject found in $ProjectRoot" }
$ProjectName = [System.IO.Path]::GetFileNameWithoutExtension($ProjectFile)
# The project's own log category. A warning in it is a null-guard firing (see AGENTS.md, Logging).
$ProjectLogCategory = 'LogTae'

function Get-EngineRoot {
    # UE_ROOT wins. Otherwise the install recorded for the .uproject's EngineAssociation:
    # the Epic Launcher manifest, then the registry (launcher builds, then source builds).
    $association = (Get-Content -LiteralPath $ProjectFile -Raw | ConvertFrom-Json).EngineAssociation
    $buildBat = 'Engine\Build\BatchFiles\Build.bat'

    if ($env:UE_ROOT) {
        if (Test-Path -LiteralPath (Join-Path $env:UE_ROOT $buildBat)) { return $env:UE_ROOT.TrimEnd('\', '/') }
        throw "UE_ROOT is '$($env:UE_ROOT)' but there is no $buildBat under it."
    }

    $candidates = @()
    $manifest = Join-Path $env:ProgramData 'Epic\UnrealEngineLauncher\LauncherInstalled.dat'
    if (Test-Path -LiteralPath $manifest) {
        $candidates += (Get-Content -LiteralPath $manifest -Raw | ConvertFrom-Json).InstallationList |
            Where-Object { $_.AppName -eq "UE_$association" } |
            ForEach-Object { $_.InstallLocation }
    }
    $launcherKey = Get-ItemProperty "HKLM:\SOFTWARE\EpicGames\Unreal Engine\$association" -ErrorAction SilentlyContinue
    if ($launcherKey) { $candidates += $launcherKey.InstalledDirectory }
    $sourceBuilds = Get-ItemProperty 'HKCU:\SOFTWARE\Epic Games\Unreal Engine\Builds' -ErrorAction SilentlyContinue
    if ($sourceBuilds -and $sourceBuilds.$association) { $candidates += $sourceBuilds.$association }

    foreach ($root in $candidates) {
        if ($root -and (Test-Path -LiteralPath (Join-Path $root $buildBat))) { return $root.TrimEnd('\', '/') }
    }
    throw "Unreal Engine $association not found. Install it through the Epic Launcher or set UE_ROOT to its folder."
}

function Get-ProjectEditor {
    # Editor processes that have THIS project open. Another project's editor does not hold our DLLs.
    $pattern = [regex]::Escape("$ProjectName.uproject")
    @(Get-CimInstance Win32_Process -Filter "Name LIKE 'UnrealEditor%'" -ErrorAction SilentlyContinue |
        Where-Object { $_.CommandLine -and $_.CommandLine -match $pattern })
}

function New-LogPath([string]$Kind) {
    # Each run gets its own file, so a run never reads the log of an earlier one or of an open editor.
    $directory = Join-Path $ProjectRoot "Saved\Logs\$Kind"
    New-Item -ItemType Directory -Path $directory -Force | Out-Null
    Join-Path $directory ('{0}-{1}.log' -f $Kind.ToLower(), (Get-Date -Format 'yyyyMMdd-HHmmss'))
}

function Invoke-HeadlessEditor([string]$Arguments, [string]$LogPath) {
    # One argument string, quoted by us: UE reads -Key="value with spaces", which PowerShell's own
    # argument quoting does not produce. Hidden, so no console window pops up over the desktop.
    $editor = Join-Path (Get-EngineRoot) 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
    $commandLine = "`"$ProjectFile`" $Arguments -abslog=`"$LogPath`" -unattended -nopause -nullrhi -nosplash"
    $process = Start-Process -FilePath $editor -ArgumentList $commandLine -WindowStyle Hidden -Wait -PassThru
    return $process.ExitCode
}
