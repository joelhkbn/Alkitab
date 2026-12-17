param(
 [Parameter(Mandatory=$true)][string]$File,
 [Parameter(Mandatory=$true)][string[]]$Ids,
 [Parameter(Mandatory=$true)][string]$Source,
 [Parameter(Mandatory=$true)][string]$Output,
 [ValidateRange(1,3)][int]$Columns=3,
 [ValidateRange(1,3)][int]$Rows=3,
 [ValidateRange(0,12)][int]$Inset=2,
 [int[]]$XGuides,
 [int[]]$YGuides,
 [switch]$Gallery,
 [switch]$Parables
)
# Use only after visually reviewing all cells. '-' rejects an empty cell.
$ErrorActionPreference='Stop'
. (Join-Path $PSScriptRoot 'atlas-art-tools.ps1')
Add-Type -AssemblyName System.Drawing
$p=(Resolve-Path -LiteralPath $File).ProviderPath
$name=[IO.Path]::GetFileName($p)
$out=$ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($Output)
if(Test-Path -LiteralPath $out){throw 'Review destination already exists.'}
$idsFlat=@(($Ids -join ',').Split(',')|ForEach-Object {$_.Trim()})
if($idsFlat.Count -ne ($Columns*$Rows)){throw "Supply $($Columns*$Rows) entries, in row-major order."}
$model=if($Parables){Get-ParableArtModel}elseif($Gallery){Get-AtlasGalleryModel}else{Get-AtlasArtModel}
$img=[Drawing.Image]::FromFile($p)
try{
 $w=$img.Width;$h=$img.Height
}finally{$img.Dispose()}
if(!$XGuides){$XGuides=@(0..$Columns|ForEach-Object{[int][Math]::Round($_*$w/$Columns)})}
if(!$YGuides){$YGuides=@(0..$Rows|ForEach-Object{[int][Math]::Round($_*$h/$Rows)})}
if($XGuides.Count -ne $Columns+1 -or $YGuides.Count -ne $Rows+1 -or $XGuides[0] -lt 0 -or $YGuides[0] -lt 0 -or $XGuides[-1] -gt $w -or $YGuides[-1] -gt $h){
 throw 'Unexpected sheet guide positions.'
}
$entries=[Collections.Generic.List[object]]::new()
$used=[Collections.Generic.HashSet[string]]::new()
for($r=0;$r -lt $Rows;$r++){
 for($c=0;$c -lt $Columns;$c++){
  $id=$idsFlat[$r*$Columns+$c]
  if($id -eq '-') {continue}
  if(!$model.Contains($id) -or !$used.Add($id)){throw "Invalid or duplicate ID $id for $name."}
  $x=$XGuides[$c]+$Inset;$y=$YGuides[$r]+$Inset
  $cw=$XGuides[$c+1]-$x-$Inset;$ch=$YGuides[$r+1]-$y-$Inset
  if($cw -lt 160 -or $ch -lt 80){throw "Artwork crop $id too small."}
  $entries.Add(@{id=$id;file=$name;crop=@($x,$y,$cw,$ch);source=$Source})
 }
}
if($entries.Count -eq 0){throw 'No reviewed cells for this sheet.'}
[IO.File]::WriteAllText($out,((@{entries=$entries.ToArray()}|ConvertTo-Json -Depth 6)+[Environment]::NewLine),[Text.UTF8Encoding]::new($false))
"Recorded $($entries.Count) reviewed crops for $name."
