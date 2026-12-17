param([string]$Binary=(Join-Path $PSScriptRoot '..\build\Alkitab-Klasik.exe'))
$ErrorActionPreference='Stop'
# Big QA: never sends keystrokes, clipboard traffic, or focus changes to the
# user's desktop. Every UI handle belongs to this app's process on a separate
# Win32 desktop and every user file belongs to a new temporary profile.
Add-Type -TypeDefinition @'
using System;
using System.Collections.Generic;
using System.ComponentModel;
using System.Diagnostics;
using System.Runtime.InteropServices;
using System.Text;
using System.Threading;

public sealed class BibleStudyDesktop : IDisposable {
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

 public BibleStudyDesktop() {
  desktopName="Ecun-Study-QA-"+Guid.NewGuid().ToString("N");
  desktopSpec=desktopName;
  desktop=CreateDesktopW(desktopName,IntPtr.Zero,IntPtr.Zero,0,0xc7,IntPtr.Zero);
  if(desktop!=IntPtr.Zero) return;
  int oldError=Marshal.GetLastWin32Error();
  // The runner may lack desktop-creation rights in its inherited station. A newly
  // created station is noninteractive; only this process is attached to it.
  string stationName="Ecun-Study-Station-"+Guid.NewGuid().ToString("N");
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
  return Within(() => {var b=new StringBuilder(32768);IntPtr r;SendText(w,0xd,(IntPtr)b.Capacity,b,2,2000,out r);return b.ToString();});
 }
 public string ListItem(IntPtr w,int index) {
  return Within(() => {
   IntPtr r;
   if(SendValue(w,0x18a,(IntPtr)index,IntPtr.Zero,2,2000,out r)==IntPtr.Zero)
    throw new Exception("List item length read timed out");
   int length=unchecked((int)r.ToInt64());
   if(length<0||length>1024)throw new Exception("Invalid test list item length");
   var b=new StringBuilder(length+1);
   if(SendText(w,0x189,(IntPtr)index,b,2,2000,out r)==IntPtr.Zero)
    throw new Exception("List item text read timed out");
   return b.ToString();
  });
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
$dataDir=Join-Path (Split-Path -Parent $binaryPath) 'data'
$profile=Join-Path ([IO.Path]::GetTempPath()) ('qa-study-'+[Guid]::NewGuid().ToString('N'))
$settingsDir=Join-Path $profile 'AlkitabKlasik'
$instances=[Collections.Generic.List[Diagnostics.Process]]::new()
$tests=0
$failures=0
$desktop=[BibleStudyDesktop]::new()

function Start-Isolated {
 $p=$desktop.Launch($binaryPath,$profile)
 $instances.Add($p)
 foreach($n in 1..60){
  if($p.HasExited){throw "App exited before test: $($p.ExitCode)"}
  foreach($w in $desktop.Windows($p.Id)){
   if($desktop.Kind($w) -ne '#32770' -and $desktop.Text($w) -like '*Alkitab*' -and $desktop.Children($w).Count -gt 10){
    return [pscustomobject]@{Process=$p;Window=$w}
   }
  }
  Start-Sleep -Milliseconds 100
 }
 throw 'No main app window on the isolated desktop.'
}
function Control([IntPtr]$window,[int]$id){
 $child=$desktop.Child($window,$id)
 if($child -eq [IntPtr]::Zero){throw "Control $id missing in isolated test app."}
 $child
}
function Status($app){$desktop.Text((Control $app.Window 1016))}
function Source($app){$desktop.Text((Control $app.Window 1017))}
function Test-Study([bool]$ok,[string]$label){
 $script:tests++
 if($ok){"PASS $label"}else{$script:failures++; "FAIL $label"}
}
function Find-Passage($app,[string]$q){
 $desktop.WriteText((Control $app.Window 1009),$q)
 [void]$desktop.Send($app.Window,0x111,1011,(Control $app.Window 1011))
}
function Switch-Edition($app,[int]$index,[string]$edition){
 $combo=Control $app.Window 1001
 [void]$desktop.Send($combo,0x14e,$index,[IntPtr]::Zero)
 [void]$desktop.Send($app.Window,0x111,(1001 -bor (1 -shl 16)),$combo)
 if((Source $app) -notmatch [regex]::Escape($edition)){throw "Expected installed edition $edition after switching."}
}
function Open-Panel($app,[int]$command,[string]$title){
 $desktop.Post($app.Window,0x111,$command,[IntPtr]::Zero)
 foreach($n in 1..75){
  foreach($w in $desktop.Windows($app.Process.Id)){
   if($desktop.Kind($w) -eq '#32770' -and $desktop.Text($w) -ceq $title){return $w}
  }
  if($app.Process.HasExited){throw "App stopped while opening test panel command $command."}
  Start-Sleep -Milliseconds 90
 }
 throw "Expected test panel '$title' did not appear. Reader status: $(Status $app)"
}
function Panel-Labels([IntPtr]$window){
 ($desktop.Children($window) | Where-Object {$desktop.Kind($_) -eq 'Static'} |
  ForEach-Object {$desktop.Text($_)}) -join ' '
}
function Click-Button([IntPtr]$window,[int]$id){
 [void]$desktop.Send($window,0x111,$id,(Control $window $id))
}
function Close-Panel($app,[IntPtr]$window,[int]$button=2){
 $desktop.Post($window,0x111,$button,(Control $window $button))
 foreach($n in 1..45){
  if($desktop.Windows($app.Process.Id) -notcontains $window){return}
  Start-Sleep -Milliseconds 80
 }
 throw "Isolated test dialog did not close after command $button."
}
function Select-ListRow([IntPtr]$window,[int]$id,[int]$row){
 $list=Control $window $id
 [void]$desktop.Send($list,0x186,$row,[IntPtr]::Zero)
 [void]$desktop.Send($window,0x111,($id -bor (1 -shl 16)),$list)
}
function Answer-ListConfirmation($app,[IntPtr]$owner,[int]$command,[string]$title,[int]$answer,[string]$checkDefault,[string]$messagePattern){
 $desktop.Post($owner,0x111,$command,(Control $owner $command))
 $confirmation=[IntPtr]::Zero
 foreach($n in 1..55){
  foreach($w in $desktop.Windows($app.Process.Id)){
   if($desktop.Kind($w) -eq '#32770' -and $desktop.Text($w) -ceq $title){$confirmation=$w;break}
  }
  if($confirmation -ne [IntPtr]::Zero){break}
  Start-Sleep -Milliseconds 80
 }
 if($confirmation -eq [IntPtr]::Zero){throw "Isolated confirmation '$title' did not open."}
 if($checkDefault){
  $button=$desktop.Send($confirmation,0x400,0,[IntPtr]::Zero) -band 0xffff
  Test-Study ($button -eq 7) $checkDefault
 }
 if($messagePattern){
  Test-Study ((Panel-Labels $confirmation) -match $messagePattern) 'delete prompt identifies selected list and its stored entry count'
 }
 Close-Panel $app $confirmation $answer
}
function Close-App($app){
 if(!$app.Process.HasExited){
  $desktop.Post($app.Window,0x10,0,[IntPtr]::Zero)
  if(!$app.Process.WaitForExit(5000)){throw 'Graceful isolated test-app close timed out.'}
 }
}
function Expected-Verse([string]$file,[string]$book,[int]$chapter,[int]$verse){
 $path=Join-Path $dataDir $file
 if(!(Test-Path -LiteralPath $path -PathType Leaf)){throw "Required installed edition '$file' missing."}
 $tab=[string][char]9
 $prefix=$book+$tab+$chapter+$tab+$verse+$tab
 $reader=[IO.StreamReader]::new($path,[Text.Encoding]::UTF8,$true)
 try {
  while(($line=$reader.ReadLine()) -ne $null){
   if($line.StartsWith($prefix,[StringComparison]::Ordinal)){return $line.Substring($prefix.Length).Trim()}
  }
  return $null
 } finally {$reader.Dispose()}
}
function Save-Note($app,[IntPtr]$dialog,[string]$value){
 $desktop.WriteText((Control $dialog 2100),$value)
 Close-Panel $app $dialog 1
}

try {
 $aytJohn=Expected-Verse 'ayt.tsv' 'Yohanes' 3 16
 $agsJohn=Expected-Verse 'ags.tsv' 'Yohanes' 3 16
 $webJohn=Expected-Verse 'web.tsv' 'Yohanes' 3 16
 $aytMat=Expected-Verse 'ayt.tsv' 'Matius' 17 21
 $agsMat=Expected-Verse 'ags.tsv' 'Matius' 17 21
 $webMat=Expected-Verse 'web.tsv' 'Matius' 17 21
 if(!$aytJohn -or !$agsJohn -or !$webJohn -or !$aytMat -or !$webMat -or $agsMat){
  throw 'Installed fixtures differ from the selected Big QA exact-reference cases.'
 }

 $app=Start-Isolated
 Find-Passage $app 'Yoh 3:16'
 Test-Study ((Source $app) -match 'AYT' -and (Status $app) -match '3:16') 'default AYT opens requested exact verse'
 $note=Open-Panel $app 1150 'Catatan Ayat'
 Test-Study ((Panel-Labels $note) -match 'Yohanes 3:16.*AYT' -and !$desktop.Text((Control $note 2100))) 'new Note identifies AYT verse and starts empty'
 $newLine=[string][char]13+[char]10
 $first='Catatan sintetis AYT'+$newLine+'Baris dua '+[char]0xe9
 $edited=$first+$newLine+'Revisi sintetis'
 $web='Synthetic WEB note; separate edition.'
 Save-Note $app $note $first
 Test-Study ((Status $app) -match 'Catatan disimpan.*Yohanes 3:16.*AYT') 'saving synthetic AYT note reports exact source'
 $note=Open-Panel $app 1150 'Catatan Ayat'
 Test-Study ($desktop.Text((Control $note 2100)) -ceq $first) 'reopening note preserves Unicode and line breaks'
 Save-Note $app $note $edited
 Switch-Edition $app 2 'WEB'
 Find-Passage $app 'John 3:16'
 $note=Open-Panel $app 1150 'Catatan Ayat'
 Test-Study ((Panel-Labels $note) -match 'Yohanes 3:16.*WEB' -and !$desktop.Text((Control $note 2100))) 'same verse in WEB starts with no AYT private note'
 Save-Note $app $note $web
 Test-Study ((Status $app) -match 'Catatan disimpan.*Yohanes 3:16.*WEB') 'WEB note saves independently'

 Switch-Edition $app 0 'AYT'
 Find-Passage $app 'Yoh 3:16'
 $panel=Open-Panel $app 1151 'Daftar Ayat'
 Test-Study ((Panel-Labels $panel) -match 'Ayat aktif: Yohanes 3:16 \(AYT\)') 'verse list shows exact active verse and source'
 $name='Bahan QA sintetis'
 $desktop.WriteText((Control $panel 2132),$name)
 Click-Button $panel 2133
 $lists=Control $panel 2130
 Test-Study ($desktop.Send($lists,0x18b,0,[IntPtr]::Zero) -eq 1 -and
             $desktop.ListItem($lists,0) -ceq $name) 'new named list appears in native collection list'
 Click-Button $panel 2134
 $refs=Control $panel 2131
 Test-Study ($desktop.Send($refs,0x18b,0,[IntPtr]::Zero) -eq 1 -and
             $desktop.ListItem($refs,0) -ceq 'Yohanes 3:16 (AYT)') 'adding active verse stores exact named-list reference'
 Close-Panel $app $panel
 Close-App $app

 $app=Start-Isolated
 Find-Passage $app 'Yoh 3:16'
 $note=Open-Panel $app 1150 'Catatan Ayat'
 Test-Study ($desktop.Text((Control $note 2100)) -ceq $edited) 'edited AYT note persists across restart'
 Close-Panel $app $note
 Switch-Edition $app 2 'WEB'
 Find-Passage $app 'John 3:16'
 $note=Open-Panel $app 1150 'Catatan Ayat'
 Test-Study ($desktop.Text((Control $note 2100)) -ceq $web) 'WEB note persists separately across restart'
 Close-Panel $app $note
 Find-Passage $app 'John 4:2'
 $panel=Open-Panel $app 1151 'Daftar Ayat'
 Test-Study ($desktop.ListItem((Control $panel 2130),0) -ceq $name -and
             $desktop.ListItem((Control $panel 2131),0) -ceq 'Yohanes 3:16 (AYT)') 'named list and reference persist after restart'
 Close-Panel $app $panel 2135
 Test-Study ((Status $app) -match 'Dibuka dari Daftar Ayat: Yohanes 3:16 \(AYT\)' -and (Source $app) -match 'AYT') 'opening list entry jumps from WEB to the stored exact AYT verse'

 $before=Status $app
 $comparator=Open-Panel $app 1152 'Bandingkan Edisi'
 $comparison=$desktop.Text((Control $comparator 2120))
 Test-Study ((Panel-Labels $comparator) -match 'Yohanes 3:16' -and
             $comparison.Contains($aytJohn) -and $comparison.Contains($agsJohn) -and
             $comparison.Contains($webJohn)) 'comparison displays exact installed AYT, AGS and WEB text for Yohanes 3:16'
 if(!(Test-Path -LiteralPath (Join-Path $dataDir 'tl.tsv') -PathType Leaf)){
  Test-Study ($comparison -notmatch '(?m)^TL\b') 'optional TL is omitted from comparison when no TL data file is installed'
 }
 Close-Panel $app $comparator
 Test-Study ((Status $app) -ceq $before -and (Source $app) -match 'AYT') 'comparison closes without changing active reading/source'

 Find-Passage $app 'Mat 17:21'
 $comparator=Open-Panel $app 1152 'Bandingkan Edisi'
 $comparison=$desktop.Text((Control $comparator 2120)).Replace($newLine,[string][char]10)
 Test-Study ((Panel-Labels $comparator) -match 'Matius 17:21' -and
             $comparison.Contains($aytMat) -and $comparison.Contains($webMat) -and
             $comparison -match '(?m)^AGS[^\n]*\nAyat ini tidak ada di edisi ini\.') 'comparison reports missing AGS Mat 17:21 without substituting a neighboring verse'
 Close-Panel $app $comparator

 $panel=Open-Panel $app 1151 'Daftar Ayat'
 Click-Button $panel 2134
 $refs=Control $panel 2131
 Test-Study ($desktop.Send($refs,0x18b,0,[IntPtr]::Zero) -eq 2 -and
             $desktop.ListItem($refs,1) -ceq 'Matius 17:21 (AYT)') 'adding second verse creates a reorderable native list'
 Click-Button $panel 2139
 Test-Study ($desktop.ListItem($refs,0) -ceq 'Matius 17:21 (AYT)' -and $desktop.Send($refs,0x188,0,[IntPtr]::Zero) -eq 0) 'Naik moves the selected reference up and keeps it selected'
 Click-Button $panel 2140
 Test-Study ($desktop.ListItem($refs,1) -ceq 'Matius 17:21 (AYT)' -and $desktop.Send($refs,0x188,0,[IntPtr]::Zero) -eq 1) 'Turun moves the selected reference back down and keeps it selected'
 $renamed='Bahan QA berganti nama'
 $desktop.WriteText((Control $panel 2132),$renamed)
 Click-Button $panel 2137
 Test-Study ($desktop.ListItem((Control $panel 2130),0) -ceq $renamed -and $desktop.Send($refs,0x18b,0,[IntPtr]::Zero) -eq 2) 'renaming updates selected list without dropping saved references'
 Select-ListRow $panel 2131 1
 Click-Button $panel 2139
 Close-Panel $app $panel
 $panel=Open-Panel $app 1151 'Daftar Ayat'
 $refs=Control $panel 2131
 Test-Study ($desktop.ListItem((Control $panel 2130),0) -ceq $renamed -and
             $desktop.ListItem($refs,0) -ceq 'Matius 17:21 (AYT)' -and $desktop.ListItem($refs,1) -ceq 'Yohanes 3:16 (AYT)') 'renamed list and changed ordering persist when the panel reloads data'
 Select-ListRow $panel 2131 0
 Answer-ListConfirmation $app $panel 2136 'Hapus ayat dari daftar' 7 'verse removal defaults to No' ''
 Test-Study ($desktop.Send($refs,0x18b,0,[IntPtr]::Zero) -eq 2) 'No leaves both references in the list'
 Answer-ListConfirmation $app $panel 2136 'Hapus ayat dari daftar' 6 '' ''
 Test-Study ($desktop.Send($refs,0x18b,0,[IntPtr]::Zero) -eq 1 -and $desktop.ListItem($refs,0) -ceq 'Yohanes 3:16 (AYT)') 'Yes removes only the selected Matius verse'

 $survivor='Bahan QA tidak dihapus'
 $desktop.WriteText((Control $panel 2132),$survivor)
 Click-Button $panel 2133
 $lists=Control $panel 2130
 $renamedIndex=if($desktop.ListItem($lists,0) -ceq $renamed){0}else{1}
 Select-ListRow $panel 2130 $renamedIndex
 Answer-ListConfirmation $app $panel 2138 'Hapus daftar ayat' 7 'entire-list deletion defaults to No' ([regex]::Escape($renamed)+'.*1 ayat')
 Test-Study ($desktop.Send($lists,0x18b,0,[IntPtr]::Zero) -eq 2) 'No leaves both named lists present'
 Answer-ListConfirmation $app $panel 2138 'Hapus daftar ayat' 6 '' ''
 Test-Study ($desktop.Send($lists,0x18b,0,[IntPtr]::Zero) -eq 1 -and $desktop.ListItem($lists,0) -ceq $survivor) 'Yes deletes only the selected list and preserves the other list'
 Close-Panel $app $panel
 Find-Passage $app 'Yoh 3:16'
 $note=Open-Panel $app 1150 'Catatan Ayat'
 Test-Study ($desktop.Text((Control $note 2100)) -ceq $edited) 'list removal and deletion do not change verse notes'
 Close-Panel $app $note
 Close-App $app
} finally {
 foreach($instance in $instances){
  if(!$instance.HasExited){$instance.Kill();$instance.WaitForExit()}
  $instance.Dispose()
 }
 $desktop.Dispose()
 foreach($nameToRemove in @('settings.ini','verse-notes.tsv','verse-notes.tsv.lock','verse-lists.tsv')){
  $file=Join-Path $settingsDir $nameToRemove
  if(Test-Path -LiteralPath $file -PathType Leaf){Remove-Item -LiteralPath $file}
 }
 foreach($dir in @($settingsDir,$profile)){
  if((Test-Path -LiteralPath $dir -PathType Container) -and !(Get-ChildItem -LiteralPath $dir -Force)){Remove-Item -LiteralPath $dir}
 }
}
"{0}/{1} private-desktop study UI checks passed." -f ($tests-$failures),$tests
if($failures){exit 1}
