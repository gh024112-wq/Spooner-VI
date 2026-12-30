<#
Runs SpoonerVI.asi in the real code of other projects, built from their public sources at fixed commits:

  VISE      its core, plugin manager and ViceHook bridge (MIT)          https://github.com/letilav0/VISE
  Keystone  its loader (MIT or Apache-2.0)                              https://github.com/dazacode/keystone

and in the orders in which runtimes load a mods folder. The game is still the stand-in of tests\sim: this shows that the
plugin loads, starts, draws, answers keys and unloads there, not that a feature works in the game.

Run scripts\build.ps1 -Test first. The sources go to .deps\hosts and are in no release. The first run takes some minutes.
  -Vise, -Keystone   a folder with a clone to fetch from, in place of GitHub
  -Refused           also check that VISE refuses this .asi
#>
param([string]$Vise = 'https://github.com/letilav0/VISE', [string]$Keystone = 'https://github.com/dazacode/keystone', [string]$Refused = '')
$ErrorActionPreference = 'Stop'
. "$PSScriptRoot\toolchain.ps1"
$hosts = Join-Path $Deps 'hosts'; $build = Join-Path $Root 'build'; $dir = Join-Path $build 'hosts'
if (-not (Test-Path "$build\tests\full\ViceHook.dll")) { throw 'Run scripts\build.ps1 -Test first.' }
New-Item -ItemType Directory -Force $hosts, "$dir\core", "$dir\bridge", "$dir\test", "$dir\order" | Out-Null

function Get-Source([string]$Name, [string]$From, [string]$Commit) {
    $to = Join-Path $hosts $Name
    if (-not (Test-Path "$to\.git")) { git init -q $to }
    if ((git -C $to rev-parse -q --verify HEAD) -ne $Commit) {
        git -C $to fetch -q --depth 1 $From $Commit
        if ($LASTEXITCODE) { throw "$Name $Commit could not be fetched" }
        git -C $to -c advice.detachedHead=false checkout -q --detach $Commit
    }
    if ((git -C $to rev-parse HEAD) -ne $Commit -or (git -C $to status --porcelain)) { throw "$to is not the clean commit $Commit" }
    $to
}
$v = Get-Source 'vise' $Vise 'f7af7c8d46e415b46e5e8013a2dcfb96a3d71090'
$k = Get-Source 'keystone' $Keystone '2e094a99391b3fed05010d09b7f87f457174dabd'

# VISE's bridge also needs the SDK's C++/WinRT and WRL headers: beside the others in an installed SDK, else in the package setup-deps fetched.
$include = Split-Path ($env:INCLUDE -split ';' | Where-Object { $_ -like '*\um' } | Select-Object -First 1)
if (-not (Test-Path "$include\cppwinrt\winrt\base.h")) {
    $include = Join-Path $Deps 'winrt'
    if (-not (Test-Path "$include\.done")) {
        Add-Type -AssemblyName System.IO.Compression.FileSystem
        $zip = [IO.Compression.ZipFile]::OpenRead((Get-ChildItem "$Deps\cache\microsoft.windows.sdk.cpp.1*.nupkg" | Select-Object -First 1).FullName)
        try {
            foreach ($e in $zip.Entries) {
                if ($e.FullName -match '^c/Include/[^/]+/((cppwinrt|winrt)/[^:]+\.(h|hpp|inl))$' -and $Matches[1] -notmatch '\.\.') {
                    $to = Join-Path $include $Matches[1]
                    New-Item -ItemType Directory -Force (Split-Path $to) | Out-Null
                    [IO.Compression.ZipFileExtensions]::ExtractToFile($e, $to, $true)
                }
            }
        } finally { $zip.Dispose() }
        Set-Content "$include\.done" 'ok' -Encoding ascii
    }
}
$env:INCLUDE += ";$include\cppwinrt;$include\winrt"

