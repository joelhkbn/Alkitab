param([string]$Binary=(Join-Path $PSScriptRoot '..\build\Alkitab-Klasik.exe'),[string]$CapturePath)
$ErrorActionPreference='Stop'
# Share the existing isolated Win32 test harness, without running any verse-card cases.
# The only state touched is under a newly allocated temporary LOCALAPPDATA directory.
$cardScript=Join-Path $PSScriptRoot 'verse-card-ui-smoke.ps1'
$tokens=$null
$parseErrors=$null
$ast=[System.Management.Automation.Language.Parser]::ParseFile($cardScript,[ref]$tokens,[ref]$parseErrors)
if($parseErrors.Count){throw "Could not parse the isolated test harness: $($parseErrors[0])"}
$source=$ast.Find({
 param($node)
 $node -is [System.Management.Automation.Language.StringConstantExpressionAst] -and
 $node.Value.Contains('public sealed class BibleVerseCardDesktop')
},$true)
if(!$source){throw 'Isolated desktop test harness missing.'}
if(!('BibleVerseCardDesktop' -as [type])){Add-Type -TypeDefinition $source.Value}

$binaryPath=(Resolve-Path -LiteralPath $Binary).Path
$profile=Join-Path ([IO.Path]::GetTempPath()) ('qa-startup-guide-'+[guid]::NewGuid().ToString('N'))
$settingsDir=Join-Path $profile 'AlkitabKlasik'
$ini=Join-Path $settingsDir 'settings.ini'
$instances=[Collections.Generic.List[Diagnostics.Process]]::new()
$desktop=$null
$checks=0

function Check([bool]$ok,[string]$label){
 if(!$ok){throw "FAIL $label"}
 $script:checks++
 "PASS $label"
}
function Wait-Window($process,[bool]$wantGuide,[int]$millis=5000){
 $timer=[Diagnostics.Stopwatch]::StartNew()
 do {
  if($process.HasExited){throw "Test process exited: $($process.ExitCode)"}
  foreach($win in $desktop.Windows($process.Id)){
   $kind=$desktop.Kind($win)
   $title=$desktop.Text($win)
   if($wantGuide){
    if($kind -eq '#32770' -and $title -ceq 'Panduan cepat'){return $win}
   } elseif($kind -ne '#32770' -and $title -like '*Alkitab*' -and $desktop.Children($win).Count -gt 10){
    return $win
   }
  }
  Start-Sleep -Milliseconds 55
 } while($timer.ElapsedMilliseconds -lt $millis)
 return [IntPtr]::Zero
}
function Start-Reader {
 $process=$desktop.Launch($binaryPath,$profile,$false)
 $instances.Add($process)
 $window=Wait-Window $process $false
 if($window -eq [IntPtr]::Zero){throw 'No isolated reader window.'}
 [pscustomobject]@{Process=$process;Window=$window}
}
function Capture-Guide([IntPtr]$guide){
 if(!$CapturePath){return}
 Add-Type -AssemblyName System.Drawing
 $size=$desktop.Extent($guide)
 $bitmap=[Drawing.Bitmap]::new($size[0],$size[1])
 try {
  $gfx=[Drawing.Graphics]::FromImage($bitmap)
  try {
   $dc=$gfx.GetHdc()
   try {$desktop.Print($guide,$dc)}finally{$gfx.ReleaseHdc($dc)}
  } finally {$gfx.Dispose()}
  $bitmap.Save([IO.Path]::GetFullPath($CapturePath),[Drawing.Imaging.ImageFormat]::Png)
 } finally {$bitmap.Dispose()}
}
function Close-Guide($app,[IntPtr]$guide,[bool]$accept){
 if($accept){
  $start=$desktop.Child($guide,1)
  if($start -eq [IntPtr]::Zero){throw 'Mulai baca button missing.'}
  $desktop.Post($guide,0x111,1,$start)
 } else {
  $desktop.Post($guide,0x10,0,[IntPtr]::Zero)
 }
 foreach($i in 1..45){
  if($desktop.Windows($app.Process.Id) -notcontains $guide){return}
  Start-Sleep -Milliseconds 55
 }
 throw 'Modal guide did not close.'
}
function Close-Reader($app){
 $desktop.Post($app.Window,0x10,0,[IntPtr]::Zero)
 if(!$app.Process.WaitForExit(5000)){throw 'Reader did not exit gracefully.'}
}
function HiddenPreference {
 if(!(Test-Path -LiteralPath $ini -PathType Leaf)){return $false}
 (Get-Content -LiteralPath $ini -Raw) -match '(?im)^hideGuide\s*=\s*1\s*$'
}
function Guide-Checkbox([IntPtr]$window){
 $c=$desktop.Child($window,1702)
 if($c -eq [IntPtr]::Zero){throw 'Guide checkbox missing.'}
 return $c
}
function Is-Checked([IntPtr]$control){
 $desktop.Send($control,0x00f0,0,[IntPtr]::Zero) -eq 1 # BM_GETCHECK
}
function Set-Checked([IntPtr]$control){
 [void]$desktop.Send($control,0x00f1,1,[IntPtr]::Zero) # BM_SETCHECK, BST_CHECKED
}

