<#
Makes data\catalog\*.tsv again from ViceMenu's lists. Only needed when the lists change: the catalogs are in the repository.
Fetches the six list headers of the ViceHook release this project is pinned to and checks each one's SHA-256.
#>
$ErrorActionPreference = 'Stop'
. "$PSScriptRoot\toolchain.ps1"
$commit = 'be0af27c680b082930a6d6d6e16b9639a8bb6bb5'  # tag v0.38.0
$lists = [ordered]@{
    'landmarks.h'    = 'b7c1f408ccf8c5c15a7c623126118d2bdf5d1972902acde98eeb54ca09b2d072'
    'scenariolist.h' = 'bf22e52ae7ffd94d1ae668d63515f11d1f5070a6d6f9f1251e1afeccdc201207'
    'spawnlist.h'    = 'b0ad9f286c5b571795e0a0b4710ffd0fa8eaa794621952bd0a87bea2b518d40b'
    'weaponlist.h'   = 'a3f42540f2538bf5f22e1e671054533e1820cedfab22b931f4e406dd055dd1d8'
    'weatherlist.h'  = '53c14316513626471bb93bb4dfbc443466c9b268708f2b0a8bf25d4b73118aa8'
    'cliplist.h'     = '08aa8de0de63d01bf69055b968749f471bb4d9ee84f03c5993344b21e9706a36'
}
$dir = Join-Path $Deps 'lists'
New-Item -ItemType Directory -Force $dir | Out-Null
[Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12
foreach ($f in $lists.Keys) {
    $to = Join-Path $dir $f
    if (-not (Test-Path $to)) {
        Invoke-WebRequest -UseBasicParsing "https://raw.githubusercontent.com/0x000NULL/vicehook/$commit/menu/$f" -OutFile $to
    }
    if ((Get-FileHash $to -Algorithm SHA256).Hash -ne $lists[$f]) { throw "$to is not the file this project expects. Delete it and try again." }
}
$out = Join-Path $Root 'build\gen'
$data = Join-Path $Root 'data\catalog'
New-Item -ItemType Directory -Force $out, $data | Out-Null
& cl.exe /nologo /std:c++20 /EHsc /MT /utf-8 /W3 "/I$dir" "/I$Root\src" "/Fo$out\" "/Fe$out\gen_catalog.exe" "$Root\tools\gen_catalog.cpp" "$Root\src\core\hash.cpp"
if ($LASTEXITCODE) { throw 'the generator did not compile' }
& "$out\gen_catalog.exe" $data
if ($LASTEXITCODE) { throw 'the generator failed' }
Get-ChildItem $data | Select-Object Name, Length
