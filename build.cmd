@echo off
rem Wrapper to run build.ps1 from cmd / Explorer.
rem Example: build.cmd -Qt C:\Qt\6.8.0\msvc2022_64 -Debug
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0build.ps1" %*
exit /b %ERRORLEVEL%
