param(
    [int]$CiaVersion = 0,
    [string]$SdAssetsRoot = 'E:\3ds\mkdd\assets',
    [string]$OutputName = 'mkdd-native-experimental.cia'
)

$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $MyInvocation.MyCommand.Path
$art = Join-Path $root 'art'
$toolBin = Join-Path $root '.toolchain\cia\bin'
$makerom = Join-Path $toolBin 'makerom.exe'
$bannertool = Join-Path $toolBin 'bannertool.exe'
$runtimeElf = Join-Path $root '..\work\pal-recomp\experimental-game\mkdd-experimental.elf'
$rsfSource = Join-Path $root 'cia.rsf'
$iconPng = Join-Path $art 'icon.png'
$companionIcon = Join-Path $art 'icon-companion.png'
if (Test-Path -LiteralPath $companionIcon -PathType Leaf) { $iconPng = $companionIcon }
$bannerModel = Join-Path $art 'red-fire-banner-candidate\banner.cgfx'
$bannerAudio = Join-Path $art 'banner-theme-home.wav'
$bannerOut = Join-Path $art 'banner.bnr'
$iconOut = Join-Path $art 'icon.icn'
$output = Join-Path $root $OutputName

foreach ($path in @($makerom, $bannertool, $runtimeElf, $rsfSource, $iconPng, $bannerModel, $bannerAudio)) {
    if (-not (Test-Path -LiteralPath $path -PathType Leaf)) { throw "Required CIA input is missing: $path" }
}
if ((Get-Item -LiteralPath $makerom).Length -lt 100000 -or (Get-Item -LiteralPath $bannertool).Length -lt 100000) {
    throw 'CIA packaging tool is incomplete or corrupted.'
}
foreach ($relative in @('game-files.tsv', 'disc-original\sys\main.dol', 'disc-original\sys\disc-layout.mk3d')) {
    $path = Join-Path $SdAssetsRoot $relative
    if (-not (Test-Path -LiteralPath $path -PathType Leaf)) { throw "External game data is missing: $path" }
}

if ($CiaVersion -le 0) { $CiaVersion = 1027 }
if ($CiaVersion -gt 65535 -or ($CiaVersion -band 0x3f0) -ne 0) {
    throw 'CIA version must fit the current Makerom format and have the low minor-version bits clear.'
}

# The 3DS banner audio format is WAV; this file is the shortened WAV made from
# the user's OGG. Retail game content is deliberately never staged into ExeFS.
& $bannertool makebanner -ci $bannerModel -a $bannerAudio -o $bannerOut
if ($LASTEXITCODE -ne 0) { throw '3D banner build failed.' }
& $bannertool makesmdh -s 'Mario Kart Double Dash!!' -l 'Mario Kart Double Dash!!' -p 'Community Port' `
    -i $iconPng -o $iconOut -r regionfree -f visible,allow3d,new3ds,recordusage
if ($LASTEXITCODE -ne 0) { throw 'Home Menu icon build failed.' }

$rsf = Join-Path $root 'cia-guest.rsf'
$rsfText = Get-Content -Raw -LiteralPath $rsfSource
$rsfText = $rsfText.Replace('MKDD 3DS Test', 'Mario Kart Double Dash!!')
Set-Content -LiteralPath $rsf -Value $rsfText -Encoding utf8
try {
    & $makerom -f cia -target t -exefslogo -elf $runtimeElf -rsf $rsf -icon $iconOut -banner $bannerOut -ver $CiaVersion -o $output -v
    if ($LASTEXITCODE -ne 0) { throw 'Makerom failed to package the translated-game runtime.' }
} finally {
    Remove-Item -LiteralPath $rsf -Force -ErrorAction SilentlyContinue
}

$hash = (Get-FileHash -Algorithm SHA256 -LiteralPath $output).Hash.ToLowerInvariant()
$receipt = [ordered]@{
    file = $OutputName
    sha256 = $hash
    bytes = (Get-Item -LiteralPath $output).Length
    titleId = '000400000F4B7000'
    ciaVersion = $CiaVersion
    runtimeElf = [IO.Path]::GetFileName($runtimeElf)
    gameDataEmbedded = $false
    sdAssetRoot = 'sdmc:/3ds/mkdd/assets'
    bannerModel = [IO.Path]::GetFileName($bannerModel)
    bannerAudioSource = '27. Starting Grid (Battle).ogg (fade from 2.70 to 2.95 seconds)'
    hardwareTarget = 'New Nintendo 3DS family'
}
$receipt | ConvertTo-Json -Depth 4 | Set-Content -LiteralPath ($output + '.json') -Encoding utf8
Write-Host "Experimental translated-runtime CIA created: $output"
Write-Host "External game data root: sdmc:/3ds/mkdd/assets"
Write-Host "SHA-256: $hash"
Write-Warning 'Packaging success does not imply playable gameplay; renderer, boot and audio remain unverified.'
