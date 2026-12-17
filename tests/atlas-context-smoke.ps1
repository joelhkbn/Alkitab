param(
 [string]$Binary=(Join-Path $PSScriptRoot '..\build\Alkitab-Klasik.exe'),
 [string]$CaptureDirectory, [int]$MinimumRaster=0
)
$ErrorActionPreference='Stop'
# Reuse the existing Win32 private desktop, isolated LOCALAPPDATA and timed HWND operations.
$tokens=$null
$errors=$null
$ast=[System.Management.Automation.Language.Parser]::ParseFile((Join-Path $PSScriptRoot 'verse-card-ui-smoke.ps1'),[ref]$tokens,[ref]$errors)
if($errors.Count){throw "Could not parse desktop harness: $($errors[0])"}
$source=$ast.Find({
 param($node)
 $node -is [System.Management.Automation.Language.StringConstantExpressionAst] -and
 $node.Value.Contains('public sealed class BibleVerseCardDesktop')
},$true)
if(!$source){throw 'Missing isolated desktop harness.'}
# PW_RENDERFULLCONTENT can capture an incompletely painted hidden dialog.
# Prefer the normal PrintWindow path (synchronous window/child painting) here.
if(!('BibleVerseCardDesktop' -as [type])){
 $bounds='public int[] Bounds(IntPtr w) {return Within(() => {Rect r;if(!GetWindowRect(w,out r))throw new SystemException("GetWindowRect failed");return new int[]{r.Left,r.Top,r.Right,r.Bottom};});}'
 $syncPaint=$source.Value.Replace('public bool Enabled(IntPtr w)',$bounds+' public bool Enabled(IntPtr w)').Replace('!PrintWindow(w,dc,2)&&!PrintWindow(w,dc,0)','!PrintWindow(w,dc,0)&&!PrintWindow(w,dc,2)')
 Add-Type -TypeDefinition $syncPaint
}
Add-Type -AssemblyName System.Drawing
$profile=Join-Path ([IO.Path]::GetTempPath()) ('qa-atlas-'+[guid]::NewGuid().ToString('N'))
$binaryPath=(Resolve-Path -LiteralPath $Binary -ErrorAction Stop).Path
$desktop=$null
$app=$null
$checks=0

