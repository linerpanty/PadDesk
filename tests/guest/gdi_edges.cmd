@echo off
rem Lines with ends far outside the bitmap, and SetDIBitsToDevice with no lines or fewer (src\gdi_edges.cpp).
C:\t\gdi_edges.exe
echo exit code %errorlevel%
