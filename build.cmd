@echo off
rem Copyright (c) 2026 Helen Allien Poe. See LICENSE.
rem Build the editor. Options: Tools\Scripts\build.ps1
powershell.exe -NoLogo -NoProfile -ExecutionPolicy Bypass -File "%~dp0Tools\Scripts\build.ps1" %*
set "RESULT=%ERRORLEVEL%"
rem Keep a double-clicked window open on failure. An agent session has nobody to press the key.
if not "%RESULT%"=="0" if not defined CLAUDECODE pause
exit /b %RESULT%
