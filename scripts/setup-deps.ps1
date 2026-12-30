# Fetches the pinned build dependencies into .deps\ (git-ignored) and verifies each one before unpacking.
#
#   ViceHook SDK     headers + import library, from the project's GitHub release (MIT)
#   Windows SDK      headers + x64 libraries, from Microsoft's NuGet packages. Skipped with -SkipWindowsSdk when a
#                    Windows SDK is already installed. Using them means accepting Microsoft's Windows SDK licence.
#
# Nothing downloaded here is executed.
[CmdletBinding()]
param([switch]$SkipWindowsSdk)

$ErrorActionPreference = 'Stop'
$ProgressPreference = 'SilentlyContinue'
[Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12
Add-Type -AssemblyName System.IO.Compression.FileSystem

$root = Split-Path -Parent $PSScriptRoot
$deps = Join-Path $root '.deps'
$cache = Join-Path $deps 'cache'
New-Item -ItemType Directory -Force $cache | Out-Null

$sdkVersion = '10.0.28000.3231'
$packages = @(
    @{ Name = 'vicehook'; File = 'ViceHook-0.38.0-windows-x64.zip'
       Url = 'https://github.com/0x000NULL/vicehook/releases/download/v0.38.0/ViceHook-0.38.0-windows-x64.zip'
       Algorithm = 'SHA256'; Hash = '9fbaefaf41d96b9007270a4aa0e3f0de3afb3123f1acea5e84a92ee502976bd4'
       Keep = '.' }
)
if (-not $SkipWindowsSdk) {
    foreach ($id in 'microsoft.windows.sdk.cpp', 'microsoft.windows.sdk.cpp.x64') {
        $packages += @{ Name = $id; File = "$id.$sdkVersion.nupkg"
            Url = "https://api.nuget.org/v3-flatcontainer/$id/$sdkVersion/$id.$sdkVersion.nupkg"
            Algorithm = 'SHA512'; NuGetId = $id
            # Only headers and x64 libraries: the package's tools are not needed.
            Keep = '^c/(Include/[^/]+/(ucrt|um|shared)/|ucrt/x64/|um/x64/)' }
    }
}

# nuget.org publishes each package's SHA-512 in its catalogue, separately from the download itself.
function Get-NuGetHash([string]$id) {
    $leaf = Invoke-RestMethod "https://api.nuget.org/v3/registration5-gz-semver2/$id/$sdkVersion.json"
    $entry = Invoke-RestMethod $leaf.catalogEntry
    if ($entry.packageHashAlgorithm -ne 'SHA512') { throw "$id has an unexpected hash algorithm" }
    return ([BitConverter]::ToString([Convert]::FromBase64String($entry.packageHash)) -replace '-', '').ToLower()
}

foreach ($p in $packages) {
    $target = Join-Path $deps $p.Name
    $stamp = Join-Path $target '.verified'
    if ((Test-Path $stamp) -and (Get-Content $stamp -Raw).Trim() -eq $p.File) {
        Write-Host "ok        $($p.File)"
        continue
    }
    $archive = Join-Path $cache $p.File
    if (-not (Test-Path $archive)) {
        Write-Host "download  $($p.Url)"
        Invoke-WebRequest $p.Url -OutFile "$archive.part" -UseBasicParsing
        Move-Item "$archive.part" $archive
    }
    $expected = if ($p.NuGetId) { Get-NuGetHash $p.NuGetId } else { $p.Hash }
    $actual = (Get-FileHash $archive -Algorithm $p.Algorithm).Hash.ToLower()
    if ($actual -ne $expected) {
        Remove-Item $archive
        throw "$($p.File): $($p.Algorithm) is $actual, expected $expected. The download was deleted."
    }
    if (Test-Path $target) { Remove-Item $target -Recurse -Force }
    New-Item -ItemType Directory -Force $target | Out-Null
    $targetRoot = [IO.Path]::GetFullPath($target) + '\'
    $zip = [IO.Compression.ZipFile]::OpenRead($archive)
    try {
        foreach ($entry in $zip.Entries) {
            $name = $entry.FullName -replace '\\', '/'
            if ($name.EndsWith('/') -or $name -notmatch $p.Keep) { continue }
            $out = [IO.Path]::GetFullPath((Join-Path $target ([Uri]::UnescapeDataString($name))))
            if (-not $out.StartsWith($targetRoot)) { throw "$($p.File) has an entry outside its folder: $name" }
            New-Item -ItemType Directory -Force (Split-Path -Parent $out) | Out-Null
            [IO.Compression.ZipFileExtensions]::ExtractToFile($entry, $out, $true)
        }
    } finally { $zip.Dispose() }
    Set-Content -Path $stamp -Value $p.File -Encoding ascii
    Write-Host "verified  $($p.File) ($($p.Algorithm))"
}
