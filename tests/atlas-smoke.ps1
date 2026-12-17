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
 $syncPaint=$source.Value.Replace('!PrintWindow(w,dc,2)&&!PrintWindow(w,dc,0)','!PrintWindow(w,dc,0)&&!PrintWindow(w,dc,2)')
 Add-Type -TypeDefinition $syncPaint
}
Add-Type -AssemblyName System.Drawing
$profile=Join-Path ([IO.Path]::GetTempPath()) ('qa-atlas-'+[guid]::NewGuid().ToString('N'))
$binaryPath=(Resolve-Path -LiteralPath $Binary -ErrorAction Stop).Path
$desktop=$null
$app=$null
$checks=0
$eraPatterns=@('Abraham','Keluaran|Gurun','Kanaan','Hakim','Kerajaan|Bersatu','Yehuda|Terpecah','Pembuangan|Babel','Kembali|Pulang','Yesus','Rasul','Paulus.*(?:\b1\b|\bI\b|Pertama)','Paulus.*(?:\b2\b|\bII\b|Kedua)')
$screenshotNames=@('01-abraham.png','02-keluaran.png','03-kanaan.png','04-hakim-hakim.png','05-kerajaan-israel.png','06-israel-dan-yehuda.png','07-pembuangan-babel.png','08-kembali-dari-pembuangan.png','09-zaman-yesus.png','10-kisah-para-rasul.png','11-paulus-pertama.png','12-paulus-kedua.png')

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
function Click([int]$id){
 [void]$desktop.Send($panel,0x0111,$id,(Control $panel $id)) # Native BN_CLICKED delivery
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

try {
 [void](New-Item -ItemType Directory -Path $profile)
 if($CaptureDirectory){
  if(!(Test-Path -LiteralPath $CaptureDirectory -PathType Container)){
   [void](New-Item -ItemType Directory -Path $CaptureDirectory)
  }
  $CaptureDirectory=(Resolve-Path -LiteralPath $CaptureDirectory).Path
 }
 $desktop=[BibleVerseCardDesktop]::new()
 $app=$desktop.Launch($binaryPath,$profile,$true)
 $reader=Wait-For {
  $desktop.Windows($app.Id) | Where-Object {$desktop.Kind($_) -ne '#32770' -and $desktop.Text($_) -like '*Alkitab*' -and $desktop.Children($_).Count -gt 10} | Select-Object -First 1
 } 'native reader window'
 # Establish an unrelated reader address before opening a modal dialog.
 $desktop.WriteText((Control $reader 1009),'Yoh 3:16')
 [void]$desktop.Send($reader,0x0111,1011,(Control $reader 1011))
 $before=$desktop.Text((Control $reader 1016))
 $desktop.Post($reader,0x0111,1157,[IntPtr]::Zero)
 $panel=Wait-For {
  $desktop.Windows($app.Id) | Where-Object {$desktop.Text($_) -ceq 'Peta Alkitab'} | Select-Object -First 1
 } 'native Peta Alkitab dialog'
 Check ($panel -ne [IntPtr]::Zero) 'Peta Alkitab opens from Bahan'
 $combo=Control $panel 2310
 $places=Control $panel 2311
 $detail=Control $panel 2312
 $map=Control $panel 2314
 Check ($desktop.Send($combo,0x0146,0,[IntPtr]::Zero) -eq 12) 'exactly 12 distinct era choices exposed'
 Check ($desktop.Send($combo,0x0147,0,[IntPtr]::Zero) -eq 0) 'atlas opens on Abraham'
 $unique=[Collections.Generic.HashSet[string]]::new()
 $mapHashes=[Collections.Generic.HashSet[string]]::new()
 foreach($index in 0..11){
  Pick-Era $index
  $label=$desktop.Text($combo)
  Check ($desktop.Send($combo,0x0147,0,[IntPtr]::Zero) -eq $index -and $label -match $eraPatterns[$index] -and $unique.Add($label)) "era $($index+1) label and selection ($label)"
  $count=$desktop.Send($places,0x018b,0,[IntPtr]::Zero) # LB_GETCOUNT
  Check ($count -ge 3) "era $($index+1) has at least three locatable places ($count)"
  Pick-Place 0
  $first=$desktop.Text($detail)
  $firstName=($desktop.ListItem($places,0) -replace '^\d+\s*[^\w\s]\s*','') -replace '\s+\?\s*$',''
  Check ($first -match '\d+\s*:\s*\d+' -and $first.Contains($firstName)) "era $($index+1) first place shows citation"
  Pick-Place 1
  $second=$desktop.Text($detail)
  $secondName=($desktop.ListItem($places,1) -replace '^\d+\s*[^\w\s]\s*','') -replace '\s+\?\s*$',''
  Check ($second -match '\d+\s*:\s*\d+' -and $second -cne $first -and $second.Contains($secondName)) "era $($index+1) second place refreshes citation"
  if($CaptureDirectory -or $index -in 0,5,11){
   Pick-Place 0
   Start-Sleep -Milliseconds 110
   $capture=''
   if($CaptureDirectory){$capture=Join-Path $CaptureDirectory $screenshotNames[$index]}
   $mapPng=''
   if($CaptureDirectory){$mapPng=Join-Path $CaptureDirectory ('map-'+$screenshotNames[$index])}
   $ink=Screen-Signature $map $mapPng
   Check ($ink.Colors -ge 5 -and $mapHashes.Add($ink.Hash)) "era $($index+1) map has distinct nonblank native drawing"
   if($capture){
    $dialogInk=$null
    for($attempt=0;$attempt -lt 6 -and !$dialogInk;$attempt++){
     $dialogInk=Screen-Signature $panel $capture -RequirePanel
     if(!$dialogInk){Start-Sleep -Milliseconds 150}
    }
    Check ($dialogInk -and $dialogInk.Colors -ge 5) "era $($index+1) screenshot has native map, place detail and buttons"
   }
  }
 }
 Pick-Era 5
 Click 2315
 Check ($desktop.Send($combo,0x0147,0,[IntPtr]::Zero) -eq 4) 'previous era button moves selection'
 Click 2316
 Check ($desktop.Send($combo,0x0147,0,[IntPtr]::Zero) -eq 5) 'next era button moves selection'
 Pick-Era 0
 Click 2317
 $initial=(Screen-Signature $map).Hash
 Click 2318
 $zoomed=(Screen-Signature $map).Hash
 Check ($zoomed -cne $initial) 'zoom in changes the rendered map'
 Click 2319
 Check ((Screen-Signature $map).Hash -cne $zoomed) 'zoom out changes the rendered map'
 Click 2317
 Check ((Screen-Signature $map).Hash -ceq $initial) 'reset zoom restores original map view'
 Pick-Place 0
 $ref=[regex]::Match($desktop.Text($detail),'(?i)Kejadian\s+(11)\s*:\s*(31)')
 Check ($ref.Success -and $desktop.Enabled((Control $panel 2313))) 'first place exposes an enabled verse link'
 $desktop.Post($panel,0x0111,2313,(Control $panel 2313))
 $status=Wait-For {
  $next=$desktop.Text((Control $reader 1016))
  if($next -cne $before -and $next -match ('(?<!\d)'+$ref.Groups[1].Value+'\s*:\s*'+$ref.Groups[2].Value+'(?!\d)')){$next}
 } 'open selected place exact verse from atlas'
 Check ($status -match '11\s*:\s*31') 'atlas sends actual place citation to the Bible reader'
 Check ($desktop.Windows($app.Id) -notcontains $panel) 'opening place verse closes modal'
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
"$checks/$checks isolated atlas checks passed."
