@echo off
rem CDTP robotu kablosuz guncelleme. Port verilmezse COM6 (robotun Bluetooth portu).
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0robot_guncelle.ps1" %*
pause
