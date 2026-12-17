param([string]$Binary=(Join-Path $PSScriptRoot '..\build\Alkitab-Klasik.exe'), [switch]$ExpectLegacy)
$ErrorActionPreference='Stop'
Add-Type -TypeDefinition @'
using System;
using System.Collections.Generic;
using System.ComponentModel;
using System.Diagnostics;
using System.Runtime.InteropServices;
using System.Text;
using System.Threading;

public sealed class BibleClearDesktop : IDisposable {
 [StructLayout(LayoutKind.Sequential,CharSet=CharSet.Unicode)]
 struct Startup {
  public uint size;
  public string reserved,desktop,title;
  public uint x,y,cx,cy,xChars,yChars,fill,flags;
  public ushort show,reserved2;
  public IntPtr reservedPtr,input,output,error;
 }
 [StructLayout(LayoutKind.Sequential)]
 struct ProcessInfo { public IntPtr process,thread; public uint pid,tid; }
 public delegate bool Enumerate(IntPtr w,IntPtr state);
 [DllImport("user32.dll",CharSet=CharSet.Unicode,SetLastError=true)]
 static extern IntPtr CreateDesktopW(string name,IntPtr device,IntPtr mode,uint flags,uint access,IntPtr sa);
 [DllImport("user32.dll",SetLastError=true)] static extern bool SetThreadDesktop(IntPtr d);
 [DllImport("user32.dll",SetLastError=true)] static extern bool CloseDesktop(IntPtr d);
 [DllImport("user32.dll",CharSet=CharSet.Unicode,SetLastError=true)] static extern IntPtr CreateWindowStationW(string name,uint flags,uint access,IntPtr sa);
 [DllImport("user32.dll",SetLastError=true)] static extern IntPtr GetProcessWindowStation();
 [DllImport("user32.dll",SetLastError=true)] static extern bool SetProcessWindowStation(IntPtr s);
 [DllImport("user32.dll",SetLastError=true)] static extern bool CloseWindowStation(IntPtr s);
 [DllImport("user32.dll",SetLastError=true)] static extern bool EnumDesktopWindows(IntPtr d,Enumerate fn,IntPtr l);
 [DllImport("user32.dll")] static extern bool EnumChildWindows(IntPtr p,Enumerate fn,IntPtr l);
 [DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr hwnd,out uint pid);
 [DllImport("user32.dll",CharSet=CharSet.Unicode)] static extern int GetClassNameW(IntPtr w,StringBuilder b,int n);
 [DllImport("user32.dll")] static extern int GetDlgCtrlID(IntPtr hwnd);
 [DllImport("user32.dll",EntryPoint="SendMessageTimeoutW",CharSet=CharSet.Unicode)]
 static extern IntPtr SendText(IntPtr w,uint m,IntPtr a,StringBuilder b,uint f,uint t,out IntPtr result);
 [DllImport("user32.dll",EntryPoint="SendMessageTimeoutW",SetLastError=true)]
 static extern IntPtr SendValue(IntPtr w,uint m,IntPtr a,IntPtr b,uint f,uint t,out IntPtr result);
 [DllImport("user32.dll",SetLastError=true)] static extern bool PostMessageW(IntPtr w,uint m,IntPtr a,IntPtr b);
 [DllImport("kernel32.dll",CharSet=CharSet.Unicode,SetLastError=true)]
 static extern bool CreateProcessW(string app,StringBuilder argv,IntPtr pa,IntPtr ta,bool inherit,uint flags,IntPtr env,string cwd,ref Startup startup,out ProcessInfo process);
 [DllImport("kernel32.dll")] static extern bool CloseHandle(IntPtr handle);
 private IntPtr desktop;
 private string desktopName;
 private string desktopSpec;
 private IntPtr station,oldStation;

