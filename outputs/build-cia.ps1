param([string]$Version='0.2.0',[int]$CiaVersion=0,[string]$DiscImage='C:\Users\Jaylen\Downloads\Mario Kart - Double Dash!!.iso')
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $MyInvocation.MyCommand.Path
$native=Join-Path $root 'native'; $art=Join-Path $root 'art'; $sd=Join-Path $root 'sd-card\3ds\mkdd'
$cache=Join-Path $root '.toolchain\cia'; $toolBin=Join-Path $cache 'bin'; New-Item -ItemType Directory -Force $toolBin|Out-Null
$receiptPath=Join-Path $root 'mkdd-test.cia.json'
if($CiaVersion -le 0){
 if(Test-Path $receiptPath){$old=Get-Content -Raw $receiptPath|ConvertFrom-Json; $CiaVersion=[int]$old.ciaVersion+1}
 else{$CiaVersion=1}
 # The bundled makerom drops the minor-version bits. Reserve 1025 and 1026
 # for the banner test and recovery, and use representable versions only.
 $CiaVersion=[Math]::Max($CiaVersion,1027)
 while(($CiaVersion -band 0x3f0) -ne 0){$CiaVersion++}
}
if($CiaVersion -gt 65535 -or ($CiaVersion -band 0x3f0) -ne 0){throw 'CIA version cannot be represented correctly by the bundled makerom; choose a version with minor bits clear.'}
$makerom=Join-Path $toolBin 'makerom.exe'; $bannertool=Join-Path $toolBin 'bannertool.exe'
$devkitPro=$env:DEVKITPRO; if(-not $devkitPro -or $devkitPro -like '/opt/*'){$devkitPro='C:\devkitPro'}
$tex3ds=Join-Path $devkitPro 'tools\bin\tex3ds.exe'
function Get-PinnedArchive([string]$Url,[string]$Hash,[string]$Path){
 if(-not(Test-Path $Path)){Invoke-WebRequest -Uri $Url -OutFile $Path}
 $actual=(Get-FileHash -Algorithm SHA256 -LiteralPath $Path).Hash.ToLowerInvariant()
 if($actual -ne $Hash.ToLowerInvariant()){Remove-Item -LiteralPath $Path -Force; throw "Pinned tool archive checksum failed for $Url"}
}
if(-not(Test-Path $makerom)){
 $zip=Join-Path $cache 'makerom.zip'; Get-PinnedArchive 'https://github.com/3DSGuy/Project_CTR/releases/download/makerom-v0.19.0/makerom-v0.19.0-win_x86_64.zip' '88df4455e60556374e202d507f54ee03fac7493ec9554ab853157524b6d69db0' $zip
 $tmp=Join-Path $cache 'makerom-extract'; if(Test-Path $tmp){Remove-Item -LiteralPath $tmp -Recurse -Force}; Expand-Archive $zip $tmp -Force; Copy-Item (Join-Path $tmp 'makerom.exe') $makerom -Force
}
if(-not(Test-Path $bannertool)){
 $zip=Join-Path $cache 'bannertool.zip'; Get-PinnedArchive 'https://github.com/Epicpkmn11/bannertool/releases/download/v1.2.2/bannertool.zip' 'e4259c08fe8944ebadd5f4b96f9a8603e5427338074cfc46323fbbc3410d51ed' $zip
 $tmp=Join-Path $cache 'bannertool-extract'; if(Test-Path $tmp){Remove-Item -LiteralPath $tmp -Recurse -Force}; Expand-Archive $zip $tmp -Force; Copy-Item (Join-Path $tmp 'windows-x86_64\bannertool.exe') $bannertool -Force
}
& (Join-Path $root 'build-sd-package.ps1')
if(-not(Test-Path -LiteralPath $DiscImage)){throw "Game image not found: $DiscImage"}
if(-not(Test-Path $tex3ds)){throw "tex3ds not found: $tex3ds"}
$discRoot=Join-Path $sd 'assets\disc-original'
$discReceiptPath=Join-Path $discRoot 'extraction-manifest.json'
$mustExtract=$true
if(Test-Path $discReceiptPath){
 $discReceipt=Get-Content -Raw $discReceiptPath|ConvertFrom-Json
 $imageBytes=(Get-Item -LiteralPath $DiscImage).Length
 if($discReceipt.game_id -eq 'GM4P01' -and $discReceipt.source_image -eq [IO.Path]::GetFileName($DiscImage) -and $discReceipt.source_bytes -eq $imageBytes -and $discReceipt.files_extracted -eq 323){
  $mustExtract=$false
  foreach($entry in $discReceipt.files){$assetPath=Join-Path $discRoot ($entry.path -replace '/', '\'); if(-not(Test-Path -LiteralPath $assetPath) -or (Get-Item -LiteralPath $assetPath).Length -ne $entry.bytes){$mustExtract=$true;break}}
 }
}
if($mustExtract){
 $python=(Get-Command python -ErrorAction SilentlyContinue).Source
 if(-not $python){$python=(Get-Command py -ErrorAction Stop).Source}
 & $python (Join-Path $root 'extract-disc-assets.py') $DiscImage $discRoot
 if($LASTEXITCODE){throw 'Disc resource extraction failed.'}
 $discReceipt=Get-Content -Raw $discReceiptPath|ConvertFrom-Json
}
$png=Join-Path $art 'mario-circuit-course-name.png'
$t3x=Join-Path $sd 'assets\ui\course-mario-name.t3x'
$convert=Join-Path $root 'convert-one-resource.py'
$python=(Get-Command python -ErrorAction SilentlyContinue).Source
if(-not $python){$python=(Get-Command py -ErrorAction Stop).Source}
$courseSource=Join-Path $sd 'assets\courses\mario-circuit-source'
& $python (Join-Path $root 'extract-rarc.py') (Join-Path $discRoot 'Course\Mario.arc') $courseSource
if($LASTEXITCODE){throw 'Mario Circuit archive extraction failed.'}
& $python (Join-Path $root 'inspect-j3d-model.py') (Join-Path $courseSource 'mario_course.bmd') (Join-Path $sd 'assets\courses\mario-circuit-model-info.json')
if($LASTEXITCODE){throw 'Mario Circuit model inspection failed.'}
& $python (Join-Path $root 'convert-bol-route.py') (Join-Path $courseSource 'mario_course.bol') (Join-Path $sd 'assets\courses\mario-circuit-route.json') --binary (Join-Path $sd 'assets\courses\mario-circuit.mk3r')
if($LASTEXITCODE){throw 'Mario Circuit route conversion failed.'}
& $python (Join-Path $root 'convert-bco-collision.py') (Join-Path $courseSource 'mario_course.bco') (Join-Path $sd 'assets\collision\mario-circuit.mk3c')
if($LASTEXITCODE){throw 'Mario Circuit collision conversion failed.'}
$courseTextures=Join-Path $sd 'assets\textures\mario-circuit'
if(Test-Path (Join-Path $courseTextures 'textures-manifest.json')) {
 & $python (Join-Path $root 'prepare-course-textures.py') $courseTextures (Join-Path $sd 'assets\textures\mario-circuit-runtime')
 if($LASTEXITCODE){throw 'Course texture preparation failed.'}
} else {Write-Warning 'Converted course textures are missing; the course view will use flat colors.'}
& $python $convert $DiscImage $png; if($LASTEXITCODE){throw 'First GM4P01 BTI resource conversion failed.'}
& $tex3ds -f rgba8 -o $t3x $png; if($LASTEXITCODE){throw 'T3X texture cooking failed.'}
$manifestPath=Join-Path $sd 'assets\manifest.json'
$manifest=Get-Content -Raw $manifestPath | ConvertFrom-Json
$manifest.game.extraction='raw-extracted-plus-one-texture-converted'
$manifest.game.sourceImage=[IO.Path]::GetFileName($DiscImage)
$manifest|Add-Member -NotePropertyName rawExtraction -NotePropertyValue @{path='disc-original';files=$discReceipt.files_extracted;bytes=$discReceipt.total_extracted_bytes;receipt='disc-original/extraction-manifest.json'} -Force
$manifest.note='Raw retail-disc resources are on SD under disc-original. One UI texture has been converted to the Citro2D format consumed by the hardware test app; gameplay assets are not yet converted or used by a game runtime.'
$fileInfo=Get-Item -LiteralPath $t3x
$manifest.files=@(@{path='ui/course-mario-name.t3x';sourcePath='CourseName/English/Mario_name.bti';sourceFormat='BTI RGB5A3';outputFormat='Citro2D T3X RGBA8';bytes=$fileInfo.Length;sha256=(Get-FileHash -Algorithm SHA256 -LiteralPath $t3x).Hash.ToLowerInvariant()})
$manifest|ConvertTo-Json -Depth 8|Set-Content -Encoding utf8 $manifestPath
$banner3d=Join-Path $art 'red-fire-banner-candidate\banner.cgfx'
if(-not(Test-Path -LiteralPath $banner3d)){throw "3D banner model not found: $banner3d"}
& $bannertool makebanner -ci $banner3d -a (Join-Path $art 'banner-theme-home.wav') -o (Join-Path $art 'banner.bnr'); if($LASTEXITCODE){throw 'Banner generation failed.'}
& $bannertool makesmdh -s 'MKDD 3DS Test' -l 'Mario Kart Double Dash!! New 3DS test build' -p 'Community Port' -i (Join-Path $art 'icon.png') -o (Join-Path $art 'icon.icn') -r regionfree -f visible,allow3d,new3ds,recordusage; if($LASTEXITCODE){throw 'SMDH generation failed.'}
$output=Join-Path $root 'mkdd-test.cia'
& $makerom -f cia -target t -exefslogo -elf (Join-Path $native 'build\mkdd.elf') -rsf (Join-Path $root 'cia.rsf') -icon (Join-Path $art 'icon.icn') -banner (Join-Path $art 'banner.bnr') -ver $CiaVersion -o $output -v
if($LASTEXITCODE){throw 'CIA packaging failed.'}
$bytes=[IO.File]::ReadAllBytes($output)
$align64={param([long]$n) ($n+63) -band (-bnot 63)}
$header=[BitConverter]::ToUInt32($bytes,0); $cert=[BitConverter]::ToUInt32($bytes,8); $ticket=[BitConverter]::ToUInt32($bytes,12)
$tmd=& $align64 ((& $align64 ((& $align64 $header)+$cert))+$ticket)
$sig=([int]$bytes[$tmd] -shl 24) -bor ([int]$bytes[$tmd+1] -shl 16) -bor ([int]$bytes[$tmd+2] -shl 8) -bor [int]$bytes[$tmd+3]
$body=@{65536=0x240;65537=0x140;65538=0x80;65539=0x240;65540=0x140;65541=0x80}[[int]$sig]
if($null -eq $body){throw 'Unknown CIA TMD signature; cannot verify title version.'}
$versionOffset=$tmd+$body+0x9c
$actualVersion=([int]$bytes[$versionOffset] -shl 8) -bor [int]$bytes[$versionOffset+1]
if($actualVersion -ne $CiaVersion){throw "CIA title version mismatch: requested $CiaVersion, got $actualVersion."}
$hash=(Get-FileHash -Algorithm SHA256 -LiteralPath $output).Hash.ToLowerInvariant()
@{file='mkdd-test.cia';sha256=$hash;bytes=(Get-Item $output).Length;titleId='000400000F4B7000';version=$Version;ciaVersion=$CiaVersion;disc='GM4P01; extracted game files remain external to CIA';hardware='New Nintendo 3DS family';contents='native hardware test app with animated Red Fire banner candidate, stationary logo, and shortened supplied theme; startup loads converted SD course mesh';sdAssetRoot='sdmc:/3ds/mkdd/assets';extractedFiles=$discReceipt.files_extracted;extractedBytes=$discReceipt.total_extracted_bytes}|ConvertTo-Json -Depth 4|Set-Content -Encoding utf8 $receiptPath
Write-Host "CIA created: $output ($((Get-Item $output).Length) bytes, SHA-256 $hash)"
