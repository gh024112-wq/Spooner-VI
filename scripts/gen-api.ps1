<#
Writes docs\API.md: every native and every ViceHook export the source calls, and how sure the SDK is of each native.
Run it after adding a call. With -Check it only says whether the file is up to date.
#>
param([switch]$Check)
$ErrorActionPreference = 'Stop'
$Root = Split-Path -Parent $PSScriptRoot
$inc = Join-Path $Root '.deps\vicehook\SDK\inc'
# src\host is how calls are made, not which.
$source = (Get-ChildItem "$Root\src" -Recurse -Include *.cpp, *.h | Where-Object { $_.FullName -notlike "*\src\host\*" } | ForEach-Object { [IO.File]::ReadAllText($_.FullName) }) -join "`n"
$adapter = [IO.File]::ReadAllText("$Root\src\host\vicehook\adapter.cpp")
$known = @{}; $space = ''; $note = ''
foreach ($l in [IO.File]::ReadAllLines("$inc\natives.h")) {
    if ($l -match '^namespace (\w+)') { $space = $Matches[1] }
    elseif ($l -match '^\s*// (.+)$') { $note = $Matches[1] }
    elseif ($l -match 'static inline .+? (\w+)\((.*?)\) \{.*?(0x[0-9A-F]{16})ull') { $known["${space}::$($Matches[1])"] = @{ Id = $Matches[3]; Note = $note }; $note = '' }
}
# Called by id where the wrapper has the wrong return type.
$byId = [regex]::Matches($source, "native::call<[^(]*>\((0x[0-9A-F]{16})") | ForEach-Object { $id = $_.Groups[1].Value; $known.Keys | Where-Object { $known[$_].Id -eq $id -and $known[$_].Note -notmatch "^old name" } }
$byName = [regex]::Matches($source, '\b([A-Z][A-Z0-9]+|_UNNAMED)::([A-Z_][A-Z0-9_x]+)\(') | ForEach-Object { $_.Groups[1].Value + '::' + $_.Groups[2].Value } | Sort-Object -Unique
$rows = foreach ($n in @($byName) + @($byId) | Sort-Object -Unique) {
    if (-not $known.ContainsKey($n)) { throw "$n is not in the SDK" }
    $k = $known[$n]
    $word = ($k.Note -split ',')[0]
    $sure = switch -Wildcard ($word) { 'verified*' { 'Checked in game' } 'corroborated*' { 'Name fits the code' } 'inferred*' { 'Name inferred' } 'guide*' { 'Third-party name' } default { 'Unnamed' } }
    [pscustomobject]@{ Name = $n; Id = $k.Id; Sure = $sure; Word = $word }
}
$main = [IO.File]::ReadAllText("$inc\main.h")
# Imported by name: without these the plugin does not load. The others are looked up when it runs.
$needed = [regex]::Matches($adapter, '(?<![\w:])::([a-z]\w+)\(') | ForEach-Object { $_.Groups[1].Value } | Sort-Object -Unique | Where-Object { $main -match "VH_API [^;(]*\b$_\(" }
$optional = [regex]::Matches($adapter, 'HOST_CALL(?:_WITH_MODULE)?\([^,]+, (\w+),') | ForEach-Object { $_.Groups[1].Value } | Sort-Object -Unique | Where-Object { $_ -notin $needed -and $main -match "VH_API [^;(]*\b$_\(" }
$t = @('# Game functions SPOONER-VI calls', '',
    'Made by `scripts\gen-api.ps1` from the source and the ViceHook 0.38.0 SDK: do not edit.', '',
    'Every native below is in the SDK''s `natives.h`, with this id, for game build 1.0.2.1. The build fails on a name that is not. The last column is what the NativeDB says about the name, not a test of ours:', '',
    '- **Checked in game**: someone saw it do this in the game.',
    '- **Name fits the code**: the name comes from how the game''s code is laid out. Not checked in game.',
    '- **Name inferred**: worked out from what the code around it does. Not checked in game.',
    '- **Third-party name**: from another list. Not checked.', '')
$t += ($rows | Group-Object Sure | Sort-Object Name | ForEach-Object { "$($_.Name): $($_.Count)" }) -join ' · '
$t += '', "## Natives ($(@($rows).Count))", '', '| Native | Id | How sure |', '|---|---|---|'
$t += $rows | ForEach-Object { "| ``$($_.Name)`` | ``$($_.Id)`` | $($_.Sure) (``$($_.Word)``) |" }
$list = { param($names) ($names | ForEach-Object { "``$_``" }) -join ', ' }
$t += '', "## ViceHook exports it can't do without ($(@($needed).Count))", '', (& $list $needed), ''
$t += "## ViceHook exports it looks for ($(@($optional).Count))", '', 'Looked up when the plugin runs. Without one, the options that need it say so and the rest works.', '', (& $list $optional), ''
$text = $t -join "`n"
$file = Join-Path $Root 'docs\API.md'
if ($Check) { if (-not (Test-Path $file) -or [IO.File]::ReadAllText($file).Replace("`r", '') -ne $text) { throw 'docs\API.md is out of date: run scripts\gen-api.ps1' }; 'docs\API.md is up to date'; return }
[IO.File]::WriteAllText($file, $text)
"$(@($rows).Count) natives, $(@($needed).Count) exports needed, $(@($optional).Count) looked for"
