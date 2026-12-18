$ErrorActionPreference='Stop'
$root=Split-Path -Parent $MyInvocation.MyCommand.Path
$devkitPro=$env:DEVKITPRO
if(-not $devkitPro -or $devkitPro -like '/opt/*'){$devkitPro='C:\devkitPro'}
$tools=Join-Path $devkitPro 'tools\bin'; $native=Join-Path $root 'native'; $art=Join-Path $root 'art'
& (Join-Path $native 'build.ps1')
$sd=Join-Path $root 'sd-card\3ds\mkdd'; $assets=Join-Path $sd 'assets'
$dirs=@('courses','characters','karts','textures','animations','items','audio\music','audio\sfx','ui','fonts','movies','collision')
New-Item -ItemType Directory -Force $assets,(Join-Path $sd 'saves'),(Join-Path $sd 'config'),(Join-Path $sd 'mods\textures'),(Join-Path $sd 'mods\music')|Out-Null
foreach($d in $dirs){New-Item -ItemType Directory -Force (Join-Path $assets $d)|Out-Null}
& (Join-Path $tools 'tex3ds.exe') -f rgba8 -o (Join-Path $assets 'ui\title-logo.t3x') (Join-Path $art 'banner.png')
if($LASTEXITCODE){throw 'Title logo texture conversion failed'}
$manifestPath=Join-Path $assets 'manifest.json'
if(-not(Test-Path $manifestPath)){@{format='mkdd-3ds-assets';schema=1;game=@{id='GM4P01';region='Europe';sourceImage=$null;extraction='inventory-only'};required=@('courses','characters','karts','textures','animations','items','audio/music','audio/sfx','ui','fonts','collision');files=@();note='No game assets have been extracted.'}|ConvertTo-Json -Depth 5|Set-Content -Encoding utf8 $manifestPath}
if(Test-Path (Join-Path $assets 'disc-original\extraction-manifest.json')) {
 $dol=Join-Path $assets 'disc-original\sys\main.dol'
 if(-not(Test-Path -LiteralPath $dol)) {
  $disc='C:\Users\Jaylen\Downloads\Mario Kart - Double Dash!!.iso'
  if(-not(Test-Path -LiteralPath $disc)){throw 'PAL executable is missing from SD data and the source disc was not found.'}
  & python (Join-Path $root 'extract-pal-executable.py') $disc $dol
  if($LASTEXITCODE){throw 'PAL executable extraction failed'}
 }
 $layout=Join-Path $assets 'disc-original\sys\disc-layout.mk3d'
 if(-not(Test-Path -LiteralPath $layout)) {
  $disc='C:\Users\Jaylen\Downloads\Mario Kart - Double Dash!!.iso'
  if(-not(Test-Path -LiteralPath $disc)){throw 'Disc layout is missing and the source disc was not found.'}
  & python (Join-Path $root 'prepare-disc-layout.py') $disc
  if($LASTEXITCODE){throw 'Disc layout generation failed'}
 }
 & python (Join-Path $root 'prepare-game-requirements.py')
 if($LASTEXITCODE){throw 'Game data inventory generation failed'}
 & python (Join-Path $root 'prepare-original-requirements.py')
 if($LASTEXITCODE){throw 'Original disc inventory generation failed'}
}
Write-Host "Built development executable and prepared external game data: $sd"
