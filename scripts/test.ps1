<#
Builds and runs every test.

  unit   the parts that need no game: maths, JSON, scenes, saves, the menu
  host   the real SpoonerVI.asi in a stand-in for ViceHook.dll with a small world of its own (tests\sim),
         used by pressing keys. It shows that the plugin does what it means to, not what the game does with it.

  .\scripts\test.ps1             everything
  .\scripts\test.ps1 -Only scene only the tests whose name has "scene"
#>
param([string]$Only = '', [switch]$FromBuild)
$ErrorActionPreference = 'Stop'
if (-not $FromBuild) { & "$PSScriptRoot\build.ps1" -Test:$false }
. "$PSScriptRoot\toolchain.ps1"
$sdkDir = Join-Path $Deps 'vicehook\SDK'
$build = Join-Path $Root 'build'; $dir = Join-Path $build 'tests'; $obj = Join-Path $build 'obj\tests'
New-Item -ItemType Directory -Force $dir, "$obj\unit", "$obj\sim", "$obj\host", "$dir\pictures" | Out-Null

$common = @('/nologo', '/MP', '/std:c++20', '/permissive-', '/utf-8', '/EHsc', '/O2', '/MT', '/W4', '/WX', '/external:W0', "/external:I$sdkDir\inc", "/external:I$sdkDir\sim", '/DUNICODE', '/D_UNICODE', '/DNOMINMAX', '/D_CRT_SECURE_NO_WARNINGS', "/I$Root\src", "/I$Root\tests", "/I$Root\tests\sim")
# The core and the menu are the plugin's own objects: what is tested is what ships.
$core = @(Get-ChildItem "$Root\src\core\*.cpp" | ForEach-Object { "$build\obj\plugin\$($_.BaseName).obj" })
$menu = @("$build\obj\plugin\menu.obj", "$build\obj\plugin\view.obj")
$programs = @(
    @{ Out = "$dir\unit.exe"; Args = @('/DNOGDI', "/Fo$obj\unit\", "/Fe$dir\unit.exe") + @(Get-ChildItem "$Root\tests\unit\*.cpp" | ForEach-Object FullName) + $core + $menu + @('user32.lib') },
    @{ Out = "$dir\ViceHook.dll"; Args = @("/Fo$obj\sim\", "/Fe$dir\ViceHook.dll", '/LD', "$Root\tests\sim\vicehook_sim.cpp", '/link', 'user32.lib', 'gdiplus.lib') },
    @{ Out = "$dir\host.obj"; Args = @('/c', "/Fo$dir\host.obj", "$Root\tests\sim\host.cpp") })
# Side by side, and only what is older than a source or a header.
$newest = (Get-ChildItem "$Root\tests", "$Root\src" -Recurse -File | Sort-Object LastWriteTime -Descending | Select-Object -First 1).LastWriteTime
$compiles = @()
foreach ($p in $programs) {
    if ((Test-Path $p.Out) -and (Get-Item $p.Out).LastWriteTime -gt $newest) { continue }
    $response = "$obj\cl$($compiles.Count).rsp"
    [IO.File]::WriteAllLines($response, [string[]](($common + $p.Args) | ForEach-Object { if ($_ -match '[\s]') { '"' + ($_ -replace '\\$', '\\') + '"' } else { $_ } }))
    $c = Start-Process cl.exe "@`"$response`"" -PassThru -NoNewWindow -RedirectStandardOutput "$response.log"
    $null = $c.Handle
    $compiles += @{ Process = $c; Log = "$response.log" }
}
$failed = $false
foreach ($c in $compiles) { $c.Process.WaitForExit(); if ($c.Process.ExitCode) { $failed = $true; Get-Content $c.Log } }
if ($failed) { throw 'a test did not compile' }
& link.exe /nologo "/OUT:$dir\host.exe" "$dir\host.obj" @core "$dir\ViceHook.lib" user32.lib gdiplus.lib
if ($LASTEXITCODE) { throw 'the test host did not link' }

# Each run has a mods folder of its own, so they go side by side.
$groups = if ($Only) { @($Only) } else { @('smoke', 'start', 'player', 'vehicle', 'spooner', 'ped:', 'outfit', 'scene', 'world', 'teleport', 'trouble', 'settings', 'plugins', 'pictures') }
$runs = @()
$n = 0
foreach ($g in $groups) {
    $mods = "$dir\mods$n"
    if (Test-Path $mods) { Remove-Item -Recurse -Force $mods }
    New-Item -ItemType Directory -Force $mods | Out-Null
    Copy-Item "$build\out\*" $mods -Recurse
    $runs += @{ Name = $g; Log = "$dir\host$n.log"; Exe = "$dir\host.exe"; Args = "`"$mods`" `"$Root\src`" `"$dir\pictures`" `"$g`"" }
    $n++
}
$temp = "$dir\temp"
if (Test-Path $temp) { Remove-Item -Recurse -Force $temp }
New-Item -ItemType Directory -Force $temp | Out-Null
$runs += @{ Name = 'unit'; Log = "$dir\unit.log"; Exe = "$dir\unit.exe"; Args = "`"$Root\data\catalog`" `"$temp`"" + $(if ($Only) { " `"$Only`"" }) }
foreach ($r in $runs) {
    $r.Process = Start-Process $r.Exe $r.Args -PassThru -WindowStyle Hidden -RedirectStandardOutput $r.Log
    $null = $r.Process.Handle  # without it the exit code is lost
}
$bad = 0
foreach ($r in $runs) {
    if (-not $r.Process.WaitForExit(120000)) { $r.Process.Kill(); Add-Content $r.Log 'FAIL  took more than two minutes' }
    $text = Get-Content $r.Log
    # With -Only, a program that has no such test is no failure.
    $none = $Only -and ($text -match '^0 tests')
    $text | Where-Object { $_ -match '^(PASS|FAIL)|^    ' -or $_ -match 'tests,' } | ForEach-Object { "  [$($r.Name)] $_" }
    if ($r.Process.ExitCode -ne 0 -and -not $none) { $bad++; "  [$($r.Name)] FAIL  exit code $($r.Process.ExitCode)" }
}
# Speed is measured alone, not beside the others.
if (-not $Only) {
    & "$dir\host.exe" "$dir\mods0" "$Root\src" "$dir\pictures" 'speed' | ForEach-Object { "  [speed] $_" }
    if ($LASTEXITCODE) { $bad++ }
}
if ($bad) { throw "$bad test program(s) failed" }
'All tests passed'