# One cl or link after another in each job, the jobs side by side.
function Start-Tool([string]$Name, [string]$Tool, [string[]]$Arguments) {
    $response = "$dir\$Name.rsp"
    [IO.File]::WriteAllLines($response, [string[]]($Arguments | ForEach-Object { if ($_ -match '\s') { '"' + ($_ -replace '\\$', '\\') + '"' } else { $_ } }))
    $p = Start-Process $Tool "@`"$response`"" -PassThru -NoNewWindow -RedirectStandardOutput "$dir\$Name.log" -WorkingDirectory $dir
    $null = $p.Handle
    @{ Name = $Name; Process = $p }
}
function Wait-Tools($Jobs) {
    $bad = $false
    foreach ($j in $Jobs) { $j.Process.WaitForExit(); if ($j.Process.ExitCode) { $bad = $true; Get-Content "$dir\$($j.Name).log" | Where-Object { $_ -match 'error|LNK' } | Select-Object -First 15 } }
    if ($bad) { throw 'a host did not build' }
}
$threads = [Math]::Max(2, [int]([Environment]::ProcessorCount / 2))
$cl = @('/nologo', "/MP$threads", '/std:c++20', '/permissive-', '/utf-8', '/EHsc', '/Od', '/MT', '/w', '/DUNICODE', '/D_UNICODE', '/DVISE_RELEASE_VERSION=\"1.2.2\"', '/DVISE_RELEASE_VERSION_STR=\"1.2.2\"',
    "/I$v\sdk\include", "/I$v\sdk\compat", "/I$v\core\include", "/I$v\compat\common", "/I$v\compat\scripthookvi\include", "/I$v\compat\vicehook\include")
$cmake = [IO.File]::ReadAllText("$v\core\CMakeLists.txt")
$coreFiles = [regex]::Matches($cmake.Substring(0, $cmake.IndexOf(')')), 'src/\w+\.cpp') | ForEach-Object { "$v\core\" + $_.Value.Replace('/', '\') } | Where-Object { $_ -notlike '*shvi_bridge*' -and (Test-Path $_) }
$coreFiles = @($coreFiles) + "$v\compat\scripthookvi\src\shvi_bridge.cpp"
$libs = 'user32.lib', 'gdi32.lib', 'ole32.lib', 'windowscodecs.lib', 'ws2_32.lib', 'shell32.lib', 'advapi32.lib', 'gdiplus.lib'
$calls = [IO.File]::ReadAllLines("$build\tests\full\ViceHook.def") | Where-Object { $_ -cmatch '^\w+$' -and $_ -notmatch '^(EXPORTS|sim)' }
$have = [IO.File]::ReadAllLines("$build\tests\vise034\ViceHook.def")
[IO.File]::WriteAllLines("$dir\vise_calls.inc", [string[]]($calls | ForEach-Object { "CALL(`"$_`", $(if ($_ -in $have) { 'true' } else { 'false' }))" }))

