# Finds the MSVC compiler and a Windows SDK, and puts them in this PowerShell's environment. Dot-source it.
# Uses an installed Windows SDK when there is one, else the headers and libraries scripts\setup-deps.ps1 fetched.
$script:Root = Split-Path $PSScriptRoot -Parent
$script:Deps = Join-Path $Root '.deps'

function Find-Msvc {
    $roots = @()
    $vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
    if (Test-Path $vswhere) { $roots += & $vswhere -products * -prerelease -sort -property installationPath }
    $roots += Get-ChildItem "$env:ProgramFiles\Microsoft Visual Studio\*\*" -Directory -ErrorAction SilentlyContinue | ForEach-Object FullName
    foreach ($r in $roots) {
        $tools = Get-ChildItem "$r\VC\Tools\MSVC" -Directory -ErrorAction SilentlyContinue | Sort-Object { [version]$_.Name } -Descending
        foreach ($t in $tools) { if (Test-Path "$($t.FullName)\bin\Hostx64\x64\cl.exe") { return $t.FullName } }
    }
    throw 'No MSVC x64 compiler found. Install Visual Studio (or its Build Tools) with "Desktop development with C++".'
}

function Find-Sdk {
    $kits = "${env:ProgramFiles(x86)}\Windows Kits\10"
    if (Test-Path "$kits\Include") {
        foreach ($v in Get-ChildItem "$kits\Include" -Directory | Sort-Object Name -Descending) {
            if ((Test-Path "$($v.FullName)\um\windows.h") -and (Test-Path "$kits\Lib\$($v.Name)\um\x64\kernel32.lib")) {
                return @{ Include = $v.FullName; Um = "$kits\Lib\$($v.Name)\um\x64"; Ucrt = "$kits\Lib\$($v.Name)\ucrt\x64" }
            }
        }
    }
    $inc = Get-ChildItem "$Deps\microsoft.windows.sdk.cpp\c\Include" -Directory -ErrorAction SilentlyContinue | Select-Object -First 1
    $lib = "$Deps\microsoft.windows.sdk.cpp.x64\c"
    if ($inc -and (Test-Path "$lib\um\x64\kernel32.lib")) { return @{ Include = $inc.FullName; Um = "$lib\um\x64"; Ucrt = "$lib\ucrt\x64" } }
    throw 'No Windows SDK found. Run scripts\setup-deps.ps1 first.'
}

$msvc = Find-Msvc
$sdk = Find-Sdk
$env:INCLUDE = "$msvc\include;$($sdk.Include)\ucrt;$($sdk.Include)\um;$($sdk.Include)\shared"
$env:LIB = "$msvc\lib\x64;$($sdk.Um);$($sdk.Ucrt)"
$env:PATH = "$msvc\bin\Hostx64\x64;$env:PATH"
$script:MsvcVersion = Split-Path $msvc -Leaf
