#!/usr/bin/env bash
# Writes a resource script that says what a Windows file of ours is: who made it, what it is for, which version.
# Windows shows that in Properties and Task Manager, and virus scanners take files that say nothing about
# themselves for suspicious.
#   scripts/version_rc.sh NAME "DESCRIPTION" > build/guest/rc/NAME.rc      NAME with .dll or .exe
set -euo pipefail
cd "$(dirname "$0")/.."
read -r version _ < app/paddesk/version
[ -n "$version" ] || { echo "no version in app/paddesk/version" >&2; exit 1; }
case $1 in *.exe) type=0x1 ;; *) type=0x2 ;; esac  # a program, or a library
cat <<RC
1 VERSIONINFO
FILEVERSION ${version//./,},0
PRODUCTVERSION ${version//./,},0
FILEFLAGSMASK 0x3f
FILEOS 0x40004
FILETYPE $type
BEGIN
    BLOCK "StringFileInfo"
    BEGIN
        BLOCK "040904B0"
        BEGIN
            VALUE "CompanyName", "PadDesk"
            VALUE "FileDescription", "$2"
            VALUE "FileVersion", "$version"
            VALUE "InternalName", "${1%.*}"
            VALUE "LegalCopyright", "PadDesk and PocketNT contributors, GPL-3.0, https://github.com/linerpanty/PadDesk"
            VALUE "OriginalFilename", "$1"
            VALUE "ProductName", "PadDesk"
            VALUE "ProductVersion", "$version"
        END
    END
    BLOCK "VarFileInfo"
    BEGIN
        VALUE "Translation", 0x409, 1200
    END
END
RC