try {
 [void](New-Item -ItemType Directory -Path $profile)
 $desktop=[BibleVerseCardDesktop]::new()

 $app=Start-Reader
 $guide=Wait-Window $app.Process $true
 Check ($guide -ne [IntPtr]::Zero) 'fresh profile opens the Panduan cepat modal'

 $checkbox=Guide-Checkbox $guide
 Check (($desktop.Text($checkbox) -replace '&','') -ceq 'Jangan tampilkan lagi') 'checkbox has explicit Indonesian label'
 Check (!(Is-Checked $checkbox)) 'checkbox is unchecked by default'
 $intro=$desktop.Child($guide,1701)
 Check ($intro -ne [IntPtr]::Zero -and $desktop.Text($intro).Length -gt 45) 'guide contains actual help text'
 if($CapturePath) {Start-Sleep -Milliseconds 350; Capture-Guide $guide}
 Set-Checked $checkbox
 Close-Guide $app $guide $false
 Check ($desktop.Enabled($app.Window)) 'dismissing the guide enables the reader again'
 Close-Reader $app
 Check (!(HiddenPreference)) 'closing via X does not commit a checked box'

 $app=Start-Reader
 $guide=Wait-Window $app.Process $true
 Check ($guide -ne [IntPtr]::Zero) 'guide reopens after cancelling'
 Close-Guide $app $guide $true
 Close-Reader $app
 Check (!(HiddenPreference)) 'Mulai baca without checking does not hide future guide'

 $app=Start-Reader
 $guide=Wait-Window $app.Process $true
 Check ($guide -ne [IntPtr]::Zero) 'guide reopens after accepting unchecked'
 Set-Checked (Guide-Checkbox $guide)
 Close-Guide $app $guide $true
 Close-Reader $app
 Check (HiddenPreference) 'checked box persists hideGuide=1 after accepting'

 $app=Start-Reader
 Check ((Wait-Window $app.Process $true 1600) -eq [IntPtr]::Zero) 'guide stays hidden on relaunch'
 $desktop.Post($app.Window,0x111,1156,[IntPtr]::Zero)
 $guide=Wait-Window $app.Process $true
 Check ($guide -ne [IntPtr]::Zero) 'Info > Panduan cepat can reopen the guide manually'
 Close-Guide $app $guide $false
 Close-Reader $app
 Check (HiddenPreference) 'manually reopening and cancelling keeps the existing preference'
} finally {
 foreach($p in $instances){
  if(!$p.HasExited){$p.Kill();$p.WaitForExit()}
  $p.Dispose()
 }
 if($desktop){$desktop.Dispose()}
 if(Test-Path -LiteralPath $ini -PathType Leaf){Remove-Item -LiteralPath $ini}
 foreach($dir in @($settingsDir,$profile)){
  if((Test-Path -LiteralPath $dir -PathType Container) -and !(Get-ChildItem -LiteralPath $dir -Force)){Remove-Item -LiteralPath $dir}
 }
}
"$checks/$checks isolated startup guide checks passed."