function Check([bool]$ok,[string]$label){
 if(!$ok){throw "FAIL $label"}
 $script:checks++
 "PASS $label"
}
function Wait-For([scriptblock]$query,[string]$label,[int]$timeout=6000){
 $timer=[Diagnostics.Stopwatch]::StartNew()
 do {
  if($app.HasExited){throw "App exited early: $($app.ExitCode)"}
  $result=& $query
  if($result){return $result}
  Start-Sleep -Milliseconds 75
 } while($timer.ElapsedMilliseconds -lt $timeout)
 throw "Timed out: $label"
}
function Control([IntPtr]$parent,[int]$id){
 $child=$desktop.Child($parent,$id)
 if($child -eq [IntPtr]::Zero){throw "Missing control $id"}
 return $child
}
function Pick-Era([int]$index){
 [void]$desktop.Send($combo,0x014e,$index,[IntPtr]::Zero) # CB_SETCURSEL
 [void]$desktop.Send($panel,0x0111,(2310 -bor (1 -shl 16)),$combo) # CBN_SELCHANGE
}
function Pick-Place([int]$index){
 [void]$desktop.Send($places,0x0186,$index,[IntPtr]::Zero) # LB_SETCURSEL
 [void]$desktop.Send($panel,0x0111,(2311 -bor (1 -shl 16)),$places) # LBN_SELCHANGE
}
function Screen-Signature([IntPtr]$hwnd,[string]$capturePath,[switch]$RequirePanel){
 $extent=$desktop.Extent($hwnd)
 if($extent[0] -lt 80 -or $extent[1] -lt 80 -or $extent[0] -gt 4000 -or $extent[1] -gt 4000){
  throw "Unexpected screenshot size: $($extent -join ' x ')"
 }
 $bitmap=[Drawing.Bitmap]::new($extent[0],$extent[1])
 try {
  $canvas=[Drawing.Graphics]::FromImage($bitmap)
  try {
   $dc=$canvas.GetHdc()
   try {$desktop.Print($hwnd,$dc)} finally {$canvas.ReleaseHdc($dc)}
  } finally {$canvas.Dispose()}
  $colors=[Collections.Generic.HashSet[int]]::new()
  for($y=7;$y -lt $bitmap.Height;$y+=7){
   for($x=7;$x -lt $bitmap.Width;$x+=7){[void]$colors.Add($bitmap.GetPixel($x,$y).ToArgb())}
  }
  if($RequirePanel){
   $bottomInk=0
   $detailInk=0
   for($x=[int]($bitmap.Width*.71);$x -lt [int]($bitmap.Width*.955);$x+=2){
    for($y=$bitmap.Height-43;$y -lt $bitmap.Height-12;$y+=2){
     $c=$bitmap.GetPixel($x,$y); if($c.R+$c.G+$c.B -lt 330){$bottomInk++}
    }
    for($y=[int]($bitmap.Height*.655);$y -lt [int]($bitmap.Height*.85);$y+=2){
     $c=$bitmap.GetPixel($x,$y); if($c.R+$c.G+$c.B -lt 330){$detailInk++}
    }
   }
   if($bottomInk -lt 12 -or $detailInk -lt 20){return}
  }
  $buffer=[IO.MemoryStream]::new()
  $sha=[Security.Cryptography.SHA256]::Create()
  try {
   if($capturePath -and (Test-Path -LiteralPath $capturePath)){throw "Refusing to overwrite capture: $capturePath"}
   if($capturePath){$bitmap.Save($capturePath,[Drawing.Imaging.ImageFormat]::Png)}
   $bitmap.Save($buffer,[Drawing.Imaging.ImageFormat]::Png)
   $buffer.Position=0
   [pscustomobject]@{Colors=$colors.Count;Hash=[BitConverter]::ToString($sha.ComputeHash($buffer))}
  } finally {$sha.Dispose();$buffer.Dispose()}
 } finally {$bitmap.Dispose()}
}

