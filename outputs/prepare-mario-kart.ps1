$ErrorActionPreference='Stop'
$root=Split-Path -Parent $MyInvocation.MyCommand.Path
$workspace=Split-Path -Parent $root
$gclib=Join-Path $workspace 'work\toolchain\gclib-src\gclib-master'
$deps=Join-Path $workspace 'work\toolchain\gclib-pydeps'
$oldPythonPath=$env:PYTHONPATH
$env:PYTHONPATH="$gclib;$deps;$oldPythonPath"
$assets=Join-Path $root 'sd-card\3ds\mkdd\assets'
$source=Join-Path $assets 'karts\source\kart\mario_all\mario_k_body.bmd'
$out=Join-Path $assets 'karts\converted\mario'
$tex3ds='C:\devkitPro\tools\bin\tex3ds.exe'
New-Item -ItemType Directory -Force $out | Out-Null
try {
 & python (Join-Path $root 'export-bmd-geometry.py') $source (Join-Path $out 'body.obj')
 if($LASTEXITCODE){throw 'Kart geometry conversion failed'}
 & python (Join-Path $root 'inspect-bmd-materials.py') $source (Join-Path $out 'body-materials.json')
 if($LASTEXITCODE){throw 'Kart material inspection failed'}
 & python (Join-Path $root 'pack-course-mesh.py') (Join-Path $out 'body.obj') (Join-Path $out 'body-materials.json') (Join-Path $out 'body.mk3m')
 if($LASTEXITCODE){throw 'Kart mesh packing failed'}
 & python (Join-Path $root 'convert-bmd-textures.py') $source (Join-Path $out 'textures') --tex3ds $tex3ds
 if($LASTEXITCODE){throw 'Kart texture conversion failed'}
 & python (Join-Path $root 'prepare-course-textures.py') (Join-Path $out 'textures') (Join-Path $out 'textures-runtime')
 if($LASTEXITCODE){throw 'Kart texture preparation failed'}
 foreach($side in @('l','r')) {
  $wheel=Join-Path $assets "karts\source\kart\mario_all\mario_k_tire_$side.bmd"
  $wheelOut=Join-Path $out "tire-$side"
  New-Item -ItemType Directory -Force $wheelOut|Out-Null
  & python (Join-Path $root 'export-bmd-geometry.py') $wheel (Join-Path $wheelOut 'mesh.obj')
  if($LASTEXITCODE){throw "Wheel $side geometry conversion failed"}
  & python (Join-Path $root 'inspect-bmd-materials.py') $wheel (Join-Path $wheelOut 'materials.json')
  if($LASTEXITCODE){throw "Wheel $side material inspection failed"}
  & python (Join-Path $root 'pack-course-mesh.py') (Join-Path $wheelOut 'mesh.obj') (Join-Path $wheelOut 'materials.json') (Join-Path $wheelOut 'mesh.mk3m')
  if($LASTEXITCODE){throw "Wheel $side mesh packing failed"}
  & python (Join-Path $root 'convert-bmd-textures.py') $wheel (Join-Path $wheelOut 'textures') --tex3ds $tex3ds
  if($LASTEXITCODE){throw "Wheel $side texture conversion failed"}
  & python (Join-Path $root 'prepare-course-textures.py') (Join-Path $wheelOut 'textures') (Join-Path $wheelOut 'textures-runtime')
  if($LASTEXITCODE){throw "Wheel $side texture preparation failed"}
 }
} finally { $env:PYTHONPATH=$oldPythonPath }
