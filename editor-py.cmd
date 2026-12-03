@echo off
rem Copyright (c) 2026 Helen Allien Poe. See LICENSE.
rem Run one editor Python script from Tools\Python headless and judge the log. Options: Tools\Scripts\editor-py.ps1
powershell.exe -NoLogo -NoProfile -ExecutionPolicy Bypass -File "%~dp0Tools\Scripts\editor-py.ps1" %*
set "RESULT=%ERRORLEVEL%"
rem Keep a double-clicked window open on failure. An agent session has nobody to press the key.
if not "%RESULT%"=="0" if not defined CLAUDECODE pause
exit /b %RESULT%
