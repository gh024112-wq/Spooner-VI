<#
Builds and runs every test.

  unit   the parts that need no game: maths, JSON, scenes, saves, the menu
  host   the real SpoonerVI.asi in a stand-in for ViceHook.dll with a small world of its own (tests\sim),
         used by pressing keys. It shows that the plugin does what it means to, not what the game does with it.
         The stand-in comes in three makes: ViceHook 0.38's calls, those of VISE's bridge (0.34), and only the
         few the plugin can't do without. It also runs under the runtimes' program names.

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
$simSource = "$Root\tests\sim\vicehook_sim.cpp"
$programs = @(
    @{ Out = "$dir\unit.exe"; Args = @('/DNOGDI', "/Fo$obj\unit\", "/Fe$dir\unit.exe") + @(Get-ChildItem "$Root\tests\unit\*.cpp" | ForEach-Object FullName) + $core + $menu + @("$build\obj\plugin\runtimes.obj", 'user32.lib'); From = "$Root\tests\unit", "$Root\tests\check.h", "$Root\src\core", "$Root\src\ui", "$Root\src\host" },
    @{ Out = "$obj\sim\vicehook_sim.obj"; Args = @('/c', "/Fo$obj\sim\", $simSource); From = $simSource, "$Root\tests\sim\sim.h", "$Root\src\core" },
    @{ Out = "$dir\host.obj"; Args = @('/c', "/Fo$dir\host.obj", "$Root\tests\sim\host.cpp"); From = "$Root\tests\sim\host.cpp", "$Root\tests\sim\sim.h", "$Root\tests\check.h", "$Root\src\core" })
# Side by side, and only what is older than a source or a header.
$compiles = @()
foreach ($p in $programs) {
    $newest = (Get-ChildItem $p.From -Recurse -File | Sort-Object LastWriteTime -Descending | Select-Object -First 1).LastWriteTime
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
# The stand-in host in three makes, each in a folder of its own: they differ in what they export.
$calls = [regex]::Matches([IO.File]::ReadAllText($simSource), '(?m)^VH_API [^;{]*?(\w+)\([^;{]*\{') | ForEach-Object { $_.Groups[1].Value } | Sort-Object -Unique
$base = & dumpbin.exe /nologo /imports:ViceHook.dll "$build\out\SpoonerVI.asi" | ForEach-Object { if ($_ -match '^\s+[0-9A-F]+ (\w+)$') { $Matches[1] } }
if (@($base).Count -lt 10 -or @($base | Where-Object { $_ -notin $calls })) { throw 'the stand-in lacks a call the plugin imports' }
$makes = @(
    @{ Name = 'full'; Hook = '002600'; Calls = $calls },
    # What VISE's bridge exports (scripts\test-hosts.ps1 checks that against VISE itself).
    @{ Name = 'vise034'; Hook = '002200'; Calls = @($calls | Where-Object { $_ -notin 'gravityGet', 'gravitySet', 'gravityReset' }) },
    @{ Name = 'bare'; Hook = '002600'; Calls = $base })
foreach ($m in $makes) {
    $d = "$dir\$($m.Name)"
    New-Item -ItemType Directory -Force $d | Out-Null
    [IO.File]::WriteAllLines("$d\ViceHook.def", [string[]](@('LIBRARY ViceHook', 'EXPORTS') + $m.Calls))
    & link.exe /nologo /DLL "/OUT:$d\ViceHook.dll" "/DEF:$d\ViceHook.def" "/IMPLIB:$d\ViceHook.lib" "$obj\sim\vicehook_sim.obj" user32.lib gdiplus.lib | Where-Object { $_ -notmatch 'Creating library' }
    if ($LASTEXITCODE) { throw 'the stand-in host did not link' }
    & link.exe /nologo "/OUT:$d\host.exe" "$dir\host.obj" @core "$d\ViceHook.lib" user32.lib gdiplus.lib
    if ($LASTEXITCODE) { throw 'the test host did not link' }
}

# Each run has a mods folder of its own, so they go side by side.
$runs = @()
function Add-Run([string]$Make, [string]$Filter, [string]$Program = 'host.exe') {
    $n = $script:runs.Count
    $mods = "$dir\mods$n"
    if (Test-Path $mods) { Remove-Item -Recurse -Force $mods }
    New-Item -ItemType Directory -Force $mods | Out-Null
    Copy-Item "$build\out\*" $mods -Recurse
    $exe = "$dir\$Make\$Program"
    if ($Program -ne 'host.exe') { Copy-Item "$dir\$Make\host.exe" $exe -Force }
    $name = $(if ($Make -eq 'full') { '' } else { "$Make " }) + $(if ($Program -eq 'host.exe') { $Filter } else { $Program })
    $script:runs += @{ Name = $name; Log = "$dir\run$n.log"; Exe = $exe; Hook = ($makes | Where-Object Name -eq $Make).Hook; Args = "`"$mods`" `"$Root\src`" `"$dir\pictures`" `"$Filter`"" }
}
if ($Only) { Add-Run 'full' $Only }
else {
    $groups = 'smoke', 'start', 'player', 'vehicle', 'spooner', 'ped:', 'outfit', 'scene', 'teleport', 'trouble', 'settings', 'plugins'
    foreach ($g in $groups + 'world', 'compat: a host that says', 'compat: a host that can', 'compat: natives', 'compat: an', 'compat: a second', 'runtime', 'pictures') { Add-Run 'full' $g }
    foreach ($g in $groups + 'vise034') { Add-Run 'vise034' $g }
    Add-Run 'bare' 'bare'
    foreach ($p in 'vodka.exe', 'larp.exe', 'victory-nvidia.exe', 'suspect-native.exe', 'tequila.exe', 'darner.exe') { Add-Run 'full' 'runtime: the plugin knows' $p }
}
$temp = "$dir\temp"
if (Test-Path $temp) { Remove-Item -Recurse -Force $temp }
New-Item -ItemType Directory -Force $temp | Out-Null
$runs += @{ Name = 'unit'; Log = "$dir\unit.log"; Exe = "$dir\unit.exe"; Args = "`"$Root\data\catalog`" `"$temp`"" + $(if ($Only) { " `"$Only`"" }) }
$atOnce = [Math]::Max(4, [Environment]::ProcessorCount)
foreach ($r in $runs) {
    while (@($runs | Where-Object { $_.Process -and -not $_.Process.HasExited }).Count -ge $atOnce) { Start-Sleep -Milliseconds 50 }
    $env:SIM_HOOK = $r.Hook
    $r.Process = Start-Process $r.Exe $r.Args -PassThru -WindowStyle Hidden -RedirectStandardOutput $r.Log
    $null = $r.Process.Handle  # without it the exit code is lost
}
$env:SIM_HOOK = $null
$bad = 0
foreach ($r in $runs) {
    if (-not $r.Process.WaitForExit(120000)) { $r.Process.Kill(); Add-Content $r.Log 'FAIL  took more than two minutes' }
    $text = Get-Content $r.Log
    # With -Only, a program that has no such test is no failure.
    $none = $Only -and ($text -match '^0 tests')
    $text | Where-Object { $_ -match '^(PASS|FAIL)|^    ' -or $_ -match 'tests,' } | ForEach-Object { "  [$($r.Name)] $_" }
    if ($r.Process.ExitCode -ne 0 -and -not $none) {
        $bad++
        "  [$($r.Name)] FAIL  exit code $($r.Process.ExitCode)"
        # GitHub shows these to everyone; its logs need an account.
        if ($env:GITHUB_ACTIONS) { $text | Where-Object { $_ -match 'FAIL' } | Select-Object -First 8 | ForEach-Object { "::error::[$($r.Name)] $($_.Trim())" } }
    }
}
# Speed is measured alone, not beside the others.
if (-not $Only) {
    & "$dir\full\host.exe" "$dir\mods0" "$Root\src" "$dir\pictures" 'speed' | ForEach-Object { "  [speed] $_" }
    if ($LASTEXITCODE) { $bad++ }
}
if ($bad) { throw "$bad test program(s) failed" }
'All tests passed'
