@echo off
rem GOLEM2.0 inside Windows (the Golem Key app). Double-click me.
rem Nothing is installed: everything runs from this pendrive and leaves nothing behind.
start "" powershell -NoProfile -ExecutionPolicy Bypass -WindowStyle Hidden -File "%~dp0golem-key\key.ps1"
