# Tested with PowerShell 7 on Windows. Supply the path of Zig 0.17.0.
[CmdletBinding()]
param(
    [Parameter(Mandatory=$true)][ValidateNotNullOrEmpty()][string]$Zig,
    [ValidateSet('all','arm64','x86','x64')][string]$Arch = 'all'
)
$ErrorActionPreference = 'Stop'
$compiler = (Get-Item -LiteralPath $Zig).FullName
$version = & $compiler version
if ($LASTEXITCODE -ne 0 -or $version -ne '0.17.0') {
    throw "Expected Zig 0.17.0, got '$version'."
}
$root = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..\..\..\build\tablet-tests'))

function Assert-PadTestImage([string]$Path, [int]$Machine) {
    $bytes = [IO.File]::ReadAllBytes($Path)
    $pe = [BitConverter]::ToInt32($bytes,60)
    if ([BitConverter]::ToUInt16($bytes,0) -ne 0x5a4d -or
        [BitConverter]::ToUInt32($bytes,$pe) -ne 0x4550 -or
        [BitConverter]::ToUInt16($bytes,$pe+4) -ne $Machine -or
        [BitConverter]::ToUInt16($bytes,$pe+92) -ne 3) {
        throw "Unexpected Windows console executable format for $Path."
    }
}
$targets = [ordered]@{
    arm64 = @('aarch64', 0xaa64)
    x86   = @('x86',     0x014c)
    x64   = @('x86_64',  0x8664)
}
$graphics = @('-ld3d11','-ldxgi','-ldxguid','-luser32','-lgdi32')
$tests = [ordered]@{
    present_parts  = @('-O1') + $graphics
    present_scroll = @('-O1') + $graphics
    present_twin   = @('-O1') + $graphics
    present_pause  = @('-O1') + $graphics
    split          = @('-O2','-ld3d9','-ld3dcompiler_47') + $graphics
    mapstress      = @('-O2','-ld3d11')
}

$null = [IO.Directory]::CreateDirectory($root)
Push-Location -LiteralPath $root
try {
    foreach ($name in $targets.Keys) {
        if ($Arch -ne 'all' -and $Arch -ne $name) { continue }
        $folder = Join-Path $root $name
        $null = [IO.Directory]::CreateDirectory($folder)
        $target = $targets[$name][0] + '-windows-gnu'
        foreach ($test in $tests.Keys) {
            $cpp = Join-Path $PSScriptRoot "$test.cpp"
            $exe = Join-Path $folder "$test.exe"
            $options = $tests[$test]
            Write-Host "Building $name/$test.exe"
            & $compiler c++ -target $target -std=c++17 -s -fno-exceptions -fno-rtti -Wall -Wextra -Wno-pragma-pack $cpp @options -o $exe
            if ($LASTEXITCODE -ne 0) { throw "Build failed for $name/$test." }
            Assert-PadTestImage -Path $exe -Machine $targets[$name][1]
        }
    }
    Write-Host "Verified output in $root"
}
finally {
    Pop-Location
}
