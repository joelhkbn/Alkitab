param(
 [string]$Binary=(Join-Path $PSScriptRoot '..\build\Alkitab-Klasik.exe'),
 [switch]$ExpectLegacy
)
$ErrorActionPreference='Stop'
Add-Type -Path (Join-Path $PSScriptRoot 'BibleUiProbe.cs')
Add-Type -TypeDefinition @'
using System;
using System.Runtime.InteropServices;
using System.Text;
public static class BibleContextProbe {
 [DllImport("user32.dll")] public static extern uint GetDpiForWindow(IntPtr w);
 [DllImport("user32.dll")] public static extern bool SetWindowPos(IntPtr w,IntPtr after,int x,int y,int width,int height,uint flags);
 [DllImport("user32.dll",CharSet=CharSet.Unicode)] static extern IntPtr SendMessageTimeoutW(IntPtr w,uint msg,IntPtr a,StringBuilder b,uint flags,uint timeout,out IntPtr result);
 public static string Text(IntPtr w) {
  var value = new StringBuilder(32768); IntPtr result;
  if(SendMessageTimeoutW(w,0xD,(IntPtr)value.Capacity,value,2,2000,out result)==IntPtr.Zero)
   throw new Exception("RichEdit WM_GETTEXT timed out");
  return value.ToString();
 }
}
'@
$binaryPath=(Resolve-Path -LiteralPath $Binary).Path
$profile=Join-Path ([IO.Path]::GetTempPath()) ('qa-verse-context-'+[Guid]::NewGuid().ToString('N'))
$settingsDir=Join-Path $profile 'AlkitabKlasik'
$ini=Join-Path $settingsDir 'settings.ini'
$p=$null
$h=[IntPtr]::Zero
$checks=0
$failures=0
$width=0

function Start-Reader {
 $start=[Diagnostics.ProcessStartInfo]::new()
 $start.FileName=$binaryPath; $start.WindowStyle=[Diagnostics.ProcessWindowStyle]::Hidden; $start.Arguments='--no-guide'
 $start.WorkingDirectory=[IO.Path]::GetTempPath(); $start.UseShellExecute=$false
 $start.EnvironmentVariables['LOCALAPPDATA']=$profile
 $script:p=[Diagnostics.Process]::Start($start)
 foreach($i in 1..50){
  Start-Sleep -Milliseconds 150
  if($p.HasExited){throw "App exited before test: $($p.ExitCode)"}
  foreach($w in [BibleUi]::Top([uint32]$p.Id)){
   if(([BibleUi]::Text($w) -like '*Alkitab*') -and ([BibleUi]::Kids($w).Count -gt 10)){
    $script:h=$w; return
   }
  }
 }
 throw 'No test app window.'
}
function Control([int]$id){
 foreach($child in [BibleUi]::Kids($h)){if([BibleUi]::GetDlgCtrlID($child) -eq $id){return $child}}
 throw "Control $id missing."
}
function Text-Of([int]$id){[BibleUi]::Text((Control $id))}
function Cmd([int]$id){[void][BibleUi]::Send($h,0x111,$id,(Control $id))}
function Find-Passage([string]$q){[BibleUi]::SetText((Control 1009),$q); Cmd 1011}
function Test-Context([bool]$ok,[string]$label){
 $script:checks++
 if($ok){"PASS $label"}
 else{
  $script:failures++
  $status=if($h -ne [IntPtr]::Zero){Text-Of 1016}else{'(reader closed)'}
  "FAIL $label | Status: $status"
 }
}
function Resize-Reader([int]$logicalWidth,[int]$logicalHeight){
 $dpi=[BibleContextProbe]::GetDpiForWindow($h)
 if(!$dpi){$dpi=96}
 $x=[int]($logicalWidth*[double]$dpi/96); $y=[int]($logicalHeight*[double]$dpi/96)
 if(![BibleContextProbe]::SetWindowPos($h,[IntPtr]::Zero,0,0,$x,$y,0x16)){throw 'Hidden test-window resize failed'}
 $script:width=$logicalWidth
}
function Inspect-Context([int]$expected){
 $reader=Control 1008
 $raw=[BibleContextProbe]::Text($reader)
 $cr=[string][char]13; $lf=[string][char]10
 $body=$raw.Replace($cr+$lf,$cr).Replace($lf,$cr)
 $numberMatches=[regex]::Matches($body,'(?:^|\r)(?<n>[1-9]\d*)  ')
 $target=@($numberMatches | Where-Object {[int]$_.Groups['n'].Value -eq $expected} | Select-Object -First 1)
 if(!$target.Count){throw "Target verse $expected not found in displayed chapter."}
 $character=$target[0].Groups['n'].Index
 $line=[BibleUi]::Send($reader,0x436,0,[IntPtr]$character)
 if($line -lt 0){throw "Native RichEdit could not resolve visual line for $expected"}
 $top=[BibleUi]::Send($reader,0xce,0,[IntPtr]::Zero)
 $pos=[BibleUi]::Send($reader,0xbb,$top,[IntPtr]::Zero)
 $caret=[BibleUi]::Send($reader,0xb0,0,[IntPtr]::Zero)
 $first=@($numberMatches | Where-Object {$_.Groups['n'].Index -le $pos} | Select-Object -Last 1)
 [pscustomobject]@{
  Target=$expected; TargetChar=$character; Line=$line; Top=$top
  TopVerse=if($first.Count){[int]$first[0].Groups['n'].Value}else{0}
  Offset=$line-$top; Caret=$caret -band 0xffff; SelectionEnd=($caret -shr 16) -band 0xffff
 }
}
function Report-Inspection([string]$name,$offset){
 "INFO $name width=$width | top verse $($offset.TopVerse), visible line $($offset.Top), target line $($offset.Line), offset $($offset.Offset), caret $($offset.Caret)/$($offset.TargetChar)"
}
function Close-Reader{
 [void][BibleUi]::Send($h,0x10,0,[IntPtr]::Zero)
 if(!$p.WaitForExit(5000)){throw 'Graceful close timed out.'}
 $p.Dispose(); $script:p=$null; $script:h=[IntPtr]::Zero
}

