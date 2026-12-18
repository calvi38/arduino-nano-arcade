@echo off
cd /d "%~dp0"
python Play.py
if errorlevel 1 pause
