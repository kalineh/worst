@echo off
setlocal
cd /d "%~dp0"
python -B tools\build_zig.py %*
exit /b %errorlevel%