try {
 Start-Reader
 Test-Context (([BibleUi]::Kind((Control 1008))) -match 'RichEdit') 'native RichEdit is in use'
 foreach($size in @(@(1080,690),@(695,420))){
  Resize-Reader $size[0] $size[1]
  Find-Passage 'Mzm 119:105'
  $v=Inspect-Context 105
  Report-Inspection 'Mzm 119:105' $v
  Test-Context ($v.Caret -eq $v.TargetChar -and $v.SelectionEnd -eq $v.Caret -and (Text-Of 1016) -match '119:105') "accurate caret and reference after Mzm 119:105 at width $width"
  if($ExpectLegacy){
   Test-Context ($v.Offset -eq 0) "old build pins Mzm 119:105 to first visual line at width $width"
  }else{
   Test-Context ($v.Offset -ge 1 -and $v.Offset -le 3 -and $v.TopVerse -eq 104) "Mzm 119:105 keeps preceding verse context at width $width"
  }

  Find-Passage 'Mzm 119:170'
  $v=Inspect-Context 170
  Report-Inspection 'Mzm 119:170' $v
  Test-Context ($v.Offset -ge 0 -and $v.Caret -eq $v.TargetChar -and (Text-Of 1016) -match '119:170') "near-end Mzm 119:170 remains accurate at width $width"

  Find-Passage 'Yoh 3:16'
  $v=Inspect-Context 16
  Report-Inspection 'Yoh 3:16' $v
  Test-Context ($v.Caret -eq $v.TargetChar -and (Text-Of 1016) -match '\b3:16') "Yoh 3:16 maps to the exact verse caret at width $width"
  if(!$ExpectLegacy){Test-Context ($v.Offset -gt 0 -and $v.TopVerse -lt 16) "Yoh 3:16 retains preceding context at width $width"}

  Find-Passage 'Yoh 3:16-18'
  $v=Inspect-Context 16
  Report-Inspection 'Yoh 3:16-18' $v
  Test-Context ($v.Caret -eq $v.TargetChar -and (Text-Of 1016) -match '\b3:16-18') "range keeps first-verse caret and requested passage at width $width"
  if(!$ExpectLegacy){Test-Context ($v.Offset -gt 0 -and $v.TopVerse -lt 16) "same-chapter range retains context at width $width"}

  Find-Passage 'Yoh 3:1'
  $v=Inspect-Context 1
  Report-Inspection 'Yoh 3:1' $v
  $hasOfficialOpeningTitle=(Text-Of 1008) -match '^Arti Dilahirkan Kembali(?:\r\n|\r|\n)'
  $leadingFits=if($hasOfficialOpeningTitle){$v.Offset -ge 1 -and $v.TargetChar -gt 0 -and $v.TopVerse -eq 0}else{$v.Offset -eq 0 -and $v.TargetChar -eq 0 -and $v.TopVerse -eq 1}
  Test-Context ($v.Top -eq 0 -and $v.Caret -eq $v.TargetChar -and $leadingFits) "chapter first verse and any official heading do not overscroll at width $width"
 }
 Resize-Reader 1080 690
 Find-Passage 'Mzm 119:105'
 $before=Inspect-Context 105
 Cmd 1106
 $zoom=Inspect-Context 105
 Test-Context ($zoom.TopVerse -eq $before.TopVerse -and $zoom.Caret -eq $zoom.TargetChar) 'zoom retains the initial visible verse and target caret'
 [void][BibleUi]::Send((Control 1008),0xb6,0,[IntPtr]10)
 $manual=Inspect-Context 105
 Test-Context ($manual.Top -gt $zoom.Top -and $manual.Caret -eq $manual.TargetChar) 'manual scroll moves only the viewport'
 Close-Reader
 $saved=Get-Content -Raw -LiteralPath $ini
 Test-Context ($saved -match '(?m)^verse=105\r?$' -and $saved -match ('(?m)^topVerse='+$manual.TopVerse+'\r?$')) 'saved reference and separately chosen scroll verse match actual UI'
 Start-Reader
 $restored=Inspect-Context 105
 Test-Context ($restored.TopVerse -eq $manual.TopVerse -and $restored.Caret -eq $restored.TargetChar) 'restart restores manual visible verse without moving exact target caret'
 Close-Reader
} finally {
 if($p){if(!$p.HasExited){$p.Kill();$p.WaitForExit()};$p.Dispose()}
 if(Test-Path -LiteralPath $ini -PathType Leaf){Remove-Item -LiteralPath $ini}
 foreach($dir in @($settingsDir,$profile)){
  if((Test-Path -LiteralPath $dir -PathType Container) -and !(Get-ChildItem -LiteralPath $dir -Force)){Remove-Item -LiteralPath $dir}
 }
}
"{0}/{1} native verse-context checks passed." -f ($checks-$failures),$checks
if($failures){exit 1}
