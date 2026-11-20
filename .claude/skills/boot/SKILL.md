---
name: boot
description: Boot the game headless on WorldNull and read the log. Use to check runtime wiring (GameInstance, subsystems, BeginPlay, BP-assigned assets) instead of asking the user to PIE.
allowed-tools: PowerShell(.\boot.cmd*), Bash(./boot.cmd*)
---

Run `.\boot.cmd $ARGUMENTS` in the background. The argument is an optional map path; the default is `/Game/Maps/WorldNull`.

It prints every error and every `LogTae: Warning`, then one `VERDICT` line: `CLEAN`, `PROJECT WARNINGS`, `FAILED` (also when the game instance never logged its init) or `NO EVIDENCE`. Report the verdict and, for each warning, the likely missing BP assignment. See `docs/EngineGotchas.md` for known silent failures.
