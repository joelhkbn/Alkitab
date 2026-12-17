param(
 [string]$Source=(Join-Path (Split-Path -Parent $PSScriptRoot) 'art\atlas-context'),
 [string]$Data=(Join-Path (Split-Path -Parent $PSScriptRoot) 'build\data')
)
$ErrorActionPreference='Stop'
. (Join-Path $PSScriptRoot 'atlas-art-tools.ps1')
if(!(Test-Path -LiteralPath (Join-Path $Source 'manifest.tsv') -PathType Leaf)){return}
$images=@(Read-AtlasArtPack $Source)
if(!$images.Count){throw 'No reviewed atlas images to stage.'}
$destination=Join-Path $Data 'atlas-context'
if(!(Test-Path -LiteralPath $destination -PathType Container)){[void](New-Item -ItemType Directory -Path $destination)}
foreach($name in $images){
 Copy-Item -LiteralPath (Join-Path $Source $name) -Destination (Join-Path $destination $name)
}
# The manifest is the activation gate and must be copied last.
Copy-Item -LiteralPath (Join-Path $Source 'manifest.tsv') -Destination (Join-Path $destination 'manifest.tsv')
if(@(Read-AtlasArtPack $destination).Count -ne $images.Count){throw 'Staged atlas image pack does not match source.'}
"Staged $($images.Count) reviewed atlas images."
