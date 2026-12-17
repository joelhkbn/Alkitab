param(
 [string]$Source=(Join-Path (Split-Path -Parent $PSScriptRoot) 'art\atlas-context'),
 [string]$Data=(Join-Path (Split-Path -Parent $PSScriptRoot) 'build\data')
)
$ErrorActionPreference='Stop'
. (Join-Path $PSScriptRoot 'atlas-art-tools.ps1')
$hasBase=Test-Path -LiteralPath (Join-Path $Source 'manifest.tsv') -PathType Leaf
$hasGallery=Test-Path -LiteralPath (Join-Path $Source 'gallery.tsv') -PathType Leaf
if(!$hasBase -and !$hasGallery){return}
$destination=Join-Path $Data 'atlas-context'
if(!(Test-Path -LiteralPath $destination -PathType Container)){[void](New-Item -ItemType Directory -Path $destination)}
$staged=0
foreach($g in @($false,$true)){
 if(($g -and !$hasGallery) -or (!$g -and !$hasBase)){continue}
 $images=@(Read-AtlasArtPack $Source -Gallery:$g)
 if(!$images.Count){throw 'No reviewed atlas images to stage.'}
 foreach($name in $images){
  Copy-Item -LiteralPath (Join-Path $Source $name) -Destination (Join-Path $destination $name)
 }
 # The manifest is the activation gate and must be copied last.
 $manifest=if($g){'gallery.tsv'}else{'manifest.tsv'}
 Copy-Item -LiteralPath (Join-Path $Source $manifest) -Destination (Join-Path $destination $manifest)
 if(@(Read-AtlasArtPack $destination -Gallery:$g).Count -ne $images.Count){throw 'Staged atlas image pack does not match source.'}
 $staged+=$images.Count
}
"Staged $staged reviewed atlas images."
