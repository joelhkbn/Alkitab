param([string]$Binary=(Join-Path (Join-Path $PSScriptRoot '..') 'build\Alkitab-Klasik.exe'), [switch]$CompactProbe, [ValidateRange(0,80)][int]$StressCycles=0, [int]$ReadingModeCommand=0)
$ErrorActionPreference='Stop'
Add-Type -Path "$PSScriptRoot\BibleUiProbe.cs"
Add-Type @'
using System;
using System.Runtime.InteropServices;
public static class BibleGeom {
 [StructLayout(LayoutKind.Sequential)] public struct Rect {public int l,t,r,b;public int W{get{return r-l;}} public int H{get{return b-t;}}}
 [DllImport("user32.dll")] public static extern uint GetGuiResources(IntPtr process,uint flag);
 [DllImport("user32.dll")] public static extern IntPtr GetNextDlgTabItem(IntPtr dialog,IntPtr current,bool backward);
 [DllImport("user32.dll")] static extern IntPtr SetThreadDpiAwarenessContext(IntPtr x);
 [DllImport("user32.dll")] public static extern uint GetDpiForWindow(IntPtr h);
 [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr h,out Rect r);
 [DllImport("user32.dll")] public static extern bool GetClientRect(IntPtr h,out Rect r);
 [DllImport("user32.dll",EntryPoint="GetWindowLongPtrW")] static extern IntPtr Style(IntPtr h,int index);
 public static bool LocalVisible(IntPtr h){return (Style(h,-16).ToInt64()&0x10000000L)!=0;}
 [StructLayout(LayoutKind.Sequential)] struct GuiInfo {public uint size,flags;public IntPtr active,focus,capture,menuOwner,moveSize,caret;public Rect caretRect;}
 [DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr h,out uint pid);
 [DllImport("user32.dll")] static extern bool GetGUIThreadInfo(uint tid,ref GuiInfo gi);
 public static IntPtr Focus(IntPtr root) {
  uint pid; uint tid=GetWindowThreadProcessId(root,out pid);
  GuiInfo gi=new GuiInfo();gi.size=(uint)Marshal.SizeOf(typeof(GuiInfo));
  return GetGUIThreadInfo(tid,ref gi)?gi.focus:IntPtr.Zero;
 }
 [StructLayout(LayoutKind.Sequential)] struct SI {public int x,y;}
 [DllImport("user32.dll")] static extern IntPtr GetDC(IntPtr h);
 [DllImport("user32.dll")] static extern int ReleaseDC(IntPtr h,IntPtr dc);
 [DllImport("user32.dll")] static extern int GetSystemMetricsForDpi(int metric,uint dpi);
 [DllImport("user32.dll",EntryPoint="SendMessageTimeoutW")] static extern IntPtr SendW(IntPtr h,uint m,IntPtr wp,IntPtr lp,uint flags,uint time,out IntPtr output);
 [DllImport("gdi32.dll")] static extern IntPtr SelectObject(IntPtr dc,IntPtr font);
 [DllImport("gdi32.dll")] static extern bool DeleteObject(IntPtr p);
 [DllImport("gdi32.dll",CharSet=CharSet.Unicode)] static extern IntPtr CreateFontW(int height,int width,int escapement,int orientation,int weight,uint italic,uint underline,uint strike,uint charset,uint outPrecision,uint clipPrecision,uint quality,uint pitch,string face);
 [DllImport("gdi32.dll",CharSet=CharSet.Unicode)] static extern bool GetTextExtentPoint32W(IntPtr dc,string text,int length,out SI size);
 public static bool TabStop(IntPtr h){return (Style(h,-16).ToInt64()&0x10000L)!=0;}
 public static int ComboArrow(uint dpi){return GetSystemMetricsForDpi(2,dpi);}
 public static int TextWidth(IntPtr h,string s,uint dpi){
  // GDI objects are process-local. Match the app's UI font rather than selecting the foreign HFONT.
  IntPtr font=CreateFontW(-(int)((9*dpi+36)/72),0,0,0,400,0,0,0,1,0,0,5,0,"Segoe UI");
  IntPtr dc=GetDC(h);
  if(dc==IntPtr.Zero || font==IntPtr.Zero){if(font!=IntPtr.Zero)DeleteObject(font);if(dc!=IntPtr.Zero)ReleaseDC(h,dc);return -1;}
  IntPtr prev=SelectObject(dc,font);
  try {SI sz;return prev!=IntPtr.Zero&&prev!=new IntPtr(-1)&&GetTextExtentPoint32W(dc,s,s.Length,out sz)?sz.x:-1;}
  finally {if(prev!=IntPtr.Zero&&prev!=new IntPtr(-1))SelectObject(dc,prev);DeleteObject(font);ReleaseDC(h,dc);}
 }
 [StructLayout(LayoutKind.Sequential)] struct MonitorInfo {public int size; public Rect monitor,work; public uint flags;}
 [DllImport("user32.dll")] static extern IntPtr MonitorFromWindow(IntPtr w,uint flag);
 [DllImport("user32.dll",CharSet=CharSet.Unicode)] static extern bool GetMonitorInfoW(IntPtr m,ref MonitorInfo i);
 [DllImport("dwmapi.dll")] static extern int DwmGetWindowAttribute(IntPtr w,int attribute,out Rect rect,int bytes);
 public static Rect ActiveWorkArea(IntPtr h) {
  MonitorInfo i=new MonitorInfo();i.size=Marshal.SizeOf(typeof(MonitorInfo));
  if(!GetMonitorInfoW(MonitorFromWindow(h,2),ref i))throw new Exception("GetMonitorInfoW failed");
  return i.work;
 }
 public static bool VisualBounds(IntPtr h,out Rect r){return DwmGetWindowAttribute(h,9,out r,Marshal.SizeOf(typeof(Rect)))==0 && r.W>0 && r.H>0;}
 [DllImport("user32.dll")] static extern int MapWindowPoints(IntPtr from,IntPtr to,ref Rect r,int count);
 [DllImport("user32.dll")] static extern bool SetWindowPos(IntPtr h,IntPtr z,int x,int y,int w,int th,uint flags);
 public static void Aware(){SetThreadDpiAwarenessContext((IntPtr)(-4));}
 public static bool Size(IntPtr h,int w,int th){return SetWindowPos(h,IntPtr.Zero,0,0,w,th,0x16);}
 public static Rect Bounds(IntPtr h,IntPtr child){Rect r;GetWindowRect(child,out r);MapWindowPoints(IntPtr.Zero,h,ref r,2);return r;}
}
'@
[BibleGeom]::Aware()
$path=(Resolve-Path -LiteralPath $Binary).Path
$testHome=Join-Path ([IO.Path]::GetTempPath()) ('bible-geometry-'+[Guid]::NewGuid().ToString('N'))
$si=[Diagnostics.ProcessStartInfo]::new($path)
$si.UseShellExecute=$false
$si.EnvironmentVariables['LOCALAPPDATA']=$testHome
$si.WindowStyle=[Diagnostics.ProcessWindowStyle]::Hidden; $si.Arguments='--no-guide'
$p=[Diagnostics.Process]::Start($si)
$failed=$false
try {
 $h=[IntPtr]::Zero
 for($i=0;$i -lt 45;$i++){
  Start-Sleep -Milliseconds 130
  $known=@([BibleUi]::Top([uint32]$p.Id)|Where-Object {([BibleUi]::Kind($_) -eq 'AlkitabKlasikReader') -and (([BibleUi]::Kids($_)).Count -gt 8)})
  if($known.Count){$h=$known[0];break}
 }
 if(!$h){throw 'Class HWND not found'}
 $ctl=@{}
 foreach($child in [BibleUi]::Kids($h)){$id=[BibleUi]::GetDlgCtrlID($child);if($id -ge 1000){$ctl[$id]=$child}}
 $dpi=[BibleGeom]::GetDpiForWindow($h)
 $labels=@{1006='Pasal sebelumnya';1007='Pasal berikutnya';1011='Cari';1012='Hasil sebelumnya';1013='Hasil berikutnya';1014='Cari Semua';1018='Tutup';1019='Buka ayat';1100='Kitab';1101='Cari';1102='Salin';1103='Penanda';1104='Riwayat';1105='A-';1106='A+';1107='Kartu Ayat'}
 foreach($id in $labels.Keys){
  $caption=[BibleUi]::Text($ctl[$id]).Replace([char]0x2212,[char]'-')
  if($caption -cne $labels[$id] -or ![BibleGeom]::TabStop($ctl[$id])){
   "FAIL button $id has caption '$caption' or missing tab stop";$failed=$true
  }
 }
 foreach($id in (1001,1004,1005,1008,1009,1010,1015)){
  if(![BibleGeom]::TabStop($ctl[$id])){"FAIL no keyboard tab stop: $id";$failed=$true}
 }
 "Window DPI: $dpi"
 if(![BibleGeom]::TabStop($ctl[1002]) -and ![BibleGeom]::TabStop($ctl[1003])){"FAIL no tab stop for testament radio group";$failed=$true}
 foreach($action in @(@(1100,1004),@(1101,1009))){
  [void][BibleUi]::Send($h,0x111,$action[0],$ctl[$action[0]])
  $focus=[BibleGeom]::Focus($h)
  if($focus -eq $ctl[$action[1]]){"PASS focus jumps from $($action[0]) to $($action[1])"}
  elseif($focus -eq [IntPtr]::Zero){'SKIP no GUI focus on hidden test process'}
  else{"FAIL keyboard focus from $($action[0]) is on $([BibleUi]::GetDlgCtrlID($focus)), expected $($action[1])";$failed=$true}
 }
 $dimensions=@(@(0,0),@([int](695*$dpi/96),[int](420*$dpi/96)),@(1280,720),@(900,540),@(1080,690))
 if($CompactProbe){
  # Force same-DPI outer sizes; this exercises compact layout branches, not physical 200% DPI.
  $dimensions+=@(@([int](560*$dpi/96),[int](420*$dpi/96)),@([int](500*$dpi/96),[int](420*$dpi/96)))
 }
 foreach($pair in $dimensions){
  if($pair[0] -gt 0){
   if(![BibleGeom]::Size($h,$pair[0],$pair[1])){throw 'Resize failed'}
   Start-Sleep -Milliseconds 150
  }
  $outer=[BibleGeom+Rect]::new();$c=[BibleGeom+Rect]::new()
  [void][BibleGeom]::GetWindowRect($h,[ref]$outer)
  [void][BibleGeom]::GetClientRect($h,[ref]$c)
  $r=@{}
  foreach($id in @(1004,1005,1008,1009,1010,1016,1017)+(1100..1107)){
   if(!$ctl.ContainsKey($id)){throw "Missing control $id"}
   $r[$id]=[BibleGeom]::Bounds($h,$ctl[$id])
  }
  $f=@()
  if($pair[0] -eq 0){
   $work=[BibleGeom]::ActiveWorkArea($h)
   $visual=[BibleGeom+Rect]::new()
   $precise=[BibleGeom]::VisualBounds($h,[ref]$visual)
   if(!$precise){$visual=$outer} # DWM omits the shell's invisible move/resize border.
   $tolerance=if($precise){2}else{[Math]::Round(8*$dpi/96)+2}
   "Startup work area $($work.W)x$($work.H), window bounds $($visual.l),$($visual.t) to $($visual.r),$($visual.b)"
   if($visual.l -lt ($work.l-$tolerance) -or $visual.t -lt ($work.t-$tolerance) -or
      $visual.r -gt ($work.r+$tolerance) -or $visual.b -gt ($work.b+$tolerance)){
    $f+='initial window extends outside nearest monitor work area'
   }
  }
  if($r[1004].r -gt $r[1005].l -or $r[1005].r -gt $r[1008].l){$f+='pane overlap'}
  $wrapped=$r[1009].b -le $r[1010].t
  if($r[1009].W -lt 72*$dpi/96 -or (!$wrapped -and $r[1009].r -gt $r[1010].l)){$f+='search too narrow or overlaps'}
  if($CompactProbe -and $pair[0] -gt 0 -and $pair[0] -lt 570*$dpi/96){
   if($c.W -ge 570*$dpi/96){
    $expect=[Math]::Min([int][Math]::Floor(695*$dpi/96+0.5),[BibleGeom]::ActiveWorkArea($h).W)
    if($outer.W -ne $expect){$f+="minimum track clamp differs: $($outer.W) vs $expect"}
    else{"PASS native minimum clamps width to $expect; compact branch not reached on this monitor"}
   }
   elseif(!$wrapped){$f+='search did not wrap in compact layout'}
   else{"PASS compact find row wraps below input"}
  }
  if($r[1008].r -gt $c.W -or $r[1008].b -gt $r[1009].t -or $r[1008].W -lt 260*$dpi/96 -or $r[1008].H -lt 140*$dpi/96){$f+='reader bounds or too small'}
  if($r[1016].r -gt $r[1017].l -or $r[1017].r -gt $c.W){$f+='status overlap'}
  foreach($id in 1100..1107){if($r[$id].l -lt 0 -or $r[$id].r -gt $c.W){$f+="toolbar $id offscreen"}}
  if($pair[0] -eq $dimensions[1][0] -or $pair[0] -eq 1080 -or ($CompactProbe -and $pair[0] -gt 0 -and $pair[0] -lt 570*$dpi/96)){
   [BibleUi]::SetText($ctl[1009],'kasih')
   [void][BibleUi]::Send($h,0x111,1014,$ctl[1014])
   $list=[BibleGeom]::Bounds($h,$ctl[1015]);$open=[BibleGeom]::Bounds($h,$ctl[1019]);$close=[BibleGeom]::Bounds($h,$ctl[1018])
   if(![BibleGeom]::LocalVisible($ctl[1015]) -or [BibleGeom]::LocalVisible($ctl[1008])){$f+='result mode visibility'}
   if($list.b -gt $open.t -or $open.r -gt $close.l -or $close.b -gt $r[1009].t){$f+='result list or buttons overlap'}
   [void][BibleUi]::Send($h,0x111,1018,$ctl[1018])
   if([BibleGeom]::LocalVisible($ctl[1015]) -or ![BibleGeom]::LocalVisible($ctl[1008])){$f+='reader mode visibility not restored'}
  }
  if($pair[0] -eq $dimensions[1][0]){
   $edition=$ctl[1001];$bounds=[BibleGeom]::Bounds($h,$edition)
   $sel=[BibleUi]::Send($edition,0x147,0,[IntPtr]::Zero)
   $items=[BibleUi]::Send($edition,0x146,0,[IntPtr]::Zero)
   if($items -lt 2){throw 'Edition fixture must include AYT and AGS'}
   $max=[Math]::Round($bounds.W - [BibleGeom]::ComboArrow($dpi) - 8*$dpi/96)
   for($i=0;$i -lt $items;$i++){
    [void][BibleUi]::Send($edition,0x14e,$i,[IntPtr]::Zero)
    $name=[BibleUi]::Text($edition)
    $px=[BibleGeom]::TextWidth($edition,$name,$dpi)
    if(!$name -or $px -lt 1){$f+="cannot measure edition $i"}
    elseif($px -gt $max){$f+="edition caption '$name' exceeds $max px"}
    "Edition $name ($px / $max px)"
   }
   [void][BibleUi]::Send($edition,0x14e,$sel,[IntPtr]::Zero)
  }
  if($f.Count){$failed=$true}
  "requested $($pair[0])x$($pair[1]), actual $($outer.W)x$($outer.H), client $($c.W)x$($c.H), reader $($r[1008].W)x$($r[1008].H), search $($r[1009].W)px: $(if($f.Count){$f -join '; '}else{'PASS'})"
 }
 if($ReadingModeCommand){
  function TabIds(){
   $cursor=[IntPtr]::Zero;$visited=@{}
   for($i=0;$i -lt 120;$i++){
    $cursor=[BibleGeom]::GetNextDlgTabItem($h,$cursor,$false)
    if($cursor -eq [IntPtr]::Zero -or $visited.ContainsKey($cursor)){break}
    $visited[$cursor]=$true
    [BibleUi]::GetDlgCtrlID($cursor)
   }
  }
  foreach($size in @(@(1080,690),@([int](695*$dpi/96),[int](420*$dpi/96)))){
   if(![BibleGeom]::Size($h,$size[0],$size[1])){throw 'Mode Baca sizing failed'}
   $original=[BibleGeom]::Bounds($h,$ctl[1008])
   $tabBefore=@(TabIds)
   [void][BibleUi]::Send($h,0x111,$ReadingModeCommand,[IntPtr]::Zero)
   $focusBounds=[BibleGeom]::Bounds($h,$ctl[1008])
   $tabMode=@(TabIds)
   if(!$tabBefore.Count -or !$tabMode.Count){throw 'Win32 dialog tab chain empty; keyboard test not verifiable'}
   $occluded=@(1004,1005,1009,1010) | Where-Object {-not [BibleGeom]::LocalVisible($ctl[$_])}
   foreach($id in $occluded){
    if($tabMode -contains $id){"FAIL reading-mode hidden control $id in tab chain";$failed=$true}
   }
   if(!$occluded.Count -or $focusBounds.W -le $original.W -or $focusBounds.H -le 0){
    "FAIL Mode Baca did not add room for reading";$failed=$true
   }
   if($tabMode -notcontains 1008){"FAIL reader is unreachable by tab in Mode Baca";$failed=$true}
   [void][BibleUi]::Send($h,0x111,$ReadingModeCommand,[IntPtr]::Zero)
   $restored=[BibleGeom]::Bounds($h,$ctl[1008]);$tabAfter=@(TabIds)
   if($restored.W -ne $original.W -or $restored.H -ne $original.H -or (($tabAfter -join ',') -ne ($tabBefore -join ','))){
    "FAIL reader bounds or tab order not restored";$failed=$true
   }
   "Mode Baca $($size[0])x$($size[1]): reader $($original.W)x$($original.H) -> $($focusBounds.W)x$($focusBounds.H); hidden ids $($occluded -join ',') out of tab chain; normal tab order restored"
  }
 }
 if($StressCycles){
  function ResizeSearchLoop([int]$round){
   $wh=if(($round%2) -eq 0){@(795,465)}else{@(1080,690)}
   if(![BibleGeom]::Size($h,$wh[0],$wh[1])){throw 'Resource stress SetWindowPos failed'}
   [BibleUi]::SetText($ctl[1009],'terang')
   [void][BibleUi]::Send($h,0x111,1014,$ctl[1014])
   if(![BibleGeom]::LocalVisible($ctl[1015])){throw 'Resource stress failed to open result view'}
   [void][BibleUi]::Send($h,0x111,1018,$ctl[1018])
   if([BibleGeom]::LocalVisible($ctl[1015])){throw 'Resource stress failed to close result view'}
  }
  foreach($round in 1..4){ResizeSearchLoop $round} # Prime native control caches before measurement.
  $baselineGdi=[BibleGeom]::GetGuiResources($p.Handle,0)
  $baselineUser=[BibleGeom]::GetGuiResources($p.Handle,1)
  if(!$baselineGdi -or !$baselineUser){throw 'GetGuiResources could not measure live Win32 process'}
  $gdiTrace=[Collections.Generic.List[uint32]]::new()
  $userTrace=[Collections.Generic.List[uint32]]::new()
  foreach($round in 1..$StressCycles){
   ResizeSearchLoop $round
   $gdiTrace.Add([BibleGeom]::GetGuiResources($p.Handle,0))
   $userTrace.Add([BibleGeom]::GetGuiResources($p.Handle,1))
  }
  Start-Sleep -Milliseconds 150
  $endGdi=[BibleGeom]::GetGuiResources($p.Handle,0)
  $endUser=[BibleGeom]::GetGuiResources($p.Handle,1)
  "Native resource stress: $StressCycles resize + show/hide cycles with 4-cycle warmup"
  "GDI start $baselineGdi, peak $(($gdiTrace | Measure-Object -Maximum).Maximum), end $endGdi"
  "USER start $baselineUser, peak $(($userTrace | Measure-Object -Maximum).Maximum), end $endUser"
  if($endGdi -gt ($baselineGdi+2) -or $endUser -gt ($baselineUser+2)){'FAIL possible persistent handle growth';$failed=$true}
  else{'PASS no persistent GDI/USER growth detected after warmup'}
 }
}finally{
 if(!$p.HasExited){$p.Kill();$p.WaitForExit()}
 $p.Dispose()
 $ini=Join-Path $testHome 'AlkitabKlasik\settings.ini'
 if(Test-Path -LiteralPath $ini){Remove-Item -LiteralPath $ini}
 foreach($folder in @((Join-Path $testHome 'AlkitabKlasik'),$testHome)){
  if((Test-Path -LiteralPath $folder) -and !(Get-ChildItem -LiteralPath $folder -Force)){Remove-Item -LiteralPath $folder}
 }
}
if($failed){exit 1}