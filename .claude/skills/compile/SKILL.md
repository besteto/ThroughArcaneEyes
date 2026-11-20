---
name: compile
description: Build the ThroughArcaneEyesEditor target with UBT. Use after C++ changes, before running tests or a headless boot.
allowed-tools: PowerShell(.\build.cmd*), Bash(./build.cmd*)
---

Run `.\build.cmd $ARGUMENTS` in the background (1–5 min). It ends with `BUILD OK`, `BUILD FAILED` plus the error lines, or `BUILD BLOCKED` when this project's editor is open — then ask the user to close it.

Arguments: `-DisableUnity` for the non-unity check before merging a branch; `-Target Game -Config Shipping` to catch editor-only code outside `#if WITH_EDITOR`.

Report the verdict line and, on failure, the errors with file:line. Don't paste the whole log.