 public BibleClearDesktop() {
  desktopName="Ecun-Alkitab-QA-"+Guid.NewGuid().ToString("N");
  desktopSpec=desktopName;
  desktop=CreateDesktopW(desktopName,IntPtr.Zero,IntPtr.Zero,0,0xc7,IntPtr.Zero);
  if(desktop!=IntPtr.Zero) return;
  int oldError=Marshal.GetLastWin32Error();
  // The runner may lack desktop-creation rights in its inherited station. A newly
  // created station is noninteractive; only this process is attached to it.
  string stationName="Ecun-Alkitab-Station-"+Guid.NewGuid().ToString("N");
  oldStation=GetProcessWindowStation();
  station=CreateWindowStationW(stationName,0,0x11b,IntPtr.Zero);
  if(station==IntPtr.Zero) throw new Win32Exception(Marshal.GetLastWin32Error(),"Creating noninteractive test station (initial desktop error "+oldError+")");
  if(!SetProcessWindowStation(station)) {
   int error=Marshal.GetLastWin32Error(); CloseWindowStation(station); station=IntPtr.Zero;
   throw new Win32Exception(error,"Attaching test process to noninteractive station");
  }
  desktopSpec=stationName+"\\"+desktopName;
  desktop=CreateDesktopW(desktopName,IntPtr.Zero,IntPtr.Zero,0,0xc7,IntPtr.Zero);
  if(desktop==IntPtr.Zero) {
   int error=Marshal.GetLastWin32Error(); Dispose();
   throw new Win32Exception(error,"Creating test desktop in noninteractive station");
  }
 }
 public void Dispose() {
  if(desktop!=IntPtr.Zero){CloseDesktop(desktop);desktop=IntPtr.Zero;}
  if(station!=IntPtr.Zero){SetProcessWindowStation(oldStation);CloseWindowStation(station);station=IntPtr.Zero;}
 }
 private T Within<T>(Func<T> action) {
  T result=default(T); Exception failure=null;
  var worker=new Thread(() => {
   try{
    if(!SetThreadDesktop(desktop)) throw new Win32Exception(Marshal.GetLastWin32Error(),"Attaching worker to isolated desktop");
    result=action();
   } catch(Exception e){failure=e;}
  });
  worker.IsBackground=true;
  worker.Start();
  if(!worker.Join(7000)) throw new TimeoutException("Isolated desktop worker timed out");
  if(failure!=null) throw new InvalidOperationException("Isolated desktop operation failed",failure);
  return result;
 }
 public Process Launch(string exe,string profile) {
  string sys=Environment.GetEnvironmentVariable("SystemRoot");
  string temp=System.IO.Path.GetTempPath();
  string env="LOCALAPPDATA="+profile+"\0SystemRoot="+sys+"\0TEMP="+temp+"\0TMP="+temp+"\0WINDIR="+sys+"\0\0";
  IntPtr memory=Marshal.StringToHGlobalUni(env);
  try {
   var info=new Startup(); info.size=(uint)Marshal.SizeOf(typeof(Startup));
   info.desktop=desktopSpec; info.flags=1; info.show=5;
   ProcessInfo result;
   if(!CreateProcessW(exe,new StringBuilder("\""+exe+"\" --no-guide"),IntPtr.Zero,IntPtr.Zero,false,0x400,memory,temp,ref info,out result))
    throw new Win32Exception(Marshal.GetLastWin32Error(),"Launching alkitab on isolated desktop");
   try {return Process.GetProcessById((int)result.pid);}
   finally {CloseHandle(result.thread);CloseHandle(result.process);}
  } finally { Marshal.FreeHGlobal(memory); }
 }
 public IntPtr[] Windows(int pid) {
  return Within(() => {
   var list=new List<IntPtr>();
   EnumDesktopWindows(desktop,(w,l)=>{uint found;GetWindowThreadProcessId(w,out found);if(found==(uint)pid)list.Add(w);return true;},IntPtr.Zero);
   return list.ToArray();
  });
 }
 public IntPtr[] Children(IntPtr w) {
  return Within(() => {
   var list=new List<IntPtr>();
   EnumChildWindows(w,(c,l)=>{list.Add(c);return true;},IntPtr.Zero);
   return list.ToArray();
  });
 }
 public IntPtr Child(IntPtr w,int id) {
  return Within(() => {
   IntPtr found=IntPtr.Zero;
   EnumChildWindows(w,(c,l)=>{if(GetDlgCtrlID(c)==id){found=c;return false;}return true;},IntPtr.Zero);
   return found;
  });
 }
 public string Kind(IntPtr w) {return Within(() => {var b=new StringBuilder(80);GetClassNameW(w,b,b.Capacity);return b.ToString();});}
 public string Text(IntPtr w) {
  return Within(() => {var b=new StringBuilder(2048);IntPtr r;SendText(w,0xd,(IntPtr)b.Capacity,b,2,2000,out r);return b.ToString();});
 }
 public void WriteText(IntPtr w,string s) {
  Within(() => {IntPtr r;if(SendText(w,0xc,IntPtr.Zero,new StringBuilder(s),2,2000,out r)==IntPtr.Zero)throw new Exception("Set text timeout");return 0;});
 }
 public int Send(IntPtr w,uint m,int wp,IntPtr lp) {
  return Within(() => {IntPtr r;if(SendValue(w,m,(IntPtr)wp,lp,2,2500,out r)==IntPtr.Zero)
   throw new Win32Exception(Marshal.GetLastWin32Error(),"Send control message failed");return unchecked((int)r.ToInt64());});
 }
 public void Post(IntPtr w,uint m,int wp,IntPtr lp) {
  Within(() => {if(!PostMessageW(w,m,(IntPtr)wp,lp))throw new Win32Exception(Marshal.GetLastWin32Error(),"Post control message failed");return 0;});
 }
}
'@

