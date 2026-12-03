---
name: test
description: Run the project's automation tests headless. Use after building, to verify C++ changes.
allowed-tools: PowerShell(.\test.cmd*), Bash(./test.cmd*)
---

Build first if C++ changed since the last build (see the `compile` skill).

Run `.\test.cmd $ARGUMENTS` in the background. The argument is an optional test-name filter: none runs every project test, `ThroughArcaneEyes.GAS.ManaExhaustion` runs one.

It ends with `TESTS passed=N failed=M warnings=W`, listing each `FAIL` with its error lines and each `LogTae` warning as `WARN`, or `TESTS BLIND` when no test ran — a wrong filter, a stale build or a crash, never a pass. Report the verdict line, the failing tests and any warning.
