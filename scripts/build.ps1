<#
Builds SPOONER-VI with MSVC. No project files: cl and link are called here.

  .\scripts\build.ps1            build\out\SpoonerVI.asi and what goes beside it
  .\scripts\build.ps1 -Test      also builds the tests and runs them
  .\scripts\build.ps1 -Package   also makes dist\SPOONER-VI-<version>.zip

Run scripts\setup-deps.ps1 once first.
#>
param([switch]$Test, [switch]$Package, [switch]$Clean)
$ErrorActionPreference = 'Stop'
. "$PSScriptRoot\toolchain.ps1"
$sdkDir = Join-Path $Deps 'vicehook\SDK'
if (-not (Test-Path "$sdkDir\inc\main.h")) { throw 'The ViceHook SDK is missing. Run scripts\setup-deps.ps1 first.' }
$build = Join-Path $Root 'build'
if ($Clean -and (Test-Path $build)) { Remove-Item -Recurse -Force $build }
$obj = Join-Path $build 'obj'; $out = Join-Path $build 'out'
New-Item -ItemType Directory -Force $obj, "$obj\plugin", "$out\SpoonerVI\catalog", "$build\tests" | Out-Null
$version = (Get-Content "$Root\VERSION" -Raw).Trim()
$header = "#pragma once`n#define SPOONER_VERSION `"$version`"`n"
if (-not (Test-Path "$obj\version.h") -or (Get-Content "$obj\version.h" -Raw) -ne $header) { [IO.File]::WriteAllText("$obj\version.h", $header) }

# Compiles SOURCES into DIR, only those older than their object unless a header changed.
function Compile([string[]]$Sources, [string]$Dir, [string[]]$More = @()) {
    $newest = (Get-ChildItem "$Root\src", "$Root\tests" -Recurse -Include *.h | Sort-Object LastWriteTime -Descending | Select-Object -First 1).LastWriteTime
    $names = $Sources | ForEach-Object { [IO.Path]::GetFileNameWithoutExtension($_) }
    $stale = @($Sources | Where-Object {
        $o = Join-Path $Dir ([IO.Path]::GetFileNameWithoutExtension($_) + '.obj')
        -not (Test-Path $o) -or (Get-Item $o).LastWriteTime -lt (Get-Item $_).LastWriteTime -or (Get-Item $o).LastWriteTime -lt $newest
    })
    if (($names | Sort-Object -Unique).Count -ne $names.Count) { throw 'two source files have the same name' }
    if (-not $stale) { return }
    $flags = @('/nologo', '/c', '/MP', '/std:c++20', '/permissive-', '/utf-8', '/EHsc', '/O2', '/MT', '/Gy', '/Zi', '/W4', '/WX',
        '/external:W0', '/external:I', "$sdkDir\inc", '/DUNICODE', '/D_UNICODE', '/DNOMINMAX', '/DWIN32_LEAN_AND_MEAN', '/D_CRT_SECURE_NO_WARNINGS',
        "/I$Root\src", "/I$obj", "/Fo$Dir\", "/Fd$Dir\vc.pdb") + $More + $stale
    & cl.exe @flags
    if ($LASTEXITCODE) { throw "compile failed" }
}
function Link([string[]]$Arguments) {
    & link.exe /nologo /MACHINE:X64 /INCREMENTAL:NO /DEBUG /OPT:REF /OPT:ICF /DYNAMICBASE /NXCOMPAT /HIGHENTROPYVA @Arguments
    if ($LASTEXITCODE) { throw 'link failed' }
}

$sources = @(Get-ChildItem "$Root\src" -Recurse -Filter *.cpp | ForEach-Object FullName)
Compile $sources "$obj\plugin"
$objects = @(Get-ChildItem "$obj\plugin" -Filter *.obj | ForEach-Object FullName)
Link (@('/DLL', "/OUT:$out\SpoonerVI.asi", "/PDB:$build\SpoonerVI.pdb", "/PDBALTPATH:SpoonerVI.pdb", "/IMPLIB:$obj\SpoonerVI.lib") + $objects + @("$sdkDir\lib\ViceHook.lib", 'user32.lib', 'shell32.lib', 'kernel32.lib'))
Copy-Item "$Root\data\catalog\*.tsv" "$out\SpoonerVI\catalog" -Force
$manifest = (Get-Content "$Root\data\SpoonerVI.manifest.ini" -Raw) -replace '@VERSION@', $version
[IO.File]::WriteAllText("$out\SpoonerVI.manifest.ini", $manifest)
Write-Host "Built $out\SpoonerVI.asi ($version, MSVC $MsvcVersion)"

if ($Test) { & "$PSScriptRoot\test.ps1" -FromBuild }

if ($Package) {
    $dist = Join-Path $Root 'dist'; $stage = Join-Path $build 'package'
    if (Test-Path $stage) { Remove-Item -Recurse -Force $stage }
    New-Item -ItemType Directory -Force $dist, "$stage\mods", "$stage\docs" | Out-Null
    Copy-Item "$out\*" "$stage\mods" -Recurse
    Copy-Item "$Root\docs\INSTALL.md", "$Root\docs\FEATURES.md", "$Root\docs\USING.md" "$stage\docs"
    Copy-Item "$Root\README.md", "$Root\LICENSE", "$Root\THIRD-PARTY.md" $stage
    Copy-Item "$Root\licenses" $stage -Recurse
    $zip = "$dist\SPOONER-VI-$version.zip"
    if (Test-Path $zip) { Remove-Item $zip }
    Compress-Archive "$stage\*" $zip
    $hash = (Get-FileHash $zip -Algorithm SHA256).Hash.ToLower()
    [IO.File]::WriteAllText("$zip.sha256", "$hash  SPOONER-VI-$version.zip`n")
    Write-Host "Packed $zip`n$hash"
}
