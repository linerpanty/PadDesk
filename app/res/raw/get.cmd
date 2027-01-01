@echo off
rem Installs a program that was downloaded beside this file.   get.cmd NAME   (see Programs.java)
rem Many installers are 32-bit programs, which do not run here; what they carry for ARM is unpacked instead.
setlocal
cd /d "%~dp0" || exit /b 1
set Z="%ProgramFiles%\7-Zip\7z.exe"
if "%~2"=="tools" set Z="%~dp0tools-2607\7z.exe"
if not "%~1"=="7zip" if not exist %Z% goto failed
title Installing %~1...
echo.
if "%1"=="openssh" (echo   Installing OpenSSH...) else echo   Installing. This window closes by itself when it is done.
echo.
set "PROGRAM_ID=%~1"
"%SystemRoot%\System32\pntshell.exe" checkinstall %1 || goto failed
set "STAGE=%~1.new"
if not "%1"=="7zip" if exist "%STAGE%" rd /s /q "%STAGE%"
if exist "%STAGE%" goto failed
goto %1

:7zip
7zip.exe /S || goto failed
if not exist %Z% goto failed
rem The official installer already creates its Start menu entry and uninstaller.
del 7zip.exe
goto done

:notepadpp
set "DEST=%ProgramFiles%\Notepad++"
%Z% x -y -bso0 -bsp1 notepadpp.zip -o"%STAGE%" || goto failed
call :replace || goto failed
del notepadpp.zip
goto done

:vlc
set "DEST=%ProgramFiles%\VideoLAN\VLC"
rd /s /q vlc 2>nul
%Z% x -y -bso0 -bsp1 vlc.7z -ovlc || goto failed
md "%ProgramFiles%\VideoLAN" 2>nul
set "VLC="
for /d %%d in (vlc\*) do if exist "%%d\vlc.exe" set "VLC=%%d"
if not defined VLC goto failed
call :replace "%VLC%" || goto failed
if not exist "%DEST%\vlc.exe" goto failed
rem Its question about the network at the first start is answered with no.
md "%APPDATA%\vlc" 2>nul
if not exist "%APPDATA%\vlc\vlcrc" (echo [qt]& echo qt-privacy-ask=0& echo [core]& echo metadata-network-access=0) >"%APPDATA%\vlc\vlcrc"
rd /s /q vlc
del vlc.7z
goto done

:chrome
set "DEST=%ProgramFiles%\Google\Chrome\Application"
rem An MSI with an installer, with an archive, with another installer, with the browser.
rd /s /q chrome 2>nul
echo   1 of 4
%Z% e -y -bso0 -bsp1 chrome.msi Binary.GoogleChromeInstaller -ochrome || goto failed
echo   2 of 4
%Z% e -y -bso0 -bsp1 -r chrome\Binary.GoogleChromeInstaller updater.7z -ochrome
if not exist chrome\updater.7z goto failed
del chrome\Binary.GoogleChromeInstaller
echo   3 of 4
%Z% e -y -bso0 -bsp1 -r chrome\updater.7z *_chrome_installer.exe -ochrome || goto failed
del chrome\updater.7z
for %%f in (chrome\*_chrome_installer.exe) do %Z% e -y -bso0 -bsp1 -r "%%f" chrome.7z -ochrome
if not exist chrome\chrome.7z goto failed
del chrome\*_chrome_installer.exe
echo   4 of 4
%Z% x -y -bso0 -bsp1 chrome\chrome.7z -ochrome || goto failed
del chrome\chrome.7z
if not exist chrome\Chrome-bin\chrome.exe goto failed
md "%ProgramFiles%\Google\Chrome" 2>nul
call :replace "chrome\Chrome-bin" || goto failed
del chrome.msi
if not exist "%DEST%\chrome.exe" goto failed
rd /s /q chrome
goto done

:everything
set "DEST=%ProgramFiles%\Everything"
%Z% x -y -bso0 -bsp1 everything.zip -o"%STAGE%" || goto failed
move /y "%STAGE%\EverythingARM64.exe" "%STAGE%\Everything.exe" >nul || goto failed
rem It reads the list of files from an NTFS disk, which there is none of here, so it is told to go through the folders. Closed, it ends, and does not stay in the memory.
if exist "%DEST%\Everything.ini" copy /y "%DEST%\Everything.ini" "%STAGE%\Everything.ini" >nul || goto failed
if not exist "%STAGE%\Everything.ini" (echo [Everything]& echo auto_include_fixed_volumes=0& echo folders="C:\\"& echo folder_monitor_changes=1& echo check_for_updates_on_startup=0& echo run_in_background=0& echo show_tray_icon=0) >"%STAGE%\Everything.ini"
call :replace || goto failed
del everything.zip
goto done

:openssh
set "DEST=%SystemRoot%\System32\OpenSSH"
rem The archive has the client in a folder of its own: OpenSSH-ARM64, which becomes System32\OpenSSH.
rd /s /q openssh 2>nul
%Z% x -y -bso0 -bsp1 openssh.zip -oopenssh || goto failed
if not exist openssh\OpenSSH-ARM64\ssh.exe goto failed
call :replace "openssh\OpenSSH-ARM64" || goto failed
rd openssh 2>nul
if not exist "%DEST%\ssh.exe" goto failed
del openssh.zip
goto done

:replace
rem The shell checks the fixed destination, keeps personal files, and swaps the
rem directories only after the full update has been unpacked and checked.
if not "%~1"=="" move "%~1" "%STAGE%" >nul || exit /b 1
"%SystemRoot%\System32\pntshell.exe" activate %PROGRAM_ID%
exit /b %errorlevel%

:failed
echo.
echo   This did not work. Is there enough free space on the phone? Please try again.
pause
exit /b 1

:done
if not "%1"=="7zip" (
    >"%DEST%\.paddesk-menu" echo menu:%1
)
>"%1.done" echo menu:%1
"%SystemRoot%\System32\pntshell.exe" record %1 || goto failed
if "%1"=="openssh" (
    endlocal
    cd /d "%USERPROFILE%"
    title OpenSSH
    cls
    ssh
)