$jobs = @()
if (-not (Test-Path "$dir\core.lib")) { $jobs += Start-Tool 'core' 'cl.exe' ($cl + @('/c', "/Fo$dir\core\") + $coreFiles) }
if (-not (Test-Path "$dir\bridge\ViceHook.dll")) {
    $jobs += Start-Tool 'bridge' 'cl.exe' ($cl + @('/DVICEHOOK_BUILDING=1', '/DVISE_VH_REVISION=\"f7af7c8\"', "/I$v\plugins\vise-menu\src", '/LD', "/Fo$dir\bridge\", "/Fe$dir\bridge\ViceHook.dll") +
        @(Get-ChildItem "$v\compat\vicehook\src\*.cpp" | ForEach-Object FullName) + @("$v\compat\common\compat_overlay.cpp", '/link', "/DEF:$v\compat\vicehook\vicehook.def", "/IMPLIB:$dir\bridge\ViceHook.lib") + $libs +
        @('d2d1.lib', 'dwrite.lib', 'windowsapp.lib', 'mfplat.lib', 'mfreadwrite.lib', 'mfuuid.lib', 'xaudio2.lib'))
}
if (-not (Test-Path "$dir\keystone-loader.dll")) { $jobs += Start-Tool 'keystone' 'cl.exe' @('/nologo', '/O2', '/W4', '/MT', '/LD', "/Fo$dir\keystone.obj", "$k\loader\keystone_loader.c", "/Fe$dir\keystone-loader.dll") }
$jobs += Start-Tool 'order' 'cl.exe' @('/nologo', '/std:c++20', '/utf-8', '/EHsc', '/O2', '/MT', '/W4', "/Fo$dir\order.obj", "/Fe$dir\order\order.exe", "$Root\tests\hosts\order.cpp")
$jobs += Start-Tool 'test' 'cl.exe' ($cl + @('/c', '/DNOMINMAX', "/Fo$dir\test\", "/I$v\core\src", "/I$dir", "/I$Deps\vicehook\SDK\inc", "$Root\tests\hosts\vise_host.cpp"))
Wait-Tools $jobs
if (-not (Test-Path "$dir\core.lib")) {
    Wait-Tools (Start-Tool 'corelib' 'lib.exe' @('/nologo', "/OUT:$dir\core.lib", "$dir\core\*.obj"))
}
Wait-Tools (Start-Tool 'link' 'link.exe' (@('/nologo', '/IGNORE:4217', "/OUT:$dir\vise_host.exe", "$dir\bridge\compat_overlay.obj", "$dir\test\vise_host.obj", "$build\obj\tests\sim\vicehook_sim.obj", "$dir\core.lib") + $libs))

# Each run gets a folder laid out as that host wants it.
function New-Folder([string]$Name) {
    $f = "$dir\run-$Name"
    if (Test-Path $f) { Remove-Item -Recurse -Force $f }
    (New-Item -ItemType Directory -Force $f).FullName
}
$runs = @()
$f = New-Folder 'vise'
New-Item -ItemType Directory "$f\plugins" | Out-Null
Copy-Item "$dir\bridge\ViceHook.dll" $f; Copy-Item "$build\out\*" "$f\plugins" -Recurse
$runs += @{ Name = 'VISE'; Exe = "$dir\vise_host.exe"; Args = @($f) + @($Refused | Where-Object { $_ }) }
foreach ($how in 'names', 'host', 'real') {
    $f = New-Folder $how
    Copy-Item $(if ($how -eq 'real') { "$Deps\vicehook\bin\ViceHook.dll" } else { "$build\tests\full\ViceHook.dll" }) $f; Copy-Item "$build\out\*" $f -Recurse
    $runs += @{ Name = $(if ($how -eq 'real') { 'ViceHook 0.38.0' } else { "order: $how" }); Exe = "$dir\order\order.exe"; Args = @($how, $f) }
}
$f = New-Folder 'keystone'
foreach ($d in '.keystone\boot', 'early', 'late') { New-Item -ItemType Directory "$f\$d" | Out-Null }
Copy-Item "$build\out\*" "$f\early" -Recurse; Copy-Item "$build\out\*" "$f\late" -Recurse
New-Item -ItemType Directory "$f\test.vicehook" | Out-Null; Copy-Item "$build\tests\full\ViceHook.dll" "$f\test.vicehook"
[IO.File]::WriteAllLines("$f\.keystone\boot\boot.txt", [string[]]("early.spooner-vi`t$f\early\SpoonerVI.asi", "test.vicehook`t$f\test.vicehook\ViceHook.dll`tframework", "late.spooner-vi`t$f\late\SpoonerVI.asi"))
$runs += @{ Name = "Keystone's loader"; Exe = "$dir\order\order.exe"; Args = @('keystone', "$f\.keystone\boot", "$dir\keystone-loader.dll") }

foreach ($r in $runs) {
    $r.Log = "$dir\$($r.Name -replace '\W', '-').out"
    $r.Process = Start-Process $r.Exe ($r.Args | ForEach-Object { "`"$_`"" }) -PassThru -WindowStyle Hidden -RedirectStandardOutput $r.Log
    $null = $r.Process.Handle
}
$bad = 0
foreach ($r in $runs) {
    if (-not $r.Process.WaitForExit(120000)) { $r.Process.Kill() }
    Get-Content $r.Log | ForEach-Object { "  [$($r.Name)] $_" }
    if ($r.Process.ExitCode) { $bad++; "  [$($r.Name)] FAIL  exit code $($r.Process.ExitCode)" }
}
if ($bad) { throw "$bad host test(s) failed" }
'All host tests passed'
