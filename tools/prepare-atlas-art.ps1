param(
 [Parameter(Mandatory=$true)][string]$InputFolder,
 [Parameter(Mandatory=$true)][string]$ReviewJson,
 [Parameter(Mandatory=$true)][string]$OutputFolder,
 [ValidateRange(65,92)][int]$Quality=86,
 [switch]$Gallery,
 [switch]$Parables
)
$ErrorActionPreference='Stop'
. (Join-Path $PSScriptRoot 'atlas-art-tools.ps1')
Add-Type -AssemblyName System.Drawing
$inputRoot=(Resolve-Path -LiteralPath $InputFolder).ProviderPath
$review=[IO.File]::ReadAllText((Resolve-Path -LiteralPath $ReviewJson).ProviderPath,[Text.Encoding]::UTF8)|ConvertFrom-Json
$dest=$ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($OutputFolder)
if(Test-Path -LiteralPath $dest){throw "Output already exists: $dest. Choose a new folder."}
$destParent=Split-Path -Parent $dest
if(!(Test-Path -LiteralPath $destParent -PathType Container)){throw 'Create the output parent first.'}
$model=if($Parables){Get-ParableArtModel}elseif($Gallery){Get-AtlasGalleryModel}else{Get-AtlasArtModel}
$manifest=if($Gallery){'gallery.tsv'}else{'manifest.tsv'}
$approved=[Collections.Generic.List[string]]::new()
$rows=[Collections.Generic.List[string]]::new()
$rows.Add($(if($Parables){'alkitab-parables-art-v1'}elseif($Gallery){'alkitab-atlas-gallery-v1'}else{'alkitab-atlas-gpt-image-v1'}))
$ids=[Collections.Generic.HashSet[string]]::new()
$hashes=[Collections.Generic.HashSet[string]]::new()
$provenance=[Collections.Generic.List[object]]::new()
if(@($review.entries).Count -lt 1){throw 'Enter at least one reviewed image.'}
$tmp=Join-Path $destParent ('.atlas-art-prep-'+[Guid]::NewGuid().ToString('N'))
[void](New-Item -ItemType Directory -Path $tmp)
$success=$false
try{
 $codec=[Drawing.Imaging.ImageCodecInfo]::GetImageEncoders() | Where-Object {$_.MimeType -eq 'image/jpeg'} | Select-Object -First 1
 $settings=[Drawing.Imaging.EncoderParameters]::new(1)
 try {
  $settings.Param[0]=[Drawing.Imaging.EncoderParameter]::new([Drawing.Imaging.Encoder]::Quality,[long]$Quality)
  foreach($item in @($review.entries | Sort-Object id)){
   $id=[string]$item.id
   $name=[string]$item.file
   $source=[string]$item.source
   if(!$model.Contains($id) -or !$ids.Add($id) -or $name -notmatch '^[a-zA-Z0-9][a-zA-Z0-9_.() -]{0,130}\.(png|jpg|jpeg)$' -or !$source.Trim()){
    throw "Invalid atlas image review entry: $id. Use each valid ID once, a simple basename, and source provenance."
   }
   $inputFile=Join-Path $inputRoot $name
   if((Get-Item -LiteralPath $inputFile -ErrorAction Stop).Length -gt 32MB){throw "Source image too large: $name"}
   $img=[Drawing.Image]::FromFile($inputFile)
   try {
    if($img.Width -gt 5000 -or $img.Height -gt 5000){throw "Source dimensions too large: $name"}
    $x=0;$y=0;$w=$img.Width;$h=$img.Height
    if($null -ne $item.crop){
     if(@($item.crop).Count -ne 4){throw "Crop must be [x,y,width,height] for $id."}
     $x,$y,$w,$h=@($item.crop|ForEach-Object{if(($_ -isnot [int]) -and ($_ -isnot [long])){throw "Crop must use integers for $id."};[int]$_})
    }
    if($x -lt 0 -or $y -lt 0 -or $w -lt 160 -or $h -lt 80 -or ($x+$w) -gt $img.Width -or ($y+$h) -gt $img.Height){
     throw "Crop is out of bounds or too small for $id."
    }
    # Keep subject centered within the approved crop, trimming only what's
    # needed to match the fixed 2:1 illustration pane.
    if($w -gt ($h*2)){
     $shift=[int][Math]::Floor(($w-$h*2)/2)
     $x+=$shift;$w=$h*2
    }else{
     $nh=[int][Math]::Floor($w/2)
     $y+=[int][Math]::Floor(($h-$nh)/2)
     $h=$nh;$w=$nh*2
    }
    $out=Join-Path $tmp "$id.jpg"
    $targetW=[Math]::Min(880,[Math]::Max(320,$w))
    $targetH=[int][Math]::Floor($targetW/2)
    $canvas=[Drawing.Bitmap]::new($targetH*2,$targetH,[Drawing.Imaging.PixelFormat]::Format24bppRgb)
    try{
     $g=[Drawing.Graphics]::FromImage($canvas)
     $ia=[Drawing.Imaging.ImageAttributes]::new()
     try{
      $g.Clear([Drawing.Color]::FromArgb(244,237,225))
      $g.CompositingQuality=[Drawing.Drawing2D.CompositingQuality]::HighQuality
      $g.InterpolationMode=[Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
      $g.PixelOffsetMode=[Drawing.Drawing2D.PixelOffsetMode]::Half
      $ia.SetWrapMode([Drawing.Drawing2D.WrapMode]::TileFlipXY)
      $g.DrawImage($img,[Drawing.Rectangle]::new(0,0,$targetH*2,$targetH),$x,$y,$w,$h,[Drawing.GraphicsUnit]::Pixel,$ia)
     }finally{$ia.Dispose();$g.Dispose()}
     $canvas.Save($out,$codec,$settings)
    }finally{$canvas.Dispose()}
    $sha=(Get-FileHash -LiteralPath $out -Algorithm SHA256).Hash
    if(!$hashes.Add($sha)){throw "Image for $id is an exact duplicate."}
    $rows.Add(@($id,$model[$id].Place,$model[$id].Ref,$sha)-join ([char]9))
    $provenance.Add([pscustomobject]@{id=$id;scene=$model[$id].Place;reference=$model[$id].Ref;source=$source;sourceFile=$name;sourceCrop=@($x,$y,$w,$h);outputSHA256=$sha})
    $approved.Add("$id.jpg")
   }finally{$img.Dispose()}
  }
 }finally{$settings.Dispose()}
 $utf8=[Text.UTF8Encoding]::new($false)
 [IO.File]::WriteAllLines((Join-Path $tmp $manifest),$rows,$utf8)
 [IO.File]::WriteAllText((Join-Path $tmp 'provenance.json'),((@{schema=1;entries=$provenance.ToArray()}|ConvertTo-Json -Depth 6)+[Environment]::NewLine),$utf8)
 if(@(Read-AtlasArtPack $tmp -Gallery:$Gallery -Parables:$Parables).Count -ne $approved.Count){throw 'Prepared atlas image pack verification failed.'}
 [IO.Directory]::Move($tmp,$dest)
 $success=$true
 "Prepared and verified $($approved.Count)/$($model.Count) JPEGs in $dest."
}finally{
 if(!$success){
  # Remove only the fixed files created by this invocation, in the fresh folder.
  if([IO.Directory]::Exists($tmp)){
   foreach($f in [IO.Directory]::EnumerateFiles($tmp)){[IO.File]::Delete($f)}
   [IO.Directory]::Delete($tmp)
  }
 }
}