function Context-Windows(){
 $desktop.Windows($app.Id) | Where-Object {$desktop.Text($_) -ceq 'Ilustrasi konteks'}
}
function Context-Capture([IntPtr]$atlas,[IntPtr]$popup,[string]$file){
 # Capture on the isolated desktop. Composite actual windows at their real screen coordinates.
 if(Test-Path -LiteralPath $file){throw "Refusing to overwrite capture: $file"}
 $outer=$desktop.Bounds($atlas);$inner=$desktop.Bounds($popup)
 $x=[Math]::Min($outer[0],$inner[0]);$y=[Math]::Min($outer[1],$inner[1])
 $width=[Math]::Max($outer[2],$inner[2])-$x
 $height=[Math]::Max($outer[3],$inner[3])-$y
 if($width -gt 4000 -or $height -gt 4000 -or $width -lt 100 -or $height -lt 100){throw 'Unexpected composite extent'}
 $composite=[Drawing.Bitmap]::new($width,$height)
 try{
  $paint=[Drawing.Graphics]::FromImage($composite)
  try{
   $paint.Clear([Drawing.Color]::WhiteSmoke)
   foreach($item in @(@{hwnd=$atlas;rect=$outer},@{hwnd=$popup;rect=$inner})){
    $r=$item.rect
    $frame=[Drawing.Bitmap]::new(($r[2]-$r[0]),($r[3]-$r[1]))
    try{
     $framePaint=[Drawing.Graphics]::FromImage($frame)
     try{
      $dc=$framePaint.GetHdc()
      try{$desktop.Print($item.hwnd,$dc)}finally{$framePaint.ReleaseHdc($dc)}
     }finally{$framePaint.Dispose()}
     $paint.DrawImageUnscaled($frame,($r[0]-$x),($r[1]-$y))
    }finally{$frame.Dispose()}
   }
  }finally{$paint.Dispose()}
  $composite.Save($file,[Drawing.Imaging.ImageFormat]::Png)
 }finally{$composite.Dispose()}
}
function Selected-Map-Dot([IntPtr]$handle){
 # Selected known location uses the filled warm pin, distinct from hollow pins.
 $size=$desktop.Extent($handle)
 $bitmap=[Drawing.Bitmap]::new($size[0],$size[1])
 try{
  $paint=[Drawing.Graphics]::FromImage($bitmap)
  try{
   $dc=$paint.GetHdc()
   try{$desktop.Print($handle,$dc)}finally{$paint.ReleaseHdc($dc)}
  }finally{$paint.Dispose()}
  $pinColor=[Drawing.Color]::FromArgb(163,65,32).ToArgb()
  for($y=8;$y -lt $bitmap.Height-8;$y+=2){
   for($x=8;$x -lt $bitmap.Width-8;$x+=2){
    if($bitmap.GetPixel($x,$y).ToArgb() -eq $pinColor -and
       $bitmap.GetPixel($x-3,$y).ToArgb() -eq $pinColor -and $bitmap.GetPixel($x+3,$y).ToArgb() -eq $pinColor -and
       $bitmap.GetPixel($x,$y-3).ToArgb() -eq $pinColor -and $bitmap.GetPixel($x,$y+3).ToArgb() -eq $pinColor){
     return ($x -bor ($y -shl 16))
    }
   }
  }
  throw 'Could not isolate selected Haran pin in the native raster'
 }finally{$bitmap.Dispose()}
}function Get-Citation([string]$caption){
 $m=[regex]::Match($caption,'(?:·|•)\s*(?<book>.+?)\s+(?<chapter>\d+):(?<verse>\d+)(?:\s|$)')
 if(!$m.Success){throw "Missing or malformed single verse citation: $caption"}
 return [pscustomobject]@{Book=$m.Groups['book'].Value;Chapter=$m.Groups['chapter'].Value;Verse=$m.Groups['verse'].Value}
}
try {
 [void](New-Item -ItemType Directory -Path $profile)
 if($CaptureDirectory){
  if(!(Test-Path -LiteralPath $CaptureDirectory -PathType Container)){[void](New-Item -ItemType Directory -Path $CaptureDirectory)}
  $CaptureDirectory=(Resolve-Path -LiteralPath $CaptureDirectory).Path
 }
 $expectedRaster=[Collections.Generic.HashSet[string]]::new()
 $manifest=Join-Path (Split-Path $binaryPath -Parent) 'data\atlas-context\manifest.tsv'
 if(Test-Path -LiteralPath $manifest -PathType Leaf){
  foreach($row in (Get-Content -LiteralPath $manifest -Encoding UTF8)){
   if($row -match '^(\d\d-\d\d)\t'){[void]$expectedRaster.Add($Matches[1])}
  }
 }
 $rasterCount=0
 $ayt=Join-Path (Split-Path $binaryPath -Parent) 'data\ayt.tsv'
 if(!(Test-Path -LiteralPath $ayt -PathType Leaf)){throw "Native AYT test data missing beside executable: $ayt"}
 $verses=[Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
 foreach($row in [IO.File]::ReadLines($ayt,[Text.Encoding]::UTF8)){
  $s=$row.Split([char]9,4)
  if($s.Length -ge 4){[void]$verses.Add(("{0}|{1}|{2}" -f $s[0],$s[1],$s[2]))}
 }
 $desktop=[BibleVerseCardDesktop]::new()
 $app=$desktop.Launch($binaryPath,$profile,$true)
 $reader=Wait-For {
  $desktop.Windows($app.Id) | Where-Object {$desktop.Kind($_) -ne '#32770' -and $desktop.Text($_) -like '*Alkitab*' -and $desktop.Children($_).Count -gt 10} | Select-Object -First 1
 } 'native reader'
 $desktop.Post($reader,0x0111,1157,[IntPtr]::Zero)
 $panel=Wait-For {
  $desktop.Windows($app.Id) | Where-Object {$desktop.Text($_) -ceq 'Peta Alkitab'} | Select-Object -First 1
 } 'native Peta Alkitab'
 $combo=Control $panel 2310; $places=Control $panel 2311; $detail=Control $panel 2312; $map=Control $panel 2314
 Check ($desktop.Send($combo,0x0146,0,[IntPtr]::Zero) -eq 12) 'exactly 12 periods remain'
 $sceneHashes=@{}
 $duplicates=[Collections.Generic.List[string]]::new()
 $examples=[Collections.Generic.HashSet[string]]::new()
 $total=0
 foreach($era in 0..11){
  Pick-Era $era
  $count=$desktop.Send($places,0x018b,0,[IntPtr]::Zero)
  Check ($count -gt 0) "period $($era+1) retains selectable locations"
  for($point=0;$point -lt $count;$point++){
   Pick-Place $point
   $expected=$desktop.Text($detail)
   $label=($desktop.ListItem($places,$point) -replace '^\d+\s*[^\w\s]\s*','') -replace '\s+\?\s*$',''
   $tag=('{0:00}-{1:00}' -f ($era+1),($point+1))
   $button=Control $panel 2321
   if(!$desktop.Enabled($button)){throw "Context control disabled for $label"}
   if(@(Context-Windows).Count -ne 0){throw 'Selecting a list entry must not open the popup without the button'}
   $desktop.Post($button,0x00f5,0,[IntPtr]::Zero) # BM_CLICK; owner remains on private desktop
   $popup=Wait-For {Context-Windows | Select-Object -First 1} "context for $label"
   $art=Control $popup 2322
   $imageLabel=$desktop.Text($art)
   $renderedRaster=$imageLabel.StartsWith('Ilustrasi GPT Image: ')
   if($expectedRaster.Contains($tag) -ne $renderedRaster){throw "Unexpected image source at $tag $label ($imageLabel)."}
   if($renderedRaster){$rasterCount++}
   $caption=$desktop.Text((Control $popup 2323))
   $note=$desktop.Text((Control $popup 2324))
   $reference=Get-Citation $caption
   $key="{0}|{1}|{2}" -f $reference.Book,$reference.Chapter,$reference.Verse
   $needle="{0} {1}:{2}" -f $reference.Book,$reference.Chapter,$reference.Verse
   Check ($caption.Contains($label) -and $expected.Contains($needle) -and $verses.Contains($key) -and $note.Trim().Length -ge 18 -and $expected.Contains($note.Trim())) "${tag}: $label has matching story and AYT citation ($needle)"
   if(!$desktop.Enabled((Control $popup 1))){throw "Open verse is disabled at $label despite AYT match"}
   $featured=''
   if($label -match '(?i)\bMara\b'){$featured='mara'}
   if($label -match '(?i)Yakub.*Betel|Betel.*Yakub'){$featured='yakub-betel'}
   if($label -match '(?i)Gosyen'){$featured='gosyen'}
   if($era -eq 6 -and $label -match '(?i)^Babel\b'){$featured='babel'}
   if($featured){[void]$examples.Add($featured)}
   $capture=''
   if($CaptureDirectory -and ($point -eq 0 -or $featured)){$capture=Join-Path $CaptureDirectory ("context-${tag}.png")}
   $artInk=$null
   for($paintTry=0;$paintTry -lt 6;$paintTry++){
    $artInk=Screen-Signature $art
    if($artInk -and $artInk.Colors -ge 6){break}
    Start-Sleep -Milliseconds 75
   }
   if(!$artInk -or $artInk.Colors -lt 6){$duplicates.Add("${tag}: $label art has only $($artInk.Colors) colors")}
   elseif($sceneHashes.ContainsKey($artInk.Hash)){$duplicates.Add("${tag}: $label art matches $($sceneHashes[$artInk.Hash])")}
   else{$sceneHashes[$artInk.Hash]="${tag}: $label"; Check $true "${tag}: $label renders a distinct nonblank image"}
   if($capture){$full=Screen-Signature $popup $capture;if(!$full -or $full.Colors -lt 6){throw "Popup screenshot missing for $label"}}
   if($CaptureDirectory -and $featured){
    Context-Capture $panel $popup (Join-Path $CaptureDirectory ("atlas-context-"+$featured+".png"))
   }
   if($era -eq 0 -and $point -eq 0){
    $desktop.Post((Control $popup 2326),0x00f5,0,[IntPtr]::Zero)
    $nextCaption=Wait-For {$c=$desktop.Text((Control $popup 2323));if($c -match '^Haran\b'){$c}} 'next in context popup'
    $nextArt=(Screen-Signature $art).Hash
    Check ($nextCaption -match 'Kejadian 11:31' -and $nextArt -cne $artInk.Hash) 'next in popup changes the story and artwork'
    $desktop.Post((Control $popup 2325),0x00f5,0,[IntPtr]::Zero)
    [void](Wait-For {$c=$desktop.Text((Control $popup 2323));if($c -ceq $caption){$c}} 'previous in context popup')
    Check ((Screen-Signature $art).Hash -ceq $artInk.Hash) 'previous in popup restores the original story and artwork'
   }
   $desktop.Post((Control $popup 2),0x00f5,0,[IntPtr]::Zero)
   [void](Wait-For {if(@(Context-Windows).Count -eq 0){$true}} "close context for $label")
   if($desktop.Send($places,0x0188,0,[IntPtr]::Zero) -ne $point -or $desktop.Send($combo,0x0147,0,[IntPtr]::Zero) -ne $era){throw "Popup closure changed atlas selection for $label"}
   $total++
  }
 }
 $duplicates | ForEach-Object {"ART DETAIL: $_"}
 Check ($total -ge 103) "$total location popups visited"
 Check ($rasterCount -ge $MinimumRaster -and $rasterCount -eq $expectedRaster.Count) "$rasterCount GPT Image assets matched the packaged scene IDs"
 Check ($examples.Count -eq 4) 'Mara, Yakub at Betel, Gosyen, and Babel each have their own panel'
 Pick-Era 0
 Pick-Place 1
 $first=Selected-Map-Dot $map
 $desktop.Post($map,0x0201,1,[IntPtr]$first) # WM_LBUTTONDOWN at the actual rendered Haran pin.
 $desktop.Post($map,0x0202,0,[IntPtr]$first)
 $popup=Wait-For {Context-Windows | Select-Object -First 1} 'native click on Haran marker'
 $caption=$desktop.Text((Control $popup 2323))
 Check ($caption -match '^Haran\b' -and $caption -match 'Kejadian\s+11\s*:\s*31') 'click on map art opens Haran-specific popup'
 $desktop.Post((Control $popup 1),0x00f5,0,[IntPtr]::Zero)
 $status=Wait-For {
  $next=$desktop.Text((Control $reader 1016))
  if($next -match '(?<!\d)11\s*:\s*31(?!\d)'){$next}
 } 'exact Haran verse link opens in reader'
 Check ($status -match '11\s*:\s*31' -and $desktop.Windows($app.Id) -notcontains $panel) 'native popup opens exact linked verse and closes atlas'
 Check ($sceneHashes.Count -eq $total) "$total distinct location illustrations verified"
} finally {
 if($app){
  if(!$app.HasExited){$app.Kill();$app.WaitForExit()}
  $app.Dispose()
 }
 if($desktop){$desktop.Dispose()}
 $settingsDir=Join-Path $profile 'AlkitabKlasik'
 $settings=Join-Path $settingsDir 'settings.ini'
 if(Test-Path -LiteralPath $settings -PathType Leaf){Remove-Item -LiteralPath $settings}
 foreach($path in @($settingsDir,$profile)){
  if((Test-Path -LiteralPath $path -PathType Container) -and !(Get-ChildItem -Force -LiteralPath $path)){
   Remove-Item -LiteralPath $path
  }
 }
}
"$checks/$checks isolated atlas context checks passed across $total locations."
