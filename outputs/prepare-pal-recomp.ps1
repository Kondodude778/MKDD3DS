param([string]$DiscImage='C:\Users\Jaylen\Downloads\Mario Kart - Double Dash!!.iso', [switch]$CheckArm)
$ErrorActionPreference='Stop'
$outputRoot=Split-Path -Parent $MyInvocation.MyCommand.Path
$workspace=Split-Path -Parent $outputRoot
$analysis=Join-Path $workspace 'work\pal-recomp'
$recompiler=Join-Path $workspace 'work\upstream\gcn-recomp'
$reference=Join-Path $workspace 'work\upstream\mariokartdd-recomp-main'
$dtk=Join-Path $workspace 'work\toolchain\dtk\dtk.exe'
$linkMap=Join-Path $outputRoot 'sd-card\3ds\mkdd\assets\disc-original\debugInfoS.MAP'
$revision=(& git -C $recompiler rev-parse HEAD).Trim()
if ($LASTEXITCODE -ne 0 -or $revision -ne '9e93f1bb7cc4a370af53c895e971fdcab55ed3fc') { throw 'Unexpected gcn-recomp revision' }
if ((Get-FileHash -LiteralPath $dtk -Algorithm SHA256).Hash -ne '1782C628BBD13DC4ECD831AB33D96D5C818E7331942A89A7D344BFD148C78F6A') { throw 'Unexpected decomp-toolkit executable' }
if (-not (Test-Path -LiteralPath $DiscImage) -or -not (Test-Path -LiteralPath $linkMap)) { throw 'Disc image or extracted linker map missing' }
New-Item -ItemType Directory -Force $analysis | Out-Null
& python (Join-Path $recompiler 'recomp\extract_dol.py') $DiscImage (Join-Path $analysis 'main.dol') GM4P01 f3bf225dd81cd9eb094fa9f8415f95f6bbcb9d10
if ($LASTEXITCODE -ne 0) { throw 'PAL executable verification failed' }
[IO.File]::WriteAllText((Join-Path $analysis 'config.yml'),"object: main.dol`nsymbols: symbols.txt`nsplits: splits.txt`n")
[IO.File]::WriteAllText((Join-Path $analysis 'symbols.txt'),'')
Copy-Item -LiteralPath (Join-Path $reference 'analysis\splits.txt') -Destination (Join-Path $analysis 'splits.txt') -Force
Push-Location $analysis
try { & $dtk dol split config.yml out; if ($LASTEXITCODE -ne 0) { throw 'PAL analysis failed' } }
finally { Pop-Location }
Copy-Item -LiteralPath (Join-Path $analysis 'symbols.txt') -Destination (Join-Path $analysis 'symbols-unnamed.txt') -Force
& python (Join-Path $reference 'tools\name_from_map.py') $linkMap (Join-Path $analysis 'symbols.txt')
if ($LASTEXITCODE -ne 0) { throw 'Function name inference failed' }
& python (Join-Path $outputRoot 'prepare-pal-recomp-tables.py')
if ($LASTEXITCODE -ne 0) { throw 'PAL hook validation failed' }
& python (Join-Path $recompiler 'recomp\recomp.py') (Join-Path $analysis 'main.dol') (Join-Path $analysis 'symbols.txt') (Join-Path $analysis 'generated') (Join-Path $analysis 'recomp') 2> (Join-Path $analysis 'recomp.log')
if ($LASTEXITCODE -ne 0) { throw 'PAL code translation failed; inspect recomp.log' }
& python (Join-Path $outputRoot 'patch-pal-translated-branches.py')
if ($LASTEXITCODE -ne 0) { throw 'Verified PAL branch correction failed' }
& python (Join-Path $outputRoot 'patch-pal-camera.py')
if ($LASTEXITCODE -ne 0) { throw 'New 3DS KartCam hook could not be applied' }
if ($CheckArm) {
 & python (Join-Path $outputRoot 'check-pal-generated.py')
 if ($LASTEXITCODE -ne 0) { throw 'ARM syntax checks failed' }
}
Write-Host 'PAL game code translated locally. The 3DS runtime and final game are not yet implemented.'
