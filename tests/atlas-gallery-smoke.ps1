param(
 [string]$Binary=(Join-Path $PSScriptRoot '..\build\Alkitab-Klasik.exe'),
 [string]$CaptureDirectory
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
 $bounds='[DllImport("user32.dll")] static extern bool IsWindowVisible(IntPtr w); public bool Visible(IntPtr w) {return Within(() => IsWindowVisible(w));} public int[] Bounds(IntPtr w) {return Within(() => {Rect r;if(!GetWindowRect(w,out r))throw new SystemException("GetWindowRect failed");return new int[]{r.Left,r.Top,r.Right,r.Bottom};});}'
 $syncPaint=$source.Value.Replace('public bool Enabled(IntPtr w)',$bounds+' public bool Enabled(IntPtr w)').Replace('!PrintWindow(w,dc,2)&&!PrintWindow(w,dc,0)','!PrintWindow(w,dc,0)&&!PrintWindow(w,dc,2)')
 Add-Type -TypeDefinition $syncPaint
}
Add-Type -AssemblyName System.Drawing
$profile=Join-Path ([IO.Path]::GetTempPath()) ('qa-atlas-gallery-'+[guid]::NewGuid().ToString('N'))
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
function Open-Context([int]$site){
 Pick-Place $site
 $desktop.Post((Control $panel 2321),0x00f5,0,[IntPtr]::Zero)
 return Wait-For {Context-Windows | Select-Object -First 1} 'gallery context popup'
}
function Close-Context([IntPtr]$popup){
 $desktop.Post((Control $popup 2),0x00f5,0,[IntPtr]::Zero)
 [void](Wait-For {if(@(Context-Windows).Count -eq 0){$true}} 'close gallery context')
}
function Gallery-Text([IntPtr]$popup){
 return $desktop.Text((Control $popup 2329))
}
function Gallery-Click([IntPtr]$popup,[int]$button,[string]$count){
 $target=Control $popup $button
 if(!$desktop.Enabled($target)){throw "Gallery step button $button disabled"}
 $desktop.Post($target,0x00f5,0,[IntPtr]::Zero)
 [void](Wait-For {if((Gallery-Text $popup) -ceq $count){$true}} "$button to $count")
}
function Gallery-Entry([IntPtr]$popup,[int]$site,[int]$frame,[int]$max,[string]$captionPattern,[string]$placePattern){
 $target=Control $popup 2322
 $caption=$desktop.Text((Control $popup 2323))
 $note=$desktop.Text((Control $popup 2324))
 $label=$desktop.Text($target)
 Check ((Gallery-Text $popup) -ceq "Gambar $frame dari $max" -and $caption -match $captionPattern) "site $site frame $frame has correct counter and citation ($caption)"
 Check ((-not $placePattern) -or $note -match $placePattern) "site $site frame $frame has correct place context"
 Check ($label -like 'Ilustrasi GPT Image:*' -and $desktop.Enabled((Control $popup 1))) "site $site frame $frame decodes an actual raster and exposes the verse"
 Check ($desktop.Send($places,0x0188,0,[IntPtr]::Zero) -eq $site) "site $site frame $frame does not move the atlas pin"
 $ink=$null
 for($retry=0;$retry -lt 6;$retry++){
  $ink=Screen-Signature $target
  if($ink -and $ink.Colors -ge 24){break}
  Start-Sleep -Milliseconds 80
 }
 Check ($ink -and $ink.Colors -ge 24 -and $script:galleryHashes.Add($ink.Hash)) "site $site frame $frame paints a distinct, nonblank image"
}
try {
 [void](New-Item -ItemType Directory -Path $profile)
 if($CaptureDirectory){
  if(!(Test-Path -LiteralPath $CaptureDirectory -PathType Container)){[void](New-Item -ItemType Directory -Path $CaptureDirectory)}
  $CaptureDirectory=(Resolve-Path -LiteralPath $CaptureDirectory).Path
 }
 $desktop=[BibleVerseCardDesktop]::new()
 $app=$desktop.Launch($binaryPath,$profile,$true)
 $reader=Wait-For {$desktop.Windows($app.Id) | Where-Object {$desktop.Kind($_) -ne '#32770' -and $desktop.Text($_) -like '*Alkitab*' -and $desktop.Children($_).Count -gt 10} | Select-Object -First 1} 'native reader'
 $desktop.Post($reader,0x0111,1157,[IntPtr]::Zero)
 $panel=Wait-For {$desktop.Windows($app.Id) | Where-Object {$desktop.Text($_) -ceq 'Peta Alkitab'} | Select-Object -First 1} 'native Peta Alkitab'
 $combo=Control $panel 2310
 $places=Control $panel 2311
 $detail=Control $panel 2312
 $galleryHashes=[Collections.Generic.HashSet[string]]::new()
 Pick-Era 8
 $popup=Open-Context 0
 Check ($desktop.Visible((Control $popup 2327)) -and $desktop.Visible((Control $popup 2328)) -and $desktop.Visible((Control $popup 2329)) -and !$desktop.Enabled((Control $popup 2327))) 'Betlehem gallery controls visible; no previous frame at beginning'
 $frames=@(
  @{Caption='^Betlehem\s+\u00b7\s+Matius 2:1$'; Setting=''},
  @{Caption='Gembala.*Lukas 2:8[\u2013-]20$'; Setting='(?i)Latar:.*(?:Betlehem|Efrata)'},
  @{Caption='bintang.*Matius 2:2$'; Setting='(?i)Latar:.*Timur.*tidak diketahui'},
  @{Caption='majus.*Matius 2:11$'; Setting='(?i)Latar:.*Rumah di Betlehem'},
  @{Caption='Zakharia.*Lukas 1:11[\u2013-]13$'; Setting='(?i)Latar:.*Bait Suci, Yerusalem'},
  @{Caption='Maria.*Lukas 1:26[\u2013-]38$'; Setting='(?i)Latar:.*Nazaret'}
 )
 for($i=0;$i -lt $frames.Count;$i++){
  $frame=$i+1
  if($i){Gallery-Click $popup 2328 "Gambar $frame dari 6"}
  Gallery-Entry $popup 0 $frame 6 $frames[$i].Caption $frames[$i].Setting
  if($CaptureDirectory -and $frame -in 2,6){
   $slug=if($frame -eq 2){'gembala-efrata'}else{'maria-gabriel'}
   $capture=Join-Path $CaptureDirectory ("betlehem-$slug.png")
   Context-Capture $panel $popup $capture
  }
 }
 Check (!$desktop.Enabled((Control $popup 2328))) 'next frame is disabled at final Betlehem image'
 Gallery-Click $popup 2327 'Gambar 5 dari 6'
 Check ($desktop.Text((Control $popup 2323)) -match $frames[4].Caption) 'previous image restores Zakharia without changing pin'
 $desktop.Post((Control $popup 2326),0x00f5,0,[IntPtr]::Zero)
 [void](Wait-For {if((Gallery-Text $popup) -ceq 'Gambar 1 dari 2'){$true}} 'next place resets gallery to first Nazaret artwork')
 Gallery-Entry $popup 1 1 2 '^Nazaret\s+\u00b7\s+Matius 2:23$' ''
 Gallery-Click $popup 2328 'Gambar 2 dari 2'
 Check ($desktop.Text((Control $popup 2323)) -match $frames[5].Caption -and $desktop.Text((Control $popup 2322)) -like 'Ilustrasi GPT Image:*' -and $desktop.Send($places,0x0188,0,[IntPtr]::Zero) -eq 1) 'Nazaret links the same authentic Maria scene without moving the pin'
 Close-Context $popup
 $popup=Open-Context 8
 Gallery-Entry $popup 8 1 2 '^Yerusalem\s+\u00b7\s+Yohanes 12:12$' ''
 Gallery-Click $popup 2328 'Gambar 2 dari 2'
 Check ($desktop.Text((Control $popup 2323)) -match $frames[4].Caption -and $desktop.Text((Control $popup 2322)) -like 'Ilustrasi GPT Image:*' -and $desktop.Send($places,0x0188,0,[IntPtr]::Zero) -eq 8) 'Yerusalem links the authentic Zakharia scene without moving the pin'
 Close-Context $popup
 $popup=Open-Context 2
 Check (!$desktop.Visible((Control $popup 2327)) -and !$desktop.Visible((Control $popup 2328)) -and !$desktop.Visible((Control $popup 2329)) -and $desktop.Text((Control $popup 2323)) -match 'Kapernaum.*Matius 4:13') 'single-image Kapernaum has no visible gallery controls'
 Close-Context $popup
 $popup=Open-Context 0
 Gallery-Click $popup 2328 'Gambar 2 dari 6'
 $desktop.Post((Control $popup 1),0x00f5,0,[IntPtr]::Zero)
 $status=Wait-For {
  $next=$desktop.Text((Control $reader 1016))
  if($next -match '(?<!\d)2\s*:\s*8(?!\d)'){$next}
 } 'opens exact active gallery verse in reader'
 Check ($status -match '(?<!\d)2\s*:\s*8(?!\d)' -and $desktop.Windows($app.Id) -notcontains $panel) 'Buka ayat uses active scene Luke 2:8, not pin Matthew 2:1'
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
"$checks/$checks isolated atlas gallery checks passed."
