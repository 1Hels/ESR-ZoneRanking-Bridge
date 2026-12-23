param(
    [switch]$SkipBuild,
    [string]$Version = '0.5.1',
    [string]$Stage = ''
)
$ErrorActionPreference = 'Stop'
$root = $PSScriptRoot
if (-not $SkipBuild) {
    & (Join-Path $root 'build.ps1')
    if ($LASTEXITCODE -ne 0) { throw 'Build failed' }
}
$outRoot = Join-Path $root 'build\out'
$core = Join-Path $outRoot 'ESRZoneRankingBridgeCore.dll'
$asi = Join-Path $outRoot 'ESRZoneRankingBridge.asi'
foreach ($f in @($core, $asi)) { if (-not (Test-Path $f)) { throw "Missing build artifact: $f" } }

$distRoot = Join-Path $root 'dist'
if (Test-Path $distRoot) { Remove-Item -Recurse -Force $distRoot }
$stageDir = Join-Path $distRoot 'stage'
$win64 = Join-Path $stageDir 'Stalker2\Binaries\Win64'
$modDir = Join-Path $win64 'ue4ss\Mods\ESRZoneRankingBridge'
New-Item -ItemType Directory -Force -Path $win64, (Join-Path $modDir 'Scripts') | Out-Null

Copy-Item $core $win64
Copy-Item $asi $win64
# Marker required by the Vortex Stalker 2 extension to classify this archive as
# "UE4SS Script-LogicMod Combo" (deploys full Stalker2 tree). It is not a UE pak
# and is located under Binaries\Win64, which the game does not scan for paks.
Copy-Item (Join-Path $root 'packaging\VortexComboMarker.pak') $win64
Copy-Item (Join-Path $root 'mod\enabled.txt') $modDir
Copy-Item (Join-Path $root 'mod\Scripts\main.lua') (Join-Path $modDir 'Scripts\main.lua')
Copy-Item (Join-Path $root 'packaging\README_ESR_ZoneRanking_Bridge.txt') (Join-Path $stageDir 'README_ESR_ZoneRanking_Bridge.txt')

Add-Type -AssemblyName System.IO.Compression
Add-Type -AssemblyName System.IO.Compression.FileSystem
function New-ZipFromDirectory([string]$sourceDir, [string]$zipPath, [string]$rootPrefix) {
    if (Test-Path $zipPath) { Remove-Item -Force $zipPath }
    $zip = [IO.Compression.ZipFile]::Open($zipPath, [IO.Compression.ZipArchiveMode]::Create)
    try {
        $base = (Resolve-Path $sourceDir).Path.TrimEnd('\')
        Get-ChildItem $sourceDir -Recurse -File | Sort-Object FullName | ForEach-Object {
            $rel = $_.FullName.Substring($base.Length + 1).Replace('\', '/')
            if ($rootPrefix) { $rel = "$rootPrefix/$rel" }
            [IO.Compression.ZipFileExtensions]::CreateEntryFromFile(
                $zip, $_.FullName, $rel,
                [IO.Compression.CompressionLevel]::Optimal) | Out-Null
        }
    } finally {
        $zip.Dispose()
    }
}
$tag = if ($Stage) { "$Version-$Stage" } else { $Version }
$runtimeZip = Join-Path $distRoot "ESR-ZoneRanking-Bridge-$tag.zip"
New-ZipFromDirectory $stageDir $runtimeZip ''

# Source archive stays separate from runtime archive.
$srcStage = Join-Path $distRoot "src\ESR-ZoneRanking-Bridge-$tag"
New-Item -ItemType Directory -Force -Path $srcStage | Out-Null
$items = @('.github', 'src', 'tests', 'mod', 'docs', 'packaging', 'quality', 'build.ps1', 'package.ps1', 'README.md', 'AGENTS.md')
foreach ($item in $items) {
    $source = Join-Path $root $item
    if (Test-Path $source) {
        Copy-Item -Recurse -Force $source (Join-Path $srcStage $item)
    }
}
$sourceZip = Join-Path $distRoot "ESR-ZoneRanking-Bridge-$tag-source.zip"
New-ZipFromDirectory $srcStage $sourceZip "ESR-ZoneRanking-Bridge-$tag"

function Show-Zip([string]$path) {
    $info = Get-Item $path
    $hash = (Get-FileHash -Algorithm SHA256 $path).Hash.ToLower()
    Write-Host ""
    Write-Host ("{0}  bytes={1}  sha256={2}" -f $info.Name, $info.Length, $hash)
    $zip = [IO.Compression.ZipFile]::OpenRead($path)
    try {
        foreach ($e in $zip.Entries) { Write-Host ("  {0,10} {1}" -f $e.Length, $e.FullName) }
    } finally {
        $zip.Dispose()
    }
}
Show-Zip $runtimeZip
Show-Zip $sourceZip