$binaryPath=(Resolve-Path -LiteralPath $Binary).Path
$profile=Join-Path ([IO.Path]::GetTempPath()) ('qa-clear-history-'+[Guid]::NewGuid().ToString('N'))
$settingsDir=Join-Path $profile 'AlkitabKlasik'
$ini=Join-Path $settingsDir 'settings.ini'
$checks=0
$failures=0
$instances=[Collections.Generic.List[Diagnostics.Process]]::new()
$desktop=[BibleClearDesktop]::new()

function Window-Of([Diagnostics.Process]$p){
 foreach($n in 1..50){
  if($p.HasExited){throw "App exited before test: $($p.ExitCode)"}
  foreach($w in $desktop.Windows($p.Id)){
   if($desktop.Kind($w) -ne '#32770' -and $desktop.Text($w) -like '*Alkitab*' -and $desktop.Children($w).Count -gt 10){return $w}
  }
  Start-Sleep -Milliseconds 100
 }
 throw 'No main app window on isolated desktop.'
}
function Start-Isolated {
 $p=$desktop.Launch($binaryPath,$profile)
 $instances.Add($p)
 [pscustomobject]@{Process=$p;Window=(Window-Of $p)}
}
function Control($instance,[int]$id){
 $child=$desktop.Child($instance.Window,$id)
 if($child -eq [IntPtr]::Zero){throw "Control $id missing."}
 $child
}
function Status($instance){$desktop.Text((Control $instance 1016))}
function Find-Passage($instance,[string]$q){
 $desktop.WriteText((Control $instance 1009),$q)
 [void]$desktop.Send($instance.Window,0x111,1011,(Control $instance 1011))
}
function Close-Isolated($instance){
 if(!$instance.Process.HasExited){
  $desktop.Post($instance.Window,0x10,0,[IntPtr]::Zero)
  if(!$instance.Process.WaitForExit(5000)){throw 'Graceful close timed out.'}
 }
}
function Read-Section([string]$name){
 if(!(Test-Path -LiteralPath $ini -PathType Leaf)){return}
 $wanted="[$name]"; $found=$false
 foreach($raw in Get-Content -LiteralPath $ini){
  $line=$raw.Trim()
  if($line.StartsWith('[')){
   if($found){break}
   $found=$line -eq $wanted
  } elseif($found -and $line -match '='){$line}
 }
}
function Check([bool]$ok,[string]$label){
 $script:checks++
 if($ok){"PASS $label"}else{$script:failures++; "FAIL $label"}
}
function Seed-Profile {
 [void][IO.Directory]::CreateDirectory($settingsDir)
 [IO.File]::WriteAllLines($ini,[string[]]@(
  '[reader]','edition=AYT','book=Yohanes','chapter=4','verse=2','topVerse=1','font=16',
  '[history.AYT]','p1=yohanes|4|2','p2=yohanes|3|16',
  '[history.WEB]','p1=yohanes|11|35','p2=yohanes|1|5',
  '[bookmarks.AYT]','p1=yohanes|3|16'
 ))
}
function Await-Status($instance,[string]$pattern){
 foreach($n in 1..30){
  $status=Status $instance
  if($status -match $pattern){return $status}
  Start-Sleep -Milliseconds 60
 }
 return (Status $instance)
}
function Choose-Clear($instance,[int]$answer,[switch]$Inspect){
 $desktop.Post($instance.Window,0x111,1130,[IntPtr]::Zero)
 $dialog=[IntPtr]::Zero
 foreach($n in 1..50){
  foreach($w in $desktop.Windows($instance.Process.Id)){
   if($desktop.Kind($w) -eq '#32770' -and $desktop.Text($w) -eq 'Hapus riwayat bacaan'){$dialog=$w;break}
  }
  if($dialog -ne [IntPtr]::Zero){break}
  Start-Sleep -Milliseconds 70
 }
 if($dialog -eq [IntPtr]::Zero){throw 'Expected confirmation did not appear on the isolated desktop.'}
 if($Inspect){
  $caption=($desktop.Children($dialog) | ForEach-Object {$desktop.Text($_)}) -join ' '
  $defaultId=$desktop.Send($dialog,0x400,0,[IntPtr]::Zero) -band 0xffff
  Check ($defaultId -eq 7) 'confirmation default is No'
  Check ($caption -match '\bAYT\b' -and $caption -match 'riwayat' -and $caption -match 'penanda') 'confirmation names AYT and distinguishes reading history from bookmarks'
 }
 $button=$desktop.Child($dialog,$answer)
 if($button -eq [IntPtr]::Zero){throw "Expected dialog button id $answer absent"}
 $desktop.Post($dialog,0x111,$answer,$button)
 foreach($n in 1..35){
  if($desktop.Windows($instance.Process.Id) -notcontains $dialog){return}
  Start-Sleep -Milliseconds 70
 }
 throw 'Isolated confirmation did not close.'
}
function Entries([string]$section){
 @(Read-Section $section | Where-Object {$_ -match '^p\d+='})
}
function Epoch([string]$section){
 (Read-Section $section | Where-Object {$_ -match '^reset='} | Select-Object -First 1)
}

