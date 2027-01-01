@echo off
rem Run in the guest from PadDesk. Keep the interactive profile for comparison.
setlocal EnableExtensions DisableDelayedExpansion
set "failed=0"
call :test default
call :test clean -NoLogo -NoProfile
call :test default
echo Failures: %failed%
if /i not "%~1"=="/auto" pause
exit /b %failed%

:test
echo %1 start %time%
powershell.exe %2 %3 -Command "$ErrorActionPreference='Stop';$n=(1..100 | Measure-Object -Sum).Sum; $n; if ($n -ne 5050) {throw 'sum'}; $f=Join-Path $env:TEMP ('PdCheck-'+[guid]::NewGuid().ToString('N')+'.txt'); $word=-join [char[]](0x65e5,0x672c,0x8a9e); try { @('PadDesk-012',$word) | Set-Content -LiteralPath $f -Encoding UTF8; $lines=Get-Content -LiteralPath $f -Encoding UTF8; $lines[0]; if ($lines.Count -ne 2 -or $lines[0] -cne 'PadDesk-012' -or $lines[1] -cne $word) {throw 'readback'}; 'UTF8 PASS' } finally { if (Test-Path -LiteralPath $f) {Remove-Item -LiteralPath $f} }"
set "rc=%errorlevel%"
echo %1 end %time% exit %rc%
if not "%rc%"=="0" set /a failed+=1 >nul
exit /b %rc%
