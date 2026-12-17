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
 $bounds='[DllImport("user32.dll")] static extern bool IsWindowVisible(IntPtr w); public bool Visible(IntPtr w) {return Within(() => IsWindowVisible(w));} [DllImport("user32.dll",EntryPoint="GetWindowLongW")] static extern int GetWindowLongW(IntPtr w,int n); public bool ReadOnlyEdit(IntPtr w) {return Within(() => ((GetWindowLongW(w,-16)&0x800)!=0));} public int[] Bounds(IntPtr w) {return Within(() => {Rect r;if(!GetWindowRect(w,out r))throw new SystemException("GetWindowRect failed");return new int[]{r.Left,r.Top,r.Right,r.Bottom};});}'
 $syncPaint=$source.Value.Replace('public bool Enabled(IntPtr w)',$bounds+' public bool Enabled(IntPtr w)').Replace('!PrintWindow(w,dc,2)&&!PrintWindow(w,dc,0)','!PrintWindow(w,dc,0)&&!PrintWindow(w,dc,2)')
 Add-Type -TypeDefinition $syncPaint
}
Add-Type -AssemblyName System.Drawing
$profile=Join-Path ([IO.Path]::GetTempPath()) ('qa-parables-'+[guid]::NewGuid().ToString('N'))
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
function Open-Parables([IntPtr]$reader){
 $bar=Control $reader 1108
 if(!$desktop.Enabled($bar) -or !$desktop.Visible($bar) -or $desktop.Text($bar) -notmatch 'Perumpamaan'){throw 'Native, labeled toolbar button not available'}
 $desktop.Post($bar,0x00f5,0,[IntPtr]::Zero)
 return (Wait-For {$desktop.Windows($app.Id) | Where-Object {$desktop.Text($_) -ceq 'Perumpamaan Yesus'} | Select-Object -First 1} 'native Perumpamaan Yesus dialog')
}
function Find-Story([string]$pattern){
 $n=$desktop.Send($stories,0x018b,0,[IntPtr]::Zero)
 for($i=0;$i -lt $n;$i++){
  $item=$desktop.ListItem($stories,$i)
  if($item -match $pattern){return [pscustomobject]@{Index=$i;Text=$item}}
 }
 return $null
}
function Pick-Story([string]$pattern){
 $item=Wait-For {Find-Story $pattern} "find $pattern"
 [void]$desktop.Send($stories,0x0186,$item.Index,[IntPtr]::Zero)
 [void]$desktop.Send($view,0x0111,(2363 -bor (1 -shl 16)),$stories)
 return $item.Text
}
function Pick-Filter([int]$id,[int]$index){
 $box=Control $view $id
 if($desktop.Send($box,0x014e,$index,[IntPtr]::Zero) -ne $index){throw "Combo $id lacks $index"}
 [void]$desktop.Send($view,0x0111,($id -bor (1 -shl 16)),$box)
}
function Search-Stories([string]$needle){
 $input=Control $view 2360
 $desktop.WriteText($input,$needle)
 # WM_SETTEXT does not consistently generate EN_CHANGE across all native edit styles.
 [void]$desktop.Send($view,0x0111,(2360 -bor (0x0300 -shl 16)),$input)
}
function Story-Count(){return $desktop.Send($stories,0x018b,0,[IntPtr]::Zero)}
function Capture-Panel([IntPtr]$handle,[string]$path){
 if(Test-Path -LiteralPath $path){throw "Refusing to overwrite $path"}
 $size=$desktop.Extent($handle)
 if($size[0] -lt 100 -or $size[1] -lt 100 -or $size[0] -gt 4000 -or $size[1] -gt 4000){throw 'Unexpected screenshot dimensions'}
 $image=[Drawing.Bitmap]::new($size[0],$size[1])
 try{
  $g=[Drawing.Graphics]::FromImage($image)
  try{$dc=$g.GetHdc();try{$desktop.Print($handle,$dc)}finally{$g.ReleaseHdc($dc)}}finally{$g.Dispose()}
  $colors=[Collections.Generic.HashSet[int]]::new()
  for($y=5;$y -lt $image.Height;$y+=9){for($x=5;$x -lt $image.Width;$x+=9){[void]$colors.Add($image.GetPixel($x,$y).ToArgb())}}
  Check ($colors.Count -ge 5) 'native Parables screenshot rendered nonblank'
  $image.Save($path,[Drawing.Imaging.ImageFormat]::Png)
 }finally{$image.Dispose()}
}
try{
 [void](New-Item -ItemType Directory -Path $profile)
 if($CaptureDirectory){
  if(!(Test-Path -LiteralPath $CaptureDirectory -PathType Container)){[void](New-Item -ItemType Directory -Path $CaptureDirectory)}
  $CaptureDirectory=(Resolve-Path -LiteralPath $CaptureDirectory).Path
 }
 $desktop=[BibleVerseCardDesktop]::new()
 $app=$desktop.Launch($binaryPath,$profile,$true)
 $reader=Wait-For {$desktop.Windows($app.Id) | Where-Object {$desktop.Kind($_) -ne '#32770' -and $desktop.Text($_) -like '*Alkitab*' -and $desktop.Children($_).Count -gt 10} | Select-Object -First 1} 'reader startup'
 $status=Control $reader 1016
 $original=$desktop.Text($status)
 $view=Open-Parables $reader
 Check ($view -ne $reader -and $desktop.Windows($app.Id) -contains $reader) 'dedicated Perumpamaan Yesus window opened via the toolbar'
 $stories=Control $view 2363
 $gospel=Control $view 2361
 $theme=Control $view 2362
 $refs=Control $view 2368
 $total=Story-Count
 Check ($total -ge 30 -and $desktop.Text((Control $view 2369)) -match "(?<!\d)$total(?!\d)") "complete collection visible ($total entries)"
 Check ($desktop.Send($gospel,0x0146,0,[IntPtr]::Zero) -eq 5 -and $desktop.Send($theme,0x0146,0,[IntPtr]::Zero) -ge 3) 'all four Gospel filters plus All and multiple theme categories'
 Search-Stories 'Samaria'
 $matched=Pick-Story 'Samaria'
 Check ($matched -match 'Samaria' -and (Story-Count) -lt $total -and $desktop.Text((Control $view 2364)) -match 'Samaria') 'search chooses the actual Good Samaritan entry'
 $texts=@(foreach($id in 2365,2366,2367){
  $box=Control $view $id
  $value=$desktop.Text($box)
  Check ($desktop.Visible($box) -and $desktop.ReadOnlyEdit($box) -and $value.Trim().Length -ge 60) "analysis pane $id readable, populated and read-only" | Out-Host
  $value
 })
 Check (($texts|Select-Object -Unique).Count -eq 3) 'historical, exegesis and hermeneutic panes show distinct content'
 $captions=@($desktop.Children($view) | Where-Object {$desktop.Kind($_) -ceq 'Static'} | ForEach-Object {$desktop.Text($_)})
 Check (($captions -match '^Konteks historis').Count -eq 1 -and ($captions -match '^Eksegesis').Count -eq 1 -and ($captions -match '^Hermeneutika').Count -eq 1) 'native labels identify all three requested study layers'
 Check ($desktop.Text($refs) -match 'Lukas\s+10:25[\u2013-]37' -and $desktop.Enabled((Control $view 1))) 'Good Samaritan exposes its exact Luke passage'
 if($CaptureDirectory){Capture-Panel $view (Join-Path $CaptureDirectory 'perumpamaan-orang-samaria.png')}
 Pick-Filter 2361 1
 [void](Wait-For {if((Story-Count) -eq 0){$true}} 'Matius excludes Samaria')
 Check (!$desktop.Enabled((Control $view 1))) 'Gospel + query are combined and empty states disable Buka ayat'
 Pick-Filter 2361 3
 [void](Wait-For {Find-Story 'Samaria'} 'Lukas includes Samaria')
 Check ((Story-Count) -gt 0) 'Lukas filter retains the Good Samaritan'
 Search-Stories '__invalid_parable_query_9955__'
 [void](Wait-For {if((Story-Count) -eq 0){$true}} 'invalid search yields no entries')
 Check (!$desktop.Enabled((Control $view 1))) 'unmatched search does not leave an active stale passage'
 $desktop.Post((Control $view 2371),0x00f5,0,[IntPtr]::Zero)
 [void](Wait-For {if((Story-Count) -eq $total){$true}} 'reset restores full catalog')
 Check (!$desktop.Text((Control $view 2360)) -and $desktop.Send($gospel,0x0147,0,[IntPtr]::Zero) -eq 0) 'reset clears query and active Gospel filter'
 Pick-Filter 2362 1
 [void](Wait-For {if((Story-Count) -gt 0 -and (Story-Count) -lt $total){$true}} 'theme narrows catalog')
 Check ((Story-Count) -lt $total) 'native theme filter selects a proper subset'
 Pick-Filter 2362 0
 Search-Stories 'Penabur'
 [void](Pick-Story 'Penabur')
 Check ($desktop.Send($refs,0x0146,0,[IntPtr]::Zero) -ge 3) 'Penabur keeps three parallel Gospel readings'
 $parallel=@(for($i=0;$i -lt $desktop.Send($refs,0x0146,0,[IntPtr]::Zero);$i++){
  Pick-Filter 2368 $i
  $desktop.Text($refs)
 })
 Check (($parallel -match 'Matius\s+13:').Count -eq 1 -and ($parallel -match 'Markus\s+4:').Count -eq 1 -and ($parallel -match 'Lukas\s+8:').Count -eq 1) 'three paired readings cite Matthew 13, Mark 4, and Luke 8'
 $desktop.Post((Control $view 2),0x00f5,0,[IntPtr]::Zero)
 [void](Wait-For {if($desktop.Windows($app.Id) -notcontains $view){$true}} 'close Parables without navigating')
 Check ($desktop.Text($status) -ceq $original) 'closing the dialog preserves prior reader position'
 $view=Open-Parables $reader
 $stories=Control $view 2363
 Search-Stories 'Samaria'
 [void](Pick-Story 'Samaria')
 $desktop.Post((Control $view 1),0x00f5,0,[IntPtr]::Zero)
 $newAddress=Wait-For { $t=$desktop.Text($status);if($t -match '(?<!\d)10\s*:\s*25(?!\d)'){$t} } 'open Luke 10:25 from Good Samaritan'
 $books=Control $reader 1004
 $bIndex=$desktop.Send($books,0x0188,0,[IntPtr]::Zero)
 Check ($desktop.ListItem($books,$bIndex) -match 'Lukas' -and $newAddress -match '(?<!\d)10\s*:\s*25(?!\d)' -and $desktop.Windows($app.Id) -notcontains $view) 'Buka ayat opens exact Luke 10:25 in the native reader'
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
"$checks/$checks isolated Parables checks passed."
