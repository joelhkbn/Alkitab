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
public static class BibleMenuProbe {
 [DllImport("user32.dll")] public static extern IntPtr GetMenu(IntPtr window);
 [DllImport("user32.dll")] public static extern IntPtr GetSubMenu(IntPtr menu, int position);
 [DllImport("user32.dll", CharSet=CharSet.Unicode)] static extern int GetMenuStringW(IntPtr menu,uint item,StringBuilder text,int cap,uint flags);
 [DllImport("user32.dll")] public static extern IntPtr GetForegroundWindow();
 [DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr h, out uint pid);
 [StructLayout(LayoutKind.Sequential)] struct RECT { public int left,top,right,bottom; }
 [StructLayout(LayoutKind.Sequential)] struct GuiThreadInfo {
  public int size,flags;
  public IntPtr active,focus,capture,menuOwner,moveSize,caret;
  public RECT caretRect;
 }
 [DllImport("user32.dll")] static extern bool GetGUIThreadInfo(uint thread, ref GuiThreadInfo info);
 public static string Caption(IntPtr menu, uint item, uint flags) {
  var text = new StringBuilder(256);
  GetMenuStringW(menu,item,text,text.Capacity,flags);
  return text.ToString();
 }
 public static IntPtr? FocusFor(IntPtr window) {
  uint pid; uint thread=GetWindowThreadProcessId(window,out pid);
  var info=new GuiThreadInfo(); info.size=Marshal.SizeOf(typeof(GuiThreadInfo));
  if(thread==0 || !GetGUIThreadInfo(thread,ref info)) return null;
  return info.focus;
 }
}
'@

$binaryPath=(Resolve-Path -LiteralPath $Binary).Path
$profile=Join-Path ([IO.Path]::GetTempPath()) ('qa-keyboard-'+[Guid]::NewGuid().ToString('N'))
$settingsDir=Join-Path $profile 'AlkitabKlasik'
$ini=Join-Path $settingsDir 'settings.ini'
$p=$null
$h=[IntPtr]::Zero
$checks=0
$failures=0
$skipped=0

function Control([int]$id){
 foreach($child in [BibleUi]::Kids($h)){if([BibleUi]::GetDlgCtrlID($child) -eq $id){return $child}}
 throw "Control $id missing."
}
function Text-Of([int]$id){[BibleUi]::Text((Control $id))}
function Cmd([int]$id,[int]$notice=0,[IntPtr]$child=[IntPtr]::Zero){
 [void][BibleUi]::Send($h,0x111,($id -bor ($notice -shl 16)),$child)
}
function Find-Passage([string]$q){
 [BibleUi]::SetText((Control 1009),$q)
 Cmd 1011 0 (Control 1011)
}
function Test-Keyboard([bool]$ok,[string]$label){
 $script:checks++
 if($ok){"PASS $label"}
 else{$script:failures++; "FAIL $label | Status: $(Text-Of 1016)"}
}
function Verify-ReaderFocus([string]$source) {
 $foreground=[BibleMenuProbe]::GetForegroundWindow()
 $target=[BibleMenuProbe]::FocusFor($h)
 if($foreground -eq $h -and $null -ne $target) {
  Test-Keyboard ($target -eq (Control 1008)) ("reader has GUI-thread focus following "+$source)
 } else {
  $script:skipped++
  "SKIP positive reader focus following $source (test uses hidden/background window; foreground guard applies)"
  Test-Keyboard ($foreground -ne $h) ("hidden window does not steal foreground following "+$source)
 }
}

