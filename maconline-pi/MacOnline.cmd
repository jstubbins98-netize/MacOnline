@echo off
cd /d "%~dp0"
py -3 maconline_pi.py --gui
if errorlevel 1 pause
