<#
Writes src\host\natives.gen.h: a wrapper for each native the source calls, from the SDK's natives.h. A name that the SDK
does not have stops it, so no native can be made up. Run it after calling a new one; -Check only says whether it is up to date.
#>
param([switch]$Check)
$ErrorActionPreference = 'Stop'
$Root = Split-Path -Parent $PSScriptRoot
$sdk = Join-Path $Root '.deps\vicehook\SDK\inc\natives.h'
$source = (Get-ChildItem "$Root\src" -Recurse -Include *.cpp, *.h | Where-Object FullName -NotLike '*\src\host\*' | ForEach-Object { [IO.File]::ReadAllText($_.FullName) }) -join "`n"
$names = [regex]::Matches($source, '\b([A-Z][A-Z0-9]+|_UNNAMED)::([A-Z_][A-Z0-9_x]+)\(') | ForEach-Object { $_.Groups[1].Value + '::' + $_.Groups[2].Value } | Sort-Object -Unique
$ids = [regex]::Matches($source, 'native::call<[^(]*>\((0x[0-9A-F]{16})') | ForEach-Object { $_.Groups[1].Value } | Sort-Object -Unique
$known = @{}; $byId = @{}; $space = ''
foreach ($l in [IO.File]::ReadAllLines($sdk)) {
    if ($l -match '^namespace (\w+)') { $space = $Matches[1] }
    elseif ($l -match 'static inline (.+?) (\w+)\((.*?)\) \{.*?(0x[0-9A-F]{16})ull') {
        $n = "${space}::$($Matches[2])"
        if (-not $known.ContainsKey($n)) { $known[$n] = @{ Space = $space; Id = $Matches[4]; Line = $l.Trim() -replace '^static ', '' -replace 'vh::invoke<', 'native::call<' } }
        if (-not $byId.ContainsKey($Matches[4])) { $byId[$Matches[4]] = $n }
    }
}
$missing = @($names | Where-Object { -not $known.ContainsKey($_) }) + @($ids | Where-Object { -not $byId.ContainsKey($_) })
if ($missing) { throw "not in the SDK: $($missing -join ', ')" }
$t = @('// Made by scripts\gen-natives.ps1 from the ViceHook SDK''s natives.h: do not edit.', '//',
    '// GTA VI NativeDB from ScriptHook VI, licensed under CC BY 4.0 (https://creativecommons.org/licenses/by/4.0/).',
    '// Changed: only the natives SPOONER-VI uses, called through its IGame. docs/API.md says how sure each name is.',
    '#pragma once', '#include "host/native.h"', '', 'namespace sv {')
foreach ($g in $names | Group-Object { $known[$_].Space }) {
    $t += '', "namespace $($g.Name) {"
    $t += $g.Group | ForEach-Object { $known[$_].Line }
    $t += '}'
}
$all = @($names | ForEach-Object { @{ Id = $known[$_].Id; Name = $_ } }) + @($ids | ForEach-Object { @{ Id = $_; Name = $byId[$_] } })
$t += '', '// Looked up in the game when SPOONER-VI starts.', 'inline constexpr native::Name kNativesUsed[] = {'
$t += $all | Sort-Object { $_.Name } -Unique | ForEach-Object { "    {$($_.Id)ull, `"$($_.Name)`"}," }
$t += '};', '', '}  // namespace sv', ''
$text = $t -join "`n"
$file = Join-Path $Root 'src\host\natives.gen.h'
$now = if (Test-Path $file) { [IO.File]::ReadAllText($file).Replace("`r", '') } else { '' }
if ($now -eq $text) { "natives.gen.h is up to date ($(@($all).Count) natives)"; return }
if ($Check) { throw 'src\host\natives.gen.h is out of date: run scripts\gen-natives.ps1' }
[IO.File]::WriteAllText($file, $text)
"wrote natives.gen.h: $(@($all).Count) natives"
