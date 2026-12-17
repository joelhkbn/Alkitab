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
 $bounds+=' [DllImport("user32.dll")] static extern bool SetWindowPos(IntPtr w,IntPtr a,int x,int y,int cx,int cy,uint f); public bool Resize(IntPtr w,int cx,int cy) {return Within(() => SetWindowPos(w,IntPtr.Zero,0,0,cx,cy,0x16));} public bool VerticalScroll(IntPtr w) {return Within(() => ((GetWindowLongW(w,-16)&0x00200000)!=0));}'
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
 if($child -eq [IntPtr]::Zero){
  $folio=$desktop.Child($parent,2377)
  if($folio -ne [IntPtr]::Zero){$child=$desktop.Child($folio,$id)}
 }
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
function Measure-Grid([IntPtr]$window,[string]$layout){
 $bounds=$desktop.Bounds($window)
 $data=[ordered]@{Width=$bounds[2]-$bounds[0];Height=$bounds[3]-$bounds[1];Elements=[ordered]@{}}
 $ids=[ordered]@{Title=2364;Reference=2382;Open=1;Image=2375;Caption=2376;Body=2365;Section=2378;Folio=2377;Catalog=2363;Prev=2372;Next=2373;Close=2}
 foreach($key in $ids.Keys){
  $ctrl=Control $window $ids[$key]
  if(!$desktop.Visible($ctrl)){continue}
  $r=$desktop.Bounds($ctrl)
  $data.Elements[$key]=@(($r[0]-$bounds[0]),($r[1]-$bounds[1]),($r[2]-$bounds[0]),($r[3]-$bounds[1]))
 }
 if($CaptureDirectory){
  $path=Join-Path $CaptureDirectory ($layout+'.json')
  [IO.File]::WriteAllText($path,($data|ConvertTo-Json -Depth 5),[Text.UTF8Encoding]::new($false))
 }
 return $data
}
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
 $story=Control $view 2365
 $body=$desktop.Text($story)
 Check ($desktop.Visible($story) -and $desktop.ReadOnlyEdit($story) -and $body.Length -ge 240) 'unified study body is visible, readable, and read-only'
 $history=[regex]::Match($body,'(?i)konteks historis')
 $exegetical=[regex]::Match($body,'(?i)eksegesis')
 $application=[regex]::Match($body,'(?i)hermeneutika')
 Check ($history.Success -and $exegetical.Success -and $application.Success -and $history.Index -lt $exegetical.Index -and $exegetical.Index -lt $application.Index) 'linked body preserves the three analysis headings in order'
 Check ($desktop.Text($refs) -match 'Lukas\s+10:25[\u2013-]37' -and $desktop.Enabled((Control $view 1))) 'Good Samaritan exposes its exact Luke passage'
 $folio=Control $view 2377
 $image=Control $view 2375
 $chip=Control $view 2382
 $historyJump=Control $view 2378
 $appJump=Control $view 2380
 Check ($desktop.Visible($chip) -and !$desktop.Visible($refs) -and $desktop.Text($chip) -match 'Lukas\s+10:25[\u2013-]37') 'single citation is readable as text, not an empty dropdown'
 Check ($desktop.VerticalScroll($folio) -and !$desktop.VerticalScroll($story)) 'one scrolling reading folio, not an inset text scrollbar'
 Check ($desktop.Resize($view,1040,740)) 'native window can resize to 1040 by 740'
 $imgRect=$desktop.Bounds($image)
 $jumpRect=$desktop.Bounds($historyJump)
 Check ($desktop.Visible($image) -and $jumpRect[0] -gt $imgRect[2] -and $jumpRect[1] -lt $imgRect[3]) 'wide window pairs art with a purposeful reading index'
 $wide=Measure-Grid $view 'grid-parables-1040'
 $w=$wide.Elements
 Check ($w.Title[0] -eq $w.Reference[0] -and $w.Reference[0] -eq $w.Image[0] -and $w.Image[0] -eq $w.Caption[0] -and $w.Caption[0] -eq $w.Body[0]) "wide grid: headline, verse, artwork, caption and body share x=$($w.Body[0])"
 Check ($w.Open[1] -eq $w.Reference[1] -and $w.Prev[1] -eq $w.Next[1] -and $w.Next[1] -eq $w.Close[1]) 'wide grid: primary verse row and window footer have aligned baselines'
 if($CaptureDirectory){
  Search-Stories ''
  [void](Pick-Story 'Orang Samaria yang Baik')
  [void]$desktop.Send($view,0x0028,$stories.ToInt32(),[IntPtr]1)
  Capture-Panel $view (Join-Path $CaptureDirectory 'perumpamaan-orang-samaria.png')
 }
 Check ($desktop.Resize($view,730,590)) 'narrow window can resize to 730 by 590'
 $imgRect=$desktop.Bounds($image)
 $jumpRect=$desktop.Bounds($historyJump)
 Check ($jumpRect[1] -gt $imgRect[3] -and $jumpRect[0] -ge $imgRect[0]) 'narrow window stacks illustration and reading index'
 $narrow=Measure-Grid $view 'grid-parables-730'
 $n=$narrow.Elements
 Check ($n.Title[0] -eq $n.Reference[0] -and $n.Reference[0] -eq $n.Image[0] -and $n.Image[0] -eq $n.Caption[0] -and $n.Caption[0] -eq $n.Body[0]) "narrow grid: headline, verse, artwork, caption and body share x=$($n.Body[0])"
 $startY=$desktop.Bounds($story)[1]
 $desktop.Post($appJump,0x00f5,0,[IntPtr]::Zero)
 [void](Wait-For {if($desktop.Bounds($story)[1] -lt $startY){$true}} 'section button moves article scroll')
 Check ($desktop.Bounds($story)[1] -lt $startY -and $desktop.Text((Control $view 2364)) -match 'Samaria') 'Penerapan jumps within the same article'
 Search-Stories 'Orang Kaya yang Bodoh'
 [void](Pick-Story 'Orang Kaya yang Bodoh')
 $noArtY=$desktop.Bounds($story)[1]
 $folioY=$desktop.Bounds($folio)[1]
 Check (!$desktop.Visible($image) -and $noArtY -lt ($folioY+140) -and $desktop.Text($story) -match '(?i)warisan') 'no-art entry gives the space directly to its own text'
 if($CaptureDirectory){
  Search-Stories ''
  [void](Pick-Story 'Orang Kaya yang Bodoh')
  [void]$desktop.Send($view,0x0028,$stories.ToInt32(),[IntPtr]1)
  Capture-Panel $view (Join-Path $CaptureDirectory 'perumpamaan-tanpa-ilustrasi-sempit.png')
 }
 Search-Stories 'Samaria'
 [void](Pick-Story 'Samaria')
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
