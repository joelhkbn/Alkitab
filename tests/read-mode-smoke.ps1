param(
 [string]$Binary=(Join-Path $PSScriptRoot '..\build\Alkitab-Klasik.exe'),
 [int]$ModeCommand=1140,
 [switch]$ExpectLegacy
)
$ErrorActionPreference='Stop'
Add-Type -Path (Join-Path $PSScriptRoot 'BibleUiProbe.cs')
Add-Type -TypeDefinition @'
using System;
using System.Runtime.InteropServices;
using System.Text;
public static class BibleReadProbe {
 [DllImport("user32.dll")] static extern IntPtr GetMenu(IntPtr window);
 [DllImport("user32.dll")] static extern IntPtr GetSubMenu(IntPtr menu,int position);
 [DllImport("user32.dll")] static extern uint GetMenuState(IntPtr menu,uint item,uint flags);
 [DllImport("user32.dll",CharSet=CharSet.Unicode)] static extern int GetMenuStringW(IntPtr menu,uint item,StringBuilder text,int cap,uint flags);
 [DllImport("user32.dll")] public static extern int GetWindowLongW(IntPtr w,int index);
 [DllImport("user32.dll")] public static extern uint GetDpiForWindow(IntPtr w);
 [DllImport("user32.dll")] public static extern bool SetWindowPos(IntPtr w,IntPtr after,int x,int y,int width,int height,uint flags);
 [StructLayout(LayoutKind.Sequential)] public struct Rect { public int Left,Top,Right,Bottom; }
 [DllImport("user32.dll")] static extern bool GetWindowRect(IntPtr w,out Rect bounds);
 [DllImport("user32.dll",CharSet=CharSet.Unicode)] static extern IntPtr SendMessageTimeoutW(IntPtr w,uint msg,IntPtr a,StringBuilder b,uint flags,uint timeout,out IntPtr result);
 public static Rect Bounds(IntPtr w) { Rect r; if (!GetWindowRect(w,out r)) throw new Exception("GetWindowRect failed"); return r; }
 public static string Caption(IntPtr w,uint id) {
  var text=new StringBuilder(256); GetMenuStringW(GetSubMenu(GetMenu(w),1),id,text,text.Capacity,0);return text.ToString();
 }
 public static bool Checked(IntPtr w,uint id) {
  uint flags=GetMenuState(GetSubMenu(GetMenu(w),1),id,0);return flags!=0xffffffffu && (flags&8u)!=0;
 }
 public static string Text(IntPtr w) {
  var value=new StringBuilder(32768);IntPtr result;
  if(SendMessageTimeoutW(w,0xd,(IntPtr)value.Capacity,value,2,2000,out result)==IntPtr.Zero)
   throw new Exception("Reader WM_GETTEXT timeout");
  return value.ToString();
 }
}
'@
$binaryPath=(Resolve-Path -LiteralPath $Binary).Path
$profile=Join-Path ([IO.Path]::GetTempPath()) ('qa-read-mode-'+[Guid]::NewGuid().ToString('N'))
$settingsDir=Join-Path $profile 'AlkitabKlasik'
$ini=Join-Path $settingsDir 'settings.ini'
$p=$null
$h=[IntPtr]::Zero
$checks=0
$failures=0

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
function Has-Heading([string]$heading){
 $pattern='^\s*'+[regex]::Escape($heading)+'\s*$'
 @([BibleUi]::Kids($h) | Where-Object {[BibleUi]::Kind($_) -eq 'Static' -and [BibleUi]::Text($_) -match $pattern -and ([BibleReadProbe]::GetWindowLongW($_,-16) -band 0x10000000) -ne 0}).Count -gt 0
}
function Visible-Control([int]$id){
 ([BibleReadProbe]::GetWindowLongW((Control $id),-16) -band 0x10000000) -ne 0
}
function Cmd([int]$id,[int]$notice=0,[IntPtr]$child=[IntPtr]::Zero){
 [void][BibleUi]::Send($h,0x111,($id -bor ($notice -shl 16)),$child)
}
function Find-Passage([string]$q,[int]$button=1011){
 [BibleUi]::SetText((Control 1009),$q); Cmd $button 0 (Control $button)
}
function Switch-Edition([int]$index){
 [void][BibleUi]::Send((Control 1001),0x14e,$index,[IntPtr]::Zero)
 Cmd 1001 1 (Control 1001)
}
function Checked-Mode {[BibleReadProbe]::Checked($h,[uint32]$ModeCommand)}
function Assert-Mode([bool]$ok,[string]$label){
 $script:checks++
 if($ok){"PASS $label"}
 else{
  $script:failures++
  $status=if($h -ne [IntPtr]::Zero){Text-Of 1016}else{'(reader closed)'}
  "FAIL $label | Status: $status"
 }
}
function Resize-Reader([int]$width,[int]$height){
 $dpi=[BibleReadProbe]::GetDpiForWindow($h); if(!$dpi){$dpi=96}
 if(![BibleReadProbe]::SetWindowPos($h,[IntPtr]::Zero,0,0,[int]($width*[double]$dpi/96),[int]($height*[double]$dpi/96),0x16)){
  throw 'Hidden app resize failed.'
 }
}
function Inspect-Context([int]$expected){
 $reader=Control 1008
 $cr=[string][char]13; $lf=[string][char]10
 $body=[BibleReadProbe]::Text($reader).Replace($cr+$lf,$cr).Replace($lf,$cr)
 $numbers=[regex]::Matches($body,'(?:^|\r)(?<n>[1-9]\d*)  ')
 $target=@($numbers | Where-Object {[int]$_.Groups['n'].Value -eq $expected} | Select-Object -First 1)
 if(!$target.Count){throw "Expected verse $expected not present in chapter displayed."}
 $character=$target[0].Groups['n'].Index
 $top=[BibleUi]::Send($reader,0xce,0,[IntPtr]::Zero)
 $pos=[BibleUi]::Send($reader,0xbb,$top,[IntPtr]::Zero)
 $caret=[BibleUi]::Send($reader,0xb0,0,[IntPtr]::Zero)
 $first=@($numbers | Where-Object {$_.Groups['n'].Index -le $pos} | Select-Object -Last 1)
 $r=[BibleReadProbe]::Bounds($reader)
 [pscustomobject]@{
  TargetChar=$character; Caret=$caret -band 0xffff
  TopVerse=if($first.Count){[int]$first[0].Groups['n'].Value}else{0}
  TopLine=$top; Left=$r.Left; Right=$r.Right; ReaderWidth=$r.Right-$r.Left
 }
}
function Close-Reader{
 [void][BibleUi]::Send($h,0x10,0,[IntPtr]::Zero)
 if(!$p.WaitForExit(5000)){throw 'Graceful close timed out.'}
 $p.Dispose(); $script:p=$null; $script:h=[IntPtr]::Zero
}
try {
 Start-Reader
 Resize-Reader 1080 690
 Assert-Mode ((Visible-Control 1002) -and (Visible-Control 1003) -and
              (Visible-Control 1004) -and (Visible-Control 1005) -and (Visible-Control 1008)) 'initial reader uses book, chapter and reading panes'
 Find-Passage 'Mzm 119:105'
 Cmd 1106
 [void][BibleUi]::Send((Control 1008),0xb6,0,[IntPtr]8)
 $base=Inspect-Context 105
 Assert-Mode ($base.Caret -eq $base.TargetChar -and $base.TopVerse -gt 0 -and (Has-Heading 'Mazmur 119')) 'normal-mode baseline exact verse and visible reading anchor'

 if($ExpectLegacy){
  Assert-Mode ([string]::IsNullOrEmpty([BibleReadProbe]::Caption($h,[uint32]$ModeCommand))) 'legacy menu does not expose Mode Baca'
  Cmd $ModeCommand
  $old=Inspect-Context 105
  Assert-Mode ($old.ReaderWidth -eq $base.ReaderWidth -and (Visible-Control 1004) -and (Visible-Control 1005)) 'legacy command leaves the normal three-pane geometry unchanged'
 } else {
  Assert-Mode (([BibleReadProbe]::Caption($h,[uint32]$ModeCommand) -eq 'Mode Baca') -and (Visible-Control $ModeCommand)) 'native Tampilan menu and visible checkbox expose Mode Baca'
  Assert-Mode (!(Checked-Mode) -and ([BibleUi]::Send((Control $ModeCommand),0xf0,0,[IntPtr]::Zero)) -eq 0) 'menu and checkbox begin unchecked'
  Cmd $ModeCommand
  $wide=Inspect-Context 105
  Assert-Mode ((Checked-Mode) -and ([BibleUi]::Send((Control $ModeCommand),0xf0,0,[IntPtr]::Zero)) -eq 1) 'menu command checks both menu and checkbox'
  Assert-Mode (!(Visible-Control 1002) -and !(Visible-Control 1003) -and !(Visible-Control 1004) -and !(Visible-Control 1005)) 'reading mode hides only book/chapter group controls'
  Assert-Mode (!(Has-Heading 'Kitab') -and !(Has-Heading 'Pasal')) 'reading mode hides the two sidebar labels as well'
  Assert-Mode ((Visible-Control 1001) -and (Visible-Control 1006) -and (Visible-Control 1007) -and
                (Visible-Control 1009) -and (Visible-Control 1010) -and (Has-Heading 'Mazmur 119')) 'edition, chapter arrows, heading, and search remain visible'
  Assert-Mode ($wide.ReaderWidth -gt $base.ReaderWidth -and $wide.Left -lt $base.Left -and $wide.Right -eq $base.Right) 'reader grows leftward into freed columns without changing right edge'
  Assert-Mode ($wide.Caret -eq $wide.TargetChar -and $wide.TopVerse -eq $base.TopVerse) 'mode entry preserves exact verse caret and manual scroll anchor across reflow'
  "INFO normal width $($base.ReaderWidth) px -> Mode Baca $($wide.ReaderWidth) px; top verse $($base.TopVerse) -> $($wide.TopVerse)"

  Cmd $ModeCommand 0 (Control $ModeCommand)
  $restored=Inspect-Context 105
  Assert-Mode (!(Checked-Mode) -and ([BibleUi]::Send((Control $ModeCommand),0xf0,0,[IntPtr]::Zero)) -eq 0) 'checkbox notification unchecks both controls'
  Assert-Mode ((Visible-Control 1004) -and (Visible-Control 1005) -and $restored.ReaderWidth -eq $base.ReaderWidth) 'toggling off restores both sidebar panes and exact original width'
  Assert-Mode ((Has-Heading 'Kitab') -and (Has-Heading 'Pasal')) 'toggling off restores sidebar labels'
  Assert-Mode ($restored.Caret -eq $restored.TargetChar -and $restored.TopVerse -eq $base.TopVerse) 'mode exit preserves verse caret and visible reading anchor'

  Cmd $ModeCommand
  Switch-Edition 2
  $web=Inspect-Context 105
  Assert-Mode ((Text-Of 1017) -match 'WEB' -and (Has-Heading 'Mazmur 119') -and
               (Checked-Mode) -and !(Visible-Control 1004) -and $web.Caret -eq $web.TargetChar) 'switching AYT to WEB keeps reading mode, chapter and exact verse'
  Switch-Edition 1
  Assert-Mode ((Text-Of 1017) -match 'AGS' -and (Has-Heading 'Matius 1') -and
               (Checked-Mode) -and !(Visible-Control 1005)) 'WEB Old Testament to AGS falls back coherently without leaving reading mode'

  Find-Passage 'Mat 17:20-22'
  Assert-Mode ((Text-Of 1016) -match '17:20-22' -and (Has-Heading 'Matius 17') -and (Checked-Mode)) 'sparse AGS range stays navigable in reading mode'
  $raw=[BibleReadProbe]::Text((Control 1008))
  Assert-Mode ($raw -match '(?:^|[\r\n])20  ' -and $raw -match '(?:^|[\r\n])22  ' -and $raw -notmatch '(?:^|[\r\n])21  ') 'AGS missing interior verse stays absent; real neighboring verses remain'

  [void][BibleUi]::Send((Control 1010),0x14e,2,[IntPtr]::Zero)
  Cmd 1010 1 (Control 1010)
  Resize-Reader 695 420
  Find-Passage 'kata' 1014
  $result=Control 1015
  $count=[BibleUi]::Send($result,0x18b,0,[IntPtr]::Zero)
  if($count -ne 9){throw "Fixture chapter search expected nine results, got $count"}
  [void][BibleUi]::Send($result,0x186,4,[IntPtr]::Zero)
  $wideResult=[BibleReadProbe]::Bounds($result)
  Assert-Mode ((Visible-Control 1015) -and (Has-Heading 'Hasil pencarian') -and (Checked-Mode)) 'search results open normally within reading mode'
  Cmd $ModeCommand
  $narrowResult=[BibleReadProbe]::Bounds($result)
  $n2=[BibleUi]::Send($result,0x18b,0,[IntPtr]::Zero)
  $choice=[BibleUi]::Send($result,0x188,0,[IntPtr]::Zero)
  $scope=[BibleUi]::Send((Control 1010),0x147,0,[IntPtr]::Zero)
  Assert-Mode ((Visible-Control 1015) -and (Has-Heading 'Hasil pencarian') -and
              (Visible-Control 1004) -and $wideResult.Left -lt $narrowResult.Left) 'toggling off preserves results and restores narrower pane geometry'
  Assert-Mode ($n2 -eq $count -and $choice -eq 4 -and $scope -eq 2 -and (Text-Of 1009) -eq 'kata') 'toggle retains result count, row selection, search term, and chapter scope'
  Cmd $ModeCommand
  Cmd 1018 0 (Control 1018)
  Assert-Mode ((Visible-Control 1008) -and !(Visible-Control 1015) -and (Has-Heading 'Matius 17') -and (Checked-Mode)) 'closing results returns to same chapter without leaving reading mode'
  Cmd 1100 0 (Control 1100)
  Assert-Mode (!(Checked-Mode) -and (Visible-Control 1004) -and (Visible-Control 1005)) 'Kitab toolbar command reopens the sidebar instead of focusing a hidden list'

  Cmd $ModeCommand
  Close-Reader
  $saved=Get-Content -LiteralPath $ini -Raw
  Assert-Mode ($saved -match '(?m)^edition=AGS\r?$' -and $saved -match '(?m)^book=Matius\r?$' -and
               $saved -match '(?m)^chapter=17\r?$' -and $saved -match '(?m)^verse=20\r?$' -and
               $saved -match '(?m)^font=14\r?$') 'reading mode does not alter saved passage, selected source or zoom'
  Start-Reader
  Assert-Mode (!(Checked-Mode) -and (Visible-Control 1004) -and (Visible-Control 1005) -and
               (Text-Of 1017) -match 'AGS' -and (Has-Heading 'Matius 17')) 'restart defaults to 3 panes while restoring the actual reading location'
 }
 Close-Reader
} finally {
 if($p){if(!$p.HasExited){$p.Kill();$p.WaitForExit()};$p.Dispose()}
 if(Test-Path -LiteralPath $ini -PathType Leaf){Remove-Item -LiteralPath $ini}
 foreach($dir in @($settingsDir,$profile)){
  if((Test-Path -LiteralPath $dir -PathType Container) -and !(Get-ChildItem -LiteralPath $dir -Force)){Remove-Item -LiteralPath $dir}
 }
}
"{0}/{1} native reading-mode checks passed." -f ($checks-$failures),$checks
if($failures){exit 1}