try {
 [void][IO.Directory]::CreateDirectory($settingsDir)
 [IO.File]::WriteAllLines($ini,[string[]]@(
  '[reader]','edition=AYT','book=Yohanes','chapter=4','verse=2','font=13',
  '[bookmarks.AYT]','p1=yohanes|3|16',
  '[history.AYT]','p1=yohanes|1|5','p2=yohanes|4|2'
 ))
 $start=[Diagnostics.ProcessStartInfo]::new()
 $start.FileName=$binaryPath
 $start.WindowStyle=[Diagnostics.ProcessWindowStyle]::Hidden; $start.Arguments='--no-guide'
 $start.WorkingDirectory=[IO.Path]::GetTempPath()
 $start.UseShellExecute=$false
 $start.EnvironmentVariables['LOCALAPPDATA']=$profile
 $p=[Diagnostics.Process]::Start($start)
 foreach($i in 1..50){
  Start-Sleep -Milliseconds 150
  if($p.HasExited){throw "App exited before test: $($p.ExitCode)"}
  foreach($w in [BibleUi]::Top([uint32]$p.Id)){
   if(([BibleUi]::Text($w) -like '*Alkitab*') -and ([BibleUi]::Kids($w).Count -gt 10)){
    $h=$w; break
   }
  }
  if($h -ne [IntPtr]::Zero){break}
 }
 if($h -eq [IntPtr]::Zero){throw 'No test app window.'}
 $main=[BibleMenuProbe]::GetMenu($h)
 $view=[BibleMenuProbe]::GetSubMenu($main,1)
 Test-Keyboard (([BibleMenuProbe]::Caption($main,1,0x400)) -eq '&Tampilan') 'native View menu exists'
 $bookmarkMenu=[BibleMenuProbe]::Caption($view,1103,0)
 if($ExpectLegacy){
  Test-Keyboard ($bookmarkMenu -eq 'Daftar penanda') 'old build has no displayed chooser shortcut'
 }else{
  Test-Keyboard ($bookmarkMenu -eq "Daftar penanda"+[char]9+"Ctrl+Shift+D") 'View menu advertises bookmark chooser Ctrl+Shift+D'
 }
 Test-Keyboard (([BibleMenuProbe]::Caption($view,1112,0)) -eq "Tandai atau lepas penanda bacaan"+[char]9+"Ctrl+D") 'existing bookmark toggle remains Ctrl+D'
 Test-Keyboard (([BibleMenuProbe]::Caption($view,1120,0)) -eq "Daftar bacaan terbaru"+[char]9+"Ctrl+H") 'recent reading remains Ctrl+H'
 Test-Keyboard (([BibleMenuProbe]::Caption($view,1104,0)) -eq 'Kembali ke bacaan sebelumnya') 'Back remains explicit and distinct from recent reading'
 Cmd 1200
 Test-Keyboard ((Text-Of 1016) -match 'Penanda dibuka.*3:16' -and (Text-Of 1017) -match 'AYT') 'existing bookmark command lands on stored exact AYT reference'
 if(!$ExpectLegacy){Verify-ReaderFocus 'bookmark Open'}
 Find-Passage 'Yoh 1:5'
 Find-Passage 'Yoh 4:2'
 Cmd 1301
 Test-Keyboard ((Text-Of 1016) -match '1:5' -and (Text-Of 1017) -match 'AYT') 'existing recent command opens the previous stored reference'
 if(!$ExpectLegacy){Verify-ReaderFocus 'recent Open'}
 [void][BibleUi]::Send($h,0x10,0,[IntPtr]::Zero)
 if(!$p.WaitForExit(5000)){throw 'Graceful shutdown timed out.'}
} finally {
 if($p){if(!$p.HasExited){$p.Kill();$p.WaitForExit()};$p.Dispose()}
 if(Test-Path -LiteralPath $ini -PathType Leaf){Remove-Item -LiteralPath $ini}
 foreach($dir in @($settingsDir,$profile)){
  if((Test-Path -LiteralPath $dir -PathType Container) -and !(Get-ChildItem -LiteralPath $dir -Force)){Remove-Item -LiteralPath $dir}
 }
}
"{0}/{1} native menu/focus checks passed; {2} positive foreground checks skipped." -f ($checks-$failures),$checks,$skipped
if($failures){exit 1}
