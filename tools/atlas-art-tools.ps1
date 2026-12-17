# Shared helpers for packing reviewed atlas art. Network access is never needed.
function Get-AtlasArtModel {
 $result=[ordered]@{}
 $era=0
 foreach($file in @('atlas_early.inl','atlas_kingdoms.inl','atlas_nt.inl')){
  $p=Join-Path (Split-Path -Parent $PSScriptRoot) "src\$file"
  $site=0
  foreach($line in [IO.File]::ReadLines($p,[Text.Encoding]::UTF8)){
   if($line -ceq '{'){$era++;$site=0;continue}
   if($line -notmatch '^\s+\{L"(?<place>[^"]+)",\s*-?\d+(?:\.\d+)?,\s*-?\d+(?:\.\d+)?,\s*L"(?<ref>[^"]+)",'){continue}
   $site++
   $id='{0:D2}-{1:D2}' -f $era,$site
   if($result.Contains($id)){throw "Duplicate atlas model entry $id."}
   $result[$id]=[pscustomobject]@{Place=$Matches.place;Ref=$Matches.ref}
  }
 }
 if($era -ne 12 -or $result.Count -lt 103){throw "Atlas model failed to parse ($era eras, $($result.Count) stories)."}
 $result
}

function Get-AtlasGalleryModel {
 $p=Join-Path (Split-Path -Parent $PSScriptRoot) 'src\atlas_gallery.hpp'
 $result=[ordered]@{}
 foreach($line in [IO.File]::ReadLines($p,[Text.Encoding]::UTF8)){
  if($line -notmatch '^\s+\{"(?<id>[a-z][a-z-]+)",L"(?<title>[^"]+)",L"[^"]+",L"(?<ref>[^"]+)",'){continue}
  $id=$Matches.id
  if($result.Contains($id)){throw "Duplicate gallery entry $id."}
  $result[$id]=[pscustomobject]@{Place=$Matches.title;Ref=$Matches.ref}
 }
 if($result.Count -lt 5){throw 'Atlas gallery model failed to parse.'}
 $result
}

function Get-ParableArtModel {
 $result=[ordered]@{}
 $src=Join-Path (Split-Path -Parent $PSScriptRoot) 'src'
 foreach($file in (Get-ChildItem -LiteralPath $src -Filter 'parables_data_*.inl' -File)){
  foreach($line in [IO.File]::ReadLines($file.FullName,[Text.Encoding]::UTF8)){
   if($line -notmatch '^\s*\{L"(?<id>[a-z0-9-]+)",L"(?<title>[^"]+)",L"(?<ref>[^"]+)",'){continue}
   $id=$Matches.id
   if($result.Contains($id)){throw "Duplicate parable art entry $id."}
   $result[$id]=[pscustomobject]@{Place=$Matches.title;Ref=$Matches.ref}
  }
 }
 if($result.Count -lt 30){throw 'Parable art model failed to parse.'}
 $result
}

function Read-AtlasArtPack([string]$Folder,[switch]$Gallery,[switch]$Parables) {
 $manifest='manifest.tsv';$header='alkitab-atlas-gpt-image-v1'
 if($Gallery){$manifest='gallery.tsv';$header='alkitab-atlas-gallery-v1'}
 if($Parables){$header='alkitab-parables-art-v1'}
 $path=Join-Path $Folder $manifest
 if(!(Test-Path -LiteralPath $path -PathType Leaf)){return}
 if((Get-Item -LiteralPath $path).Length -gt 65536){throw 'Oversized atlas image pack list.'}
 $model=if($Parables){Get-ParableArtModel}elseif($Gallery){Get-AtlasGalleryModel}else{Get-AtlasArtModel}
 $expected=[Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
 $hashes=[Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
 $entries=[Collections.Generic.List[string]]::new()
 $lines=[IO.File]::ReadAllLines($path,[Text.Encoding]::UTF8)
 if($lines.Length -lt 2 -or $lines[0] -cne $header){throw 'Invalid atlas image pack header.'}
 Add-Type -AssemblyName System.Drawing
 foreach($line in $lines[1..($lines.Length-1)]){
  if(!$line){continue}
  $row=$line.Split([char]9)
  if($row.Count -ne 4 -or !$model.Contains($row[0]) -or !$expected.Add($row[0]) -or !$hashes.Add($row[3])){
   throw "Invalid or duplicate atlas image pack row: $line"
  }
  $id=$row[0]
  if($row[1] -cne $model[$id].Place -or $row[2] -cne $model[$id].Ref -or $row[3] -notmatch '^[0-9a-fA-F]{64}$'){
   throw "Atlas story identity differs for $id."
  }
  $imageFile=Join-Path $Folder "$id.jpg"
  $item=Get-Item -LiteralPath $imageFile -ErrorAction Stop
  if($item.PSIsContainer -or $item.Length -lt 300 -or $item.Length -gt (512*1024)){
   throw "Invalid atlas image file $id."
  }
  if((Get-FileHash -LiteralPath $imageFile -Algorithm SHA256).Hash -ine $row[3]){throw "Atlas image hash differs for $id."}
  $img=[Drawing.Image]::FromFile($imageFile)
  try{
   if($img.RawFormat.Guid -ne [Drawing.Imaging.ImageFormat]::Jpeg.Guid -or $img.Width -lt 320 -or $img.Width -gt 880 -or $img.Width -ne 2*$img.Height){
    throw "Atlas image $id is not a 2:1 JPEG between 320 and 880 px wide."
   }
  }finally{$img.Dispose()}
  $entries.Add("$id.jpg")
 }
 if($entries.Count -eq 0){throw 'Empty atlas image pack.'}
 $entries.ToArray()
}
