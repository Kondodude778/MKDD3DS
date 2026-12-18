param([Parameter(Mandatory=$true)][string]$DiscImage,[string]$Output=(Join-Path $PSScriptRoot 'mkdd-disc-inventory.json'))
$ErrorActionPreference='Stop'
$python=Get-Command python -ErrorAction SilentlyContinue
if(-not $python){throw 'Python 3 is required to inventory the GameCube ISO.'}
& $python.Source (Join-Path $PSScriptRoot 'inventory-mkdd-iso.py') $DiscImage --output $Output
if($LASTEXITCODE){throw 'MKDD ISO inventory failed.'}
