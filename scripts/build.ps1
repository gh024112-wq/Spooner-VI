<#
Builds SPOONER-VI with MSVC. No project files: cl and link are called here.

  .\scripts\build.ps1            build\out\SpoonerVI.asi and what goes beside it
  .\scripts\build.ps1 -Test      also builds the tests and runs them
  .\scripts\build.ps1 -Package   also makes dist\SPOONER-VI-<version>.zip, and one for Keystone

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
New-Item -ItemType Directory -Force $obj, "$obj\plugin", "$obj\adapter", "$out\SpoonerVI\catalog", "$build\tests" | Out-Null
$version = (Get-Content "$Root\VERSION" -Raw).Trim()
$header = "#pragma once`n#define SPOONER_VERSION `"$version`"`n"
if (-not (Test-Path "$obj\version.h") -or (Get-Content "$obj\version.h" -Raw) -ne $header) { [IO.File]::WriteAllText("$obj\version.h", $header) }

# Compiles SOURCES into DIR, only those older than their object unless a header changed.
function Compile([string[]]$Sources, [string]$Dir, [string[]]$More = @()) {
    $newest = (Get-ChildItem "$Root\src", "$obj\version.h" -Recurse -Include *.h | Sort-Object LastWriteTime -Descending | Select-Object -First 1).LastWriteTime
    $names = $Sources | ForEach-Object { [IO.Path]::GetFileNameWithoutExtension($_) }
    $stale = @($Sources | Where-Object {
        $o = Join-Path $Dir ([IO.Path]::GetFileNameWithoutExtension($_) + '.obj')
        -not (Test-Path $o) -or (Get-Item $o).LastWriteTime -lt (Get-Item $_).LastWriteTime -or (Get-Item $o).LastWriteTime -lt $newest
    })
    if (($names | Sort-Object -Unique).Count -ne $names.Count) { throw 'two source files have the same name' }
    if (-not $stale) { return }
    $flags = @('/nologo', '/c', '/MP', '/std:c++20', '/permissive-', '/utf-8', '/EHsc', '/O2', '/MT', '/Gy', '/Zi', '/W4', '/WX',
        '/external:W0', '/DUNICODE', '/D_UNICODE', '/DNOMINMAX', '/DWIN32_LEAN_AND_MEAN', '/D_CRT_SECURE_NO_WARNINGS',
        "/I$Root\src", "/I$obj", "/Fo$Dir\", "/Fd$Dir\vc.pdb") + $More + $stale
    & cl.exe @flags
    if ($LASTEXITCODE) { throw "compile failed" }
}
function Link([string[]]$Arguments) {
    & link.exe /nologo /MACHINE:X64 /INCREMENTAL:NO /DEBUG /OPT:REF /OPT:ICF /DYNAMICBASE /NXCOMPAT /HIGHENTROPYVA @Arguments
    if ($LASTEXITCODE) { throw 'link failed' }
}

& "$PSScriptRoot\gen-natives.ps1" -Check | Out-Null
# The core is compiled without the SDK in reach: only an adapter may know which host it is in.
$all = @(Get-ChildItem "$Root\src" -Recurse -Filter *.cpp | ForEach-Object FullName)
$adapters = @($all | Where-Object { $_ -like '*\src\host\vicehook\*' })
$core = @($all | Where-Object { $_ -notin $adapters })
Compile $core "$obj\plugin"
Compile $adapters "$obj\adapter" @('/external:I', "$sdkDir\inc")
$objects = @(@{ Dir = "$obj\plugin"; Of = $core }, @{ Dir = "$obj\adapter"; Of = $adapters } | ForEach-Object { $d = $_.Dir; $_.Of | ForEach-Object { Join-Path $d ([IO.Path]::GetFileNameWithoutExtension($_) + '.obj') } })
Link (@('/DLL', "/OUT:$out\SpoonerVI.asi", "/PDB:$build\SpoonerVI.pdb", "/PDBALTPATH:SpoonerVI.pdb", "/IMPLIB:$obj\SpoonerVI.lib") + $objects + @("$sdkDir\lib\ViceHook.lib", 'user32.lib', 'shell32.lib', 'kernel32.lib'))
Copy-Item "$Root\data\catalog\*.tsv" "$out\SpoonerVI\catalog" -Force
$manifest = (Get-Content "$Root\data\SpoonerVI.manifest.ini" -Raw) -replace '@VERSION@', $version
[IO.File]::WriteAllText("$out\SpoonerVI.manifest.ini", $manifest)
Write-Host "Built $out\SpoonerVI.asi ($version, MSVC $MsvcVersion)"

if ($Test) { & "$PSScriptRoot\test.ps1" -FromBuild }

if ($Package) {
    Add-Type -AssemblyName System.IO.Compression, System.IO.Compression.FileSystem
    $dist = Join-Path $Root 'dist'; $stage = Join-Path $build 'package'
    if (Test-Path $stage) { Remove-Item -Recurse -Force $stage }
    New-Item -ItemType Directory -Force $dist, "$stage\mods", "$stage\docs" | Out-Null
    Copy-Item "$out\*" "$stage\mods" -Recurse
    Copy-Item "$Root\docs\INSTALL.md", "$Root\docs\COMPATIBILITY.md", "$Root\docs\FEATURES.md", "$Root\docs\USING.md" "$stage\docs"
    Copy-Item "$Root\README.md", "$Root\LICENSE", "$Root\THIRD-PARTY.md" $stage
    Copy-Item "$Root\licenses" $stage -Recurse
    # The same plugin as a Keystone mod: one folder, named by its id, laid out like VISE's own.
    $mod = [IO.File]::ReadAllText("$Root\data\keystone\mod.json") -replace '@VERSION@', $version
    $id = ($mod | ConvertFrom-Json).id
    $keystone = Join-Path $build 'package-keystone'
    if (Test-Path $keystone) { Remove-Item -Recurse -Force $keystone }
    New-Item -ItemType Directory -Force "$keystone\$id\plugins" | Out-Null
    [IO.File]::WriteAllText("$keystone\$id\mod.json", $mod)
    Copy-Item "$out\*" "$keystone\$id\plugins" -Recurse
    Copy-Item "$Root\LICENSE", "$Root\THIRD-PARTY.md", "$Root\licenses" "$keystone\$id" -Recurse
    if (-not (Test-Path (Join-Path "$keystone\$id" ($mod | ConvertFrom-Json).entry))) { throw 'mod.json names an entry that is not there' }
    foreach ($p in @{ From = $stage; Name = "SPOONER-VI-$version" }, @{ From = $keystone; Name = "SPOONER-VI-$version-keystone" }) {
        $zip = "$dist\$($p.Name).zip"
        if (Test-Path $zip) { Remove-Item $zip }
        # Not Compress-Archive: Windows PowerShell's writes names with "\", which other programs may not read as folders.
        $archive = [IO.Compression.ZipFile]::Open($zip, 'Create')
        try {
            foreach ($f in Get-ChildItem $p.From -Recurse -File | Sort-Object FullName) {
                $name = $f.FullName.Substring($p.From.Length + 1).Replace('\', '/')
                [IO.Compression.ZipFileExtensions]::CreateEntryFromFile($archive, $f.FullName, $name) | Out-Null
            }
        } finally { $archive.Dispose() }
        $hash = (Get-FileHash $zip -Algorithm SHA256).Hash.ToLower()
        [IO.File]::WriteAllText("$zip.sha256", "$hash  $($p.Name).zip`n")
        Write-Host "Packed $zip`n$hash"
    }
}