try {
 Seed-Profile
 $originalAyt=(Read-Section 'history.AYT') -join ';'
 $originalWeb=(Read-Section 'history.WEB') -join ';'
 $originalMarks=(Read-Section 'bookmarks.AYT') -join ';'
 $originalReader=(Read-Section 'reader') -join ';'
 $a=Start-Isolated
 if($ExpectLegacy){
  $desktop.Post($a.Window,0x111,1130,[IntPtr]::Zero)
  Start-Sleep -Milliseconds 600
  $confirm=@($desktop.Windows($a.Process.Id) | Where-Object {$desktop.Kind($_) -eq '#32770' -and $desktop.Text($_) -eq 'Hapus riwayat bacaan'})
  Check ($confirm.Count -eq 0) 'legacy build does not show a Clear Recent confirmation'
  Check (((Read-Section 'history.AYT') -join ';') -eq $originalAyt) 'legacy command leaves seeded AYT history intact'
  Close-Isolated $a
  if($failures){exit 1}
  return
 }
 Choose-Clear $a 7 -Inspect
 Check ((Await-Status $a 'dibatalkan') -match 'dibatalkan') 'explicit No cancels the clear'
 Check (((Read-Section 'history.AYT') -join ';') -eq $originalAyt) 'cancel leaves current history unchanged'
 Choose-Clear $a 6
 Check ((Await-Status $a 'Riwayat AYT dihapus') -match 'Riwayat AYT dihapus') 'explicit Yes clears AYT history'
 Check (@(Entries 'history.AYT').Count -eq 0 -and (Epoch 'history.AYT') -match '^reset=\{?[0-9a-f-]{36}\}?$') 'clear persists an empty active-edition section and new epoch'
 Check (((Read-Section 'history.WEB') -join ';') -eq $originalWeb) 'WEB recent entries are unchanged'
 Check (((Read-Section 'bookmarks.AYT') -join ';') -eq $originalMarks) 'AYT bookmarks are unchanged'
 Check (((Read-Section 'reader') -join ';') -eq $originalReader) 'saved reader position and zoom remain unchanged by clearing'
 Close-Isolated $a
 $a=Start-Isolated
 Check (@(Entries 'history.AYT').Count -eq 0) 'passive reopen does not add the previously viewed passage back'
 Close-Isolated $a
 Check (@(Entries 'history.AYT').Count -eq 0) 'passive reopen and close preserve the cleared state'

 Seed-Profile
 $a=Start-Isolated
 $beforeLocked=[IO.File]::ReadAllText($ini)
 $lock=[IO.File]::Open($ini,[IO.FileMode]::Open,[IO.FileAccess]::Read,[IO.FileShare]::Read)
 try {
  Choose-Clear $a 6
  Check ((Await-Status $a 'tidak bisa dihapus') -match 'tidak bisa dihapus.*Data lama tetap ada') 'locked settings report clear failure rather than success'
  Check ([IO.File]::ReadAllText($ini) -eq $beforeLocked) 'locked clear preserves the full prior settings text'
 } finally {$lock.Dispose()}
 Close-Isolated $a

 Seed-Profile
 $a=Start-Isolated
 $b=Start-Isolated
 Find-Passage $b 'Yoh 6:1'
 Check ((Status $b) -match '\b6:1') 'second window has actually opened a distinct pending old-epoch passage'
 Check (@(Entries 'history.AYT' | Where-Object {$_ -match '\|6\|1$'}).Count -eq 0) 'second window change is pending rather than already written'
 Choose-Clear $a 6
 Check ((Await-Status $a 'Riwayat AYT dihapus') -match 'Riwayat AYT dihapus') 'first window clears while second still has pending activity'
 $clearedEpoch=Epoch 'history.AYT'
 Close-Isolated $b
 Check (@(Entries 'history.AYT').Count -eq 0 -and (Epoch 'history.AYT') -eq $clearedEpoch) 'closing the old second window cannot resurrect pre-clear history'
 Find-Passage $a 'Yoh 5:3'
 Close-Isolated $a
 $newEntries=@(Entries 'history.AYT')
 Check ($newEntries.Count -eq 1 -and $newEntries[0] -eq 'p1=yohanes|5|3' -and (Epoch 'history.AYT') -eq $clearedEpoch) 'genuine post-clear navigation records new history in the new epoch'
 Check (((Read-Section 'history.WEB') -join ';') -eq $originalWeb -and ((Read-Section 'bookmarks.AYT') -join ';') -eq $originalMarks) 'other edition and bookmarks still preserved after two-window clear'
} finally {
 foreach($instance in $instances){
  if(!$instance.HasExited){$instance.Kill();$instance.WaitForExit()}
  $instance.Dispose()
 }
 $desktop.Dispose()
 if(Test-Path -LiteralPath $ini -PathType Leaf){Remove-Item -LiteralPath $ini}
 foreach($dir in @($settingsDir,$profile)){
  if((Test-Path -LiteralPath $dir -PathType Container) -and !(Get-ChildItem -LiteralPath $dir -Force)){Remove-Item -LiteralPath $dir}
 }
}
"{0}/{1} isolated clear-history checks passed." -f ($checks-$failures),$checks
if($failures){exit 1}
