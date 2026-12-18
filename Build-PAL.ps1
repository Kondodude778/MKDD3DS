param(
    [Parameter(Mandatory)][string]$Disc,
    [string]$Workspace,
    [int]$CiaVersion = 43008
)

$ErrorActionPreference = 'Stop'
if (!$Workspace) { $Workspace = $PSScriptRoot }
$discPath = (Resolve-Path -LiteralPath $Disc).Path
$root = (Resolve-Path -LiteralPath $Workspace).Path
$outputs = Join-Path $root 'outputs'
$assets = Join-Path $outputs 'sd-card\3ds\mkdd\assets'
$original = Join-Path $assets 'disc-original'

function Invoke-PythonStep {
    param([string]$Script, [string[]]$Arguments)
    & python (Join-Path $outputs $Script) @Arguments
    if ($LASTEXITCODE -ne 0) { throw "Build step failed: $Script" }
}

foreach ($name in @('extract-disc-assets.py', 'extract-pal-executable.py',
    'prepare-disc-layout.py', 'prepare-original-requirements.py',
    'prepare-game-requirements.py', 'prepare-native-drivers.py', 'prepare-native-kart-bodies.py', 'link-pal-runtime.py',
    'build-experimental-game.py', 'build-guest-cia.ps1')) {
    if (!(Test-Path -LiteralPath (Join-Path $outputs $name) -PathType Leaf)) {
        throw "This builder needs a prepared development workspace. Missing outputs/$name in $root"
    }
}
$objects = @(Get-ChildItem -LiteralPath (Join-Path $root 'work\pal-recomp\arm-objects') -Filter '*.o' -ErrorAction SilentlyContinue)
if (!$objects.Count) { throw 'Prepare the PAL translated ARM objects before running this builder.' }

# Verify the executable revision before replacing extracted disc assets.
Invoke-PythonStep 'extract-pal-executable.py' @($discPath, (Join-Path $original 'sys\main.dol'))
Invoke-PythonStep 'extract-disc-assets.py' @($discPath, $original)
Invoke-PythonStep 'prepare-disc-layout.py' @($discPath)
Invoke-PythonStep 'prepare-original-requirements.py' @()
Invoke-PythonStep 'prepare-game-requirements.py' @()
Invoke-PythonStep 'prepare-native-kart-bodies.py' @()
Invoke-PythonStep 'prepare-native-drivers.py' @($assets)
Invoke-PythonStep 'link-pal-runtime.py' @()
Invoke-PythonStep 'build-experimental-game.py' @()
& (Join-Path $outputs 'build-guest-cia.ps1') -CiaVersion $CiaVersion -SdAssetsRoot $assets -OutputName "mkdd-pal-v$CiaVersion.cia"
Write-Host "Copy the 3ds directory from $(Join-Path $outputs 'sd-card') to your SD card."
