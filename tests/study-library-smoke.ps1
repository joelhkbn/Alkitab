param(
 [string]$Binary=(Join-Path $PSScriptRoot '..\build\Alkitab-Klasik.exe'),
 [string]$CaptureDirectory,
 [char]$DictionaryMnemonic='d',
 [char]$CommentaryMnemonic='t',
 [switch]$OnlyParables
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
 $bounds='[DllImport("user32.dll")] static extern bool IsWindowVisible(IntPtr w); public bool Visible(IntPtr w) {return Within(() => IsWindowVisible(w));} [DllImport("user32.dll",EntryPoint="GetWindowLongW")] static extern int GetWindowLongW(IntPtr w,int n); public bool ReadOnlyEdit(IntPtr w) {return Within(() => ((GetWindowLongW(w,-16)&0x800)!=0));} public int[] Bounds(IntPtr w) {return Within(() => {Rect r;if(!GetWindowRect(w,out r))throw new SystemException("GetWindowRect failed");return new int[]{r.Left,r.Top,r.Right,r.Bottom};});}'
 $syncPaint=$source.Value.Replace('public bool Enabled(IntPtr w)',$bounds+' public bool Enabled(IntPtr w)').Replace('!PrintWindow(w,dc,2)&&!PrintWindow(w,dc,0)','!PrintWindow(w,dc,0)&&!PrintWindow(w,dc,2)')
 Add-Type -TypeDefinition $syncPaint
}
Add-Type -AssemblyName System.Drawing
$profile=Join-Path ([IO.Path]::GetTempPath()) ('qa-study-library-'+[guid]::NewGuid().ToString('N'))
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
 if($child -eq [IntPtr]::Zero){
  $folio=$desktop.Child($parent,2377)
  if($folio -ne [IntPtr]::Zero){$child=$desktop.Child($folio,$id)}
 }
 if($child -eq [IntPtr]::Zero){throw "Missing control $id"}
 return $child
}
function Open-Dialog([string]$name,[int]$command,[IntPtr]$button=[IntPtr]::Zero){
 if($button -ne [IntPtr]::Zero){$desktop.Post($button,0x00f5,0,[IntPtr]::Zero)}
 else{$desktop.Post($reader,0x0111,$command,[IntPtr]::Zero)}
 return (Wait-For {$desktop.Windows($app.Id) | Where-Object {$desktop.Text($_) -ceq $name} | Select-Object -First 1} "open $name")
}
function Close-Dialog([IntPtr]$panel){
 $desktop.Post((Control $panel 2),0x00f5,0,[IntPtr]::Zero)
 [void](Wait-For {if($desktop.Windows($app.Id) -notcontains $panel){$true}} 'close native study dialog')
}
function Search-At([IntPtr]$window,[int]$id,[string]$text){
 $inputBox=Control $window $id
 $desktop.WriteText($inputBox,$text)
 [void]$desktop.Send($window,0x0111,($id -bor (0x0300 -shl 16)),$inputBox)
}
function Count-At([IntPtr]$window,[int]$id){return $desktop.Send((Control $window $id),0x018b,0,[IntPtr]::Zero)}
function Choose-ByName([IntPtr]$window,[int]$listId,[string]$pattern){
 $list=Control $window $listId
 $choice=-1
 for($i=0;$i -lt (Count-At $window $listId);$i++){
  if($desktop.ListItem($list,$i) -match $pattern){$choice=$i;break}
 }
 if($choice -lt 0){throw "No available matching item: $pattern"}
 [void]$desktop.Send($list,0x0186,$choice,[IntPtr]::Zero)
 [void]$desktop.Send($window,0x0111,($listId -bor (1 -shl 16)),$list)
}
function Capture-Native([IntPtr]$handle,[string]$file,[int]$minColors=5){
 $size=$desktop.Extent($handle)
 if($size[0] -lt 45 -or $size[1] -lt 45 -or $size[0] -gt 4000 -or $size[1] -gt 4000){throw 'Unexpected screenshot dimensions'}
 $bitmap=[Drawing.Bitmap]::new($size[0],$size[1])
 try{
  $g=[Drawing.Graphics]::FromImage($bitmap)
  try{$dc=$g.GetHdc();try{$desktop.Print($handle,$dc)}finally{$g.ReleaseHdc($dc)}}finally{$g.Dispose()}
  $colors=[Collections.Generic.HashSet[int]]::new()
  for($y=5;$y -lt $bitmap.Height;$y+=7){for($x=5;$x -lt $bitmap.Width;$x+=7){[void]$colors.Add($bitmap.GetPixel($x,$y).ToArgb())}}
  if($colors.Count -lt $minColors){return $false}
  if($file){
   if(Test-Path -LiteralPath $file){throw "Refusing to overwrite $file"}
   $bitmap.Save($file,[Drawing.Imaging.ImageFormat]::Png)
  }
  return $true
 }finally{$bitmap.Dispose()}
}
function Passage([string]$query,[string]$address){
 $desktop.WriteText((Control $reader 1009),$query)
 [void]$desktop.Send($reader,0x0111,1011,(Control $reader 1011))
 [void](Wait-For {if($desktop.Text((Control $reader 1016)) -match $address){$true}} "$query in reader")
}
function Verse-Entry([string]$number){
 $text=$desktop.Text($reading).Replace("`r`n","`r").Replace("`n","`r")
 $marker="`r$number  "
 $index=$text.IndexOf($marker,[StringComparison]::Ordinal)
 if($index -lt 0){throw "Verse $number is missing from native reader"}
 $index+=$marker.Length
 $end=$text.IndexOf("`r",$index)
 if($end -lt 0){$end=$text.Length}
 return [pscustomobject]@{Index=$index;Text=$text.Substring($index,$end-$index)}
}
function Word-Point([string]$number,[string]$word){
 $verse=Verse-Entry $number
 $at=$verse.Text.IndexOf($word,[StringComparison]::OrdinalIgnoreCase)
 if($at -lt 0){throw "Word $word is not in native verse $number"}
 $pos=$verse.Index+$at+[Math]::Min(2,$word.Length-1)
 $xy=$desktop.Send($reading,0x00d6,$pos,[IntPtr]::Zero)
 $x=$xy -band 0xffff
 $y=($xy -shr 16) -band 0xffff
 $size=$desktop.Extent($reading)
 if($x -ge $size[0]-2 -or $y -ge $size[1]-4){throw "$word is not visible in verse $number at $x,$y"}
 return [IntPtr]((($y+3) -shl 16) -bor ($x+1))
}
function Open-RightClick([string]$number,[string]$word,[char]$mnemonic,[string]$name,[switch]$AllowAbsent){
 $point=Word-Point $number $word
 $desktop.Post($reading,0x0204,2,$point)
 $desktop.Post($reading,0x0205,0,$point)
 [void](Wait-For {$desktop.Windows($app.Id)|Where-Object {$desktop.Kind($_) -ceq '#32768'}|Select-Object -First 1} "real reader context popup at $word")
 $desktop.Post($reader,0x0102,[int]$mnemonic,[IntPtr]::Zero)
 if($AllowAbsent){
  foreach($attempt in 1..16){
   $panel=$desktop.Windows($app.Id)|Where-Object {$desktop.Text($_) -ceq $name}|Select-Object -First 1
   if($panel){return $panel}
   Start-Sleep -Milliseconds 75
  }
  $desktop.Post($reader,0x001f,0,[IntPtr]::Zero)
  return [IntPtr]::Zero
 }
 return (Wait-For {$desktop.Windows($app.Id)|Where-Object {$desktop.Text($_) -ceq $name}|Select-Object -First 1} "right-click $word opens $name")
}
function Panel-Text([IntPtr]$window,[int]$id){return $desktop.Text((Control $window $id))}
function Capture-IfRequested([IntPtr]$window,[string]$name){
 if(!$CaptureDirectory){return}
 $dest=Join-Path $CaptureDirectory $name
 [void](Wait-For {if(Capture-Native $window $dest){$true}} "render screenshot $name")
}
try{
 [void](New-Item -ItemType Directory -Path $profile)
 if($CaptureDirectory){
  if(!(Test-Path -LiteralPath $CaptureDirectory -PathType Container)){[void](New-Item -ItemType Directory -Path $CaptureDirectory)}
  $CaptureDirectory=(Resolve-Path -LiteralPath $CaptureDirectory).Path
 }
 $desktop=[BibleVerseCardDesktop]::new()
 $app=$desktop.Launch($binaryPath,$profile,$true)
 $reader=Wait-For {$desktop.Windows($app.Id) | Where-Object {$desktop.Kind($_) -ne '#32770' -and $desktop.Text($_) -like '*Alkitab*' -and $desktop.Children($_).Count -gt 10} | Select-Object -First 1} 'native reader'
 $reading=Control $reader 1008
 $view=Open-Dialog 'Perumpamaan Yesus' 1158 (Control $reader 1108)
 Search-At $view 2360 'Samaria'
 Choose-ByName $view 2363 'Samaria'
 $body=Control $view 2365
 $bodyText=$desktop.Text($body)
 Check ($desktop.Visible($body) -and $desktop.ReadOnlyEdit($body) -and $bodyText.Length -ge 240) 'parables now has a single readable study body'
 $h=[regex]::Match($bodyText,'(?i)konteks historis')
 $e=[regex]::Match($bodyText,'(?i)eksegesis')
 $a=[regex]::Match($bodyText,'(?i)hermeneutika')
 Check ($h.Success -and $e.Success -and $a.Success -and $h.Index -lt $e.Index -and $e.Index -lt $a.Index) 'parables body has all three headings in readable order'
 $art=Control $view 2375
 $caption=Control $view 2376
 Check ($desktop.Visible($art) -and $desktop.Visible($caption) -and $desktop.Text($caption).Trim().Length -ge 5) 'Good Samaritan has a visible illustration and caption'
 Check ([bool](Wait-For {if(Capture-Native $art '' 24){$true}} 'Good Samaritan raster')) 'Good Samaritan actual art is rich and nonblank'
 Capture-IfRequested $view 'studi-perumpamaan-samaria.png'
 Close-Dialog $view
 if(!$OnlyParables){
  $dictionary=Open-Dialog 'Kamus Alkitab' 1159
  Check ((Count-At $dictionary 2381) -gt 0) 'independent Kamus Alkitab opens from Bahan'
  Search-At $dictionary 2380 'Samaria'
  Choose-ByName $dictionary 2381 'Samaria'
  Check ((Panel-Text $dictionary 2382) -match 'Samaria' -and (Panel-Text $dictionary 2383).Trim().Length -ge 50) 'native dictionary returns meaningful exact Samaria definition'
  Search-At $dictionary 2380 '__kata_uji_59595__'
  [void](Wait-For {if((Count-At $dictionary 2381) -eq 0){$true}} 'empty dictionary result')
  Check ((Panel-Text $dictionary 2382) -notmatch 'Samaria' -and !$desktop.Enabled((Control $dictionary 1))) 'unknown dictionary query does not show stale definition or link'
  Close-Dialog $dictionary

  Passage 'Lukas 10:33' '(?<!\d)10:33(?!\d)'
  $verse=Verse-Entry '32'
  [void]$desktop.Send($reading,0x00b1,$verse.Index,[IntPtr]($verse.Index+11))
  $selection=$desktop.Send($reading,0x00b0,0,[IntPtr]::Zero)
  $before=Panel-Text $reader 1016
  Check (($selection -band 0xffff) -ne (($selection -shr 16) -band 0xffff)) 'test highlighted an independent real word range'
  $dictionary=Open-RightClick '33' 'Samaria' $DictionaryMnemonic 'Kamus Alkitab'
  Check ((Panel-Text $dictionary 2380) -match '^Samaria$' -and (Panel-Text $dictionary 2382) -match 'Samaria') 'right-click outside the highlight resolves exact clicked word Samaria'
  Capture-IfRequested $dictionary 'studi-kamus-samaria.png'
  Close-Dialog $dictionary
  Check ($desktop.Send($reading,0x00b0,0,[IntPtr]::Zero) -eq $selection -and (Panel-Text $reader 1016) -ceq $before) 'dictionary preserves prior selection and reader address'
  $unknown=Open-RightClick '33' 'Akan' $DictionaryMnemonic 'Kamus Alkitab' -AllowAbsent
  if($unknown -ne [IntPtr]::Zero){
   Check ((Panel-Text $unknown 2380) -match '^Akan$' -and (Count-At $unknown 2381) -eq 0 -and (Panel-Text $unknown 2382) -notmatch 'Samaria') 'unindexed clicked word opens explicit empty dictionary result'
   Close-Dialog $unknown
  }else{Check $true 'unindexed clicked word does not open or substitute a dictionary entry'}
  Check ($desktop.Send($reading,0x00b0,0,[IntPtr]::Zero) -eq $selection) 'unknown word keeps reader selection unchanged'

  $commentary=Open-RightClick '33' 'Samaria' $CommentaryMnemonic 'Tafsiran Alkitab'
  $query=Panel-Text $commentary 2380
  $status=Panel-Text $commentary 2384
  $source=Panel-Text $commentary 2385
  Check (($query+' '+$status+' '+$source) -match '(?i)Lukas\s+10\s*:\s*33(?!\d)') 'Tafsiran right-click retains exact clicked verse before showing matching passage'
  Check ((Count-At $commentary 2381) -gt 0 -and ((Panel-Text $commentary 2382)+' '+$source+' '+(Panel-Text $commentary 2383)) -match '(?i)Samaria|Lukas\s+10\s*:\s*25') 'Tafsiran finds covering passage for Luke 10:33'
  Capture-IfRequested $commentary 'studi-tafsiran-lukas-10.png'
  Close-Dialog $commentary
  Check ($desktop.Send($reading,0x00b0,0,[IntPtr]::Zero) -eq $selection -and (Panel-Text $reader 1016) -ceq $before) 'commentary preserves prior selection and reader address'

  Passage 'Lukas 10:6' '(?<!\d)10:6(?!\d)'
  $commentary=Open-RightClick '6' 'damai' $CommentaryMnemonic 'Tafsiran Alkitab'
  $none=(Panel-Text $commentary 2382)+' '+(Panel-Text $commentary 2384)+' '+(Panel-Text $commentary 2385)
  Check ((Count-At $commentary 2381) -eq 0 -and !$desktop.Enabled((Control $commentary 1)) -and $none -match '(?i)Lukas\s+10\s*:\s*6(?!\d)' -and $none -notmatch 'Samaria') 'uncovered right-click verse shows precise Luke 10:6 empty state, not nearest commentary'
  Close-Dialog $commentary
  $commentary=Open-Dialog 'Tafsiran Alkitab' 1160
  Search-At $commentary 2380 '3 Yohanes 1:14'
  [void](Wait-For {if((Count-At $commentary 2381) -eq 0){$true}} 'unsupported exact reference yields no commentary')
  Check (!$desktop.Enabled((Control $commentary 1)) -and (Panel-Text $commentary 2382) -notmatch 'Samaria') 'unsupported exact verse has no stale or substitute commentary'
  Close-Dialog $commentary
 }
}finally{
 if($app){
  if(!$app.HasExited){$app.Kill();$app.WaitForExit()}
  $app.Dispose()
 }
 if($desktop){$desktop.Dispose()}
 $settingsDir=Join-Path $profile 'AlkitabKlasik'
 $settings=Join-Path $settingsDir 'settings.ini'
 if(Test-Path -LiteralPath $settings -PathType Leaf){Remove-Item -LiteralPath $settings}
 foreach($path in @($settingsDir,$profile)){
  if((Test-Path -LiteralPath $path -PathType Container) -and !(Get-ChildItem -Force -LiteralPath $path)){Remove-Item -LiteralPath $path}
 }
}
"$checks/$checks isolated study library checks passed."
