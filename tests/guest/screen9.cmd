@echo off
c:\t\screen9.exe
rem Once more after Explorer, which starts the service that Direct3D 9 asks for "fullscreen optimizations".
start explorer.exe C:\Windows
ping -n 6 127.0.0.1 >nul
taskkill /f /im explorer.exe >nul 2>&1
c:\t\screen9.exe
start /b C:\t\poweroff.exe
