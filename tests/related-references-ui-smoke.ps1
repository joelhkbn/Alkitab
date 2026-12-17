param([string]$Binary=(Join-Path $PSScriptRoot '..\build\Alkitab-Klasik.exe'))
$ErrorActionPreference='Stop'
# Big QA: private Win32 desktop, own process handles only; temporary LocalAppData.
# No real clipboard operations, global input, user settings, or network.
Add-Type -TypeDefinition @'
using System;
using System.Collections.Generic;
using System.ComponentModel;
using System.Diagnostics;
using System.Runtime.InteropServices;
using System.Text;
using System.Threading;

public sealed class BibleRefsDesktop : IDisposable {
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
 [DllImport("user32.dll")] static extern bool IsWindowEnabled(IntPtr w);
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

 public BibleRefsDesktop() {
  desktopName="Ecun-Refs-QA-"+Guid.NewGuid().ToString("N");
  desktopSpec=desktopName;
  desktop=CreateDesktopW(desktopName,IntPtr.Zero,IntPtr.Zero,0,0xc7,IntPtr.Zero);
  if(desktop!=IntPtr.Zero) return;
  int oldError=Marshal.GetLastWin32Error();
  // The runner may lack desktop-creation rights in its inherited station. A newly
  // created station is noninteractive; only this process is attached to it.
  string stationName="Ecun-Refs-Station-"+Guid.NewGuid().ToString("N");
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
 public bool Enabled(IntPtr w) { return Within(() => IsWindowEnabled(w)); }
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
$profile=Join-Path ([IO.Path]::GetTempPath()) ('qa-related-refs-'+[Guid]::NewGuid().ToString('N'))
$settingsDir=Join-Path $profile 'AlkitabKlasik'
$instances=[Collections.Generic.List[Diagnostics.Process]]::new()
$tests=0
$failures=0
$desktop=$null

function Start-Isolated([string]$executable=$binaryPath){
 $p=$desktop.Launch($executable,$profile)
 $instances.Add($p)
 foreach($n in 1..65){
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
function Check([bool]$ok,[string]$label){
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
 throw "Expected '$title' did not appear. Reader status: $(Status $app)"
}
function Dialog-Labels([IntPtr]$window){
 ($desktop.Children($window) | Where-Object {$desktop.Kind($_) -eq 'Static'} |
  ForEach-Object {$desktop.Text($_)}) -join ' '
}
function Click([IntPtr]$window,[int]$id){
 [void]$desktop.Send($window,0x111,$id,(Control $window $id))
}
function Select-Row([IntPtr]$window,[int]$id,[int]$index){
 $list=Control $window $id
 [void]$desktop.Send($list,0x186,$index,[IntPtr]::Zero)
 [void]$desktop.Send($window,0x111,($id -bor (1 -shl 16)),$list)
}
function Select-Combo([IntPtr]$window,[int]$id,[int]$index){
 $combo=Control $window $id
 [void]$desktop.Send($combo,0x14e,$index,[IntPtr]::Zero)
 [void]$desktop.Send($window,0x111,($id -bor (1 -shl 16)),$combo)
}
function Rows([IntPtr]$window,[int]$id){
 $list=Control $window $id
 $count=$desktop.Send($list,0x18b,0,[IntPtr]::Zero)
 if($count -lt 0 -or $count -gt 600){throw "Unexpected count $count in test list $id."}
 for($i=0;$i -lt $count;$i++){ $desktop.ListItem($list,$i) }
}
function Index-Of([string[]]$rows,[string]$pattern){
 for($i=0;$i -lt $rows.Count;$i++){
  if($rows[$i] -match $pattern){return $i}
 }
 return -1
}
function Close-Panel($app,[IntPtr]$window,[int]$id=2){
 $desktop.Post($window,0x111,$id,(Control $window $id))
 foreach($n in 1..45){
  if($desktop.Windows($app.Process.Id) -notcontains $window){return}
  Start-Sleep -Milliseconds 80
 }
 throw "Isolated test dialog did not close after command $id."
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

function Preview([IntPtr]$panel,[int]$id){$desktop.Text((Control $panel $id))}
function Ready-Action([IntPtr]$panel,[int]$id){$desktop.Enabled((Control $panel $id))}
function Press-Reader($app,[int]$id){[void]$desktop.Send($app.Window,0x111,$id,(Control $app.Window $id))}
function Set-Bulk([IntPtr]$panel,[string]$text){$desktop.WriteText((Control $panel 2160),$text)}

try {
 $xref=Join-Path $dataDir 'crossrefs.tsv'
 if(!(Test-Path -LiteralPath $xref -PathType Leaf)){throw 'Extracted portable candidate is missing crossrefs.tsv.'}
 $xrefHash=(Get-FileHash -LiteralPath $xref -Algorithm SHA256).Hash
 $roma=Expected-Verse 'ayt.tsv' 'Roma' 5 8
 $john=Expected-Verse 'ags.tsv' 'Yohanes' 3 16
 $mat20=Expected-Verse 'ags.tsv' 'Matius' 17 20
 $mat21=Expected-Verse 'ags.tsv' 'Matius' 17 21
 $mat22=Expected-Verse 'ags.tsv' 'Matius' 17 22
 $cross1=Expected-Verse 'ags.tsv' 'Yohanes' 3 35
 $cross2=Expected-Verse 'ags.tsv' 'Yohanes' 3 36
 $cross3=Expected-Verse 'ags.tsv' 'Yohanes' 4 1
 $cross4=Expected-Verse 'ags.tsv' 'Yohanes' 4 2
 if(!$roma -or !$john -or !$mat20 -or $mat21 -or !$mat22 -or !$cross1 -or !$cross2 -or !$cross3 -or !$cross4){
  throw 'Extracted edition data differs from the selected gap and exact-range fixtures.'
 }

 $desktop=[BibleRefsDesktop]::new()
 $app=Start-Isolated
 Find-Passage $app 'Yoh 3:16'
 Check ((Status $app) -match '3:16' -and (Source $app) -match 'AYT') 'fresh profile opens exact Yohanes 3:16 in AYT'
 $collection='Kumpulan QA sintetis'
 $lists=Open-Panel $app 1151 'Daftar Ayat'
 $desktop.WriteText((Control $lists 2132),$collection)
 Click $lists 2133
 Check (@(Rows $lists 2130) -contains $collection) 'named synthetic destination list exists'
 Close-Panel $app $lists

 $panel=Open-Panel $app 1153 'Ayat Terkait'
 $links=@(Rows $panel 2150)
 if(!$links.Count){throw 'Packaged data returned no related links for Yohanes 3:16.'}
 Check ((Dialog-Labels $panel) -match 'Yohanes 3:16.*AYT.*OpenBible\.info') 'related panel labels exact source, edition, and reference publisher'
 Check ($links[0] -match '^Roma 5:8\b') 'highest ranked packaged relationship is Roma 5:8'
 $romeIndex=Index-Of $links '^Roma 5:8\b'
 if($romeIndex -lt 0){throw 'Expected packaged Roma 5:8 link not visible.'}
 Select-Row $panel 2150 $romeIndex
 $preview=Preview $panel 2151
 Check ($preview -match '^Roma 5:8 \(AYT\)' -and $preview.Contains($roma)) 'related preview shows exact installed AYT text'
 Check ((Ready-Action $panel 2152) -and !(Ready-Action $panel 2154)) 'valid related reference opens but Add requires an explicit collection'
 Select-Combo $panel 2153 1
 Click $panel 2154
 Check ((Preview $panel 2155) -match ('1 ayat ditambahkan.*'+[regex]::Escape($collection)+'.*\(AYT\)')) 'adds the exact linked verse to selected collection as AYT'
 Click $panel 2154
 Check ((Preview $panel 2155) -match 'sudah ada') 'adding the same related verse twice does not duplicate it'
 Close-Panel $app $panel 2152
 Check ((Status $app) -match 'Roma 5:8' -and (Source $app) -match 'AYT') 'opening link jumps to exact target without switching edition'
 Press-Reader $app 1104
 $panel=Open-Panel $app 1153 'Ayat Terkait'
 Check ((Dialog-Labels $panel) -match 'Yohanes 3:16.*AYT') 'Back restores exact origin verse, not just its chapter'
 Close-Panel $app $panel

 Find-Passage $app 'Mat 17:21'
 $panel=Open-Panel $app 1153 'Ayat Terkait'
 Check (@(Rows $panel 2150).Count -eq 0 -and (Preview $panel 2155) -match 'tidak ada|belum ada|tidak ditemukan') 'real AYT source with no published related links reports empty state'
 Check (!(Ready-Action $panel 2152) -and !(Ready-Action $panel 2154)) 'empty related state permits neither Open nor Add'
 Close-Panel $app $panel

 Switch-Edition $app 1 'AGS'
 Find-Passage $app 'Mat 4:4'
 $panel=Open-Panel $app 1153 'Ayat Terkait'
 $missingLinks=@(Rows $panel 2150)
 $deutIndex=Index-Of $missingLinks '^(Ulangan|Deut)\.?\s*8:3\b'
 if($deutIndex -lt 0){throw 'Expected high-rank unavailable Ulangan 8:3 row not visible.'}
 Select-Row $panel 2150 $deutIndex
 Select-Combo $panel 2153 1
 Check ($missingLinks[$deutIndex] -match 'tidak tersedia' -and
        (Preview $panel 2151) -match 'tidak tersedia|tidak ada|Perjanjian Baru') 'AGS shows unavailable Old Testament relationship without substituting text'
 Check (!(Ready-Action $panel 2152) -and !(Ready-Action $panel 2154)) 'missing related target remains blocked after choosing destination'
 Close-Panel $app $panel

 $bulk=Open-Panel $app 1154 'Kumpulkan Rujukan'
 $gapInput='Mat 17:20'+[char]0x2013+'22'
 $crossInput='Yoh 3:35'+[char]0x2013+'4:2'
 $reversed='Yoh 4:2'+[char]0x2013+'3:36'
 $line=[string][char]13+[char]10
 $mixed=('Yoh3:16;'+$line+$gapInput+'; Mat 17:21; Kej 1:1; Mat 99:1; '+
         $crossInput+'; '+$reversed+'; bukan rujukan; Yoh 3:16; 1Yoh4:8')
 Set-Bulk $bulk $mixed
 Click $bulk 2161
 $rows=@(Rows $bulk 2162)
 Check ($rows.Count -eq 10 -and $rows[0] -match '^Yohanes 3:16\b' -and
        $rows[8] -match '^Yohanes 3:16\b' -and $rows[9] -match '^1\s*Yohanes 4:8\b') 'bulk parser keeps order, duplicate requests, full prefixes, and newline/semicolon boundaries'
 Check ((Preview $bulk 2167) -match '5 dari 10 rujukan siap') 'summary distinguishes five ready rows from errors'
 Select-Combo $bulk 2164 1
 Check (!(Ready-Action $bulk 2165) -and !(Ready-Action $bulk 2166)) 'any failed row prevents partial save or enabling clipboard action'

 Select-Row $bulk 2162 0
 Check ((Preview $bulk 2163).Contains($john)) 'exact ready singleton displays installed AGS text'
 Select-Row $bulk 2162 1
 $gap=Preview $bulk 2163
 Check ($gap.Contains($mat20) -and $gap.Contains($mat22) -and $gap -notmatch '(?m)^21 ' -and
        $gap -match 'nomor ayat.*tidak ada') 'valid sparse range shows only exact 20 and 22 and discloses the gap'
 Select-Row $bulk 2162 2
 Check ((Preview $bulk 2163) -match 'Ayat 17:21 tidak tersedia') 'explicit missing verse is rejected instead of substituted'
 Select-Row $bulk 2162 3
 Check ((Preview $bulk 2163) -match 'Kitab tidak tersedia') 'uninstalled Old Testament book is a distinct row error'
 Select-Row $bulk 2162 4
 Check ((Preview $bulk 2163) -match 'Pasal 99 tidak tersedia') 'invalid chapter has its own error'
 Select-Row $bulk 2162 5
 $cross=Preview $bulk 2163
 Check ($cross.Contains($cross1) -and $cross.Contains($cross2) -and
        $cross.Contains($cross3) -and $cross.Contains($cross4) -and $cross -match '(?m)^Yohanes 4') 'cross-chapter range returns the four exact installed verses and new chapter heading'
 Select-Row $bulk 2162 6
 Check ((Preview $bulk 2163) -match 'Format rujukan tidak dikenali') 'reversed cross-chapter range is rejected'
 Select-Row $bulk 2162 7
 Check ((Preview $bulk 2163) -match 'Format rujukan tidak dikenali') 'non-reference input is retained with an actionable error'

 $good=('Yoh 3:16; '+$gapInput+'; '+$crossInput+'; Yoh 3:16')
 Set-Bulk $bulk $good
 Click $bulk 2161
 Check ((Preview $bulk 2167) -match '4 rujukan siap' -and (Ready-Action $bulk 2165) -and
        (Ready-Action $bulk 2166)) 'all-valid review enables study actions; no clipboard command sent'
 # A multiline EDIT receives no EN_CHANGE for WM_SETTEXT. Test the explicit
 # programmatic invalidation guard independently of the normal text edit.
 $input=Control $bulk 2160
 Set-Bulk $bulk 'Yoh 3:16'
 $setCount=@(Rows $bulk 2162).Count
 $setAdd=Ready-Action $bulk 2165
 $setCopy=Ready-Action $bulk 2166
 $setActual=$desktop.Text($input)
 "INFO WM_SETTEXT stale state: text changed=$($setActual -ceq 'Yoh 3:16'), rows=$setCount, Add=$setAdd, Copy=$setCopy, status=$(Preview $bulk 2167)"
 Check ($setActual -ceq 'Yoh 3:16' -and $setCount -eq 0 -and !$setAdd -and !$setCopy) 'programmatic multiline edit invalidates results and both actions'

 # Send a normal edit-control character only to the private desk's EDIT HWND;
 # this does not type globally, activate any real window, or touch clipboard.
 Set-Bulk $bulk $good
 Click $bulk 2161
 Check (@(Rows $bulk 2162).Count -eq 4 -and (Ready-Action $bulk 2165) -and (Ready-Action $bulk 2166)) 'rechecking restores all four resolved rows and both actions before typing'
 [void]$desktop.Send($input,0xb1,$good.Length,[IntPtr]$good.Length)
 [void]$desktop.Send($input,0x102,([int][char]'x'),[IntPtr]1)
 $charCount=@(Rows $bulk 2162).Count
 $charAdd=Ready-Action $bulk 2165
 $charCopy=Ready-Action $bulk 2166
 $charActual=$desktop.Text($input)
 "INFO targeted WM_CHAR stale state: text changed=$($charActual -ceq ($good+'x')), rows=$charCount, Add=$charAdd, Copy=$charCopy, status=$(Preview $bulk 2167)"
 Check ($charActual -ceq ($good+'x') -and $charCount -eq 0 -and !$charAdd -and !$charCopy) 'ordinary edit invalidates rows and both actions through the native control'

 Set-Bulk $bulk ((@('Yoh 3:16')*101) -join ';')
 Click $bulk 2161
 Check (@(Rows $bulk 2162).Count -eq 100 -and (Preview $bulk 2167) -match 'Batas rujukan tercapai' -and
        !(Ready-Action $bulk 2165) -and !(Ready-Action $bulk 2166)) '101 requests leave at most 100 diagnostic rows and block partial export'

 Set-Bulk $bulk $good
 Click $bulk 2161
 Click $bulk 2165
 Check ((Preview $bulk 2167) -match ('7 ayat ditambahkan.*'+[regex]::Escape($collection)+'.*\(AGS\)')) 'bulk appends seven distinct ready verses in active AGS edition'
 Click $bulk 2165
 Check ((Preview $bulk 2167) -match 'sudah ada') 'repeated bulk add does not duplicate entries'
 Close-Panel $app $bulk
 Check ((Status $app) -match ('ditambahkan.*'+[regex]::Escape($collection)) -and (Source $app) -match 'AGS') 'closing collector reports add while retaining active edition'
 $panel=Open-Panel $app 1153 'Ayat Terkait'
 Check ((Dialog-Labels $panel) -match 'Matius 4:4.*AGS') 'bulk add did not change the active verse'
 Close-Panel $app $panel
 Find-Passage $app 'Mat 4:4'
 $bulk=Open-Panel $app 1154 'Kumpulkan Rujukan'
 Close-Panel $app $bulk
 Check ((Status $app) -match '4:4' -and (Source $app) -match 'AGS') 'opening and dismissing collector without changes leaves current reading intact'

 Close-App $app
 $app=Start-Isolated
 $lists=Open-Panel $app 1151 'Daftar Ayat'
 $stored=@(Rows $lists 2131)
 $expected=@(
  'Roma 5:8 (AYT)','Yohanes 3:16 (AGS)','Matius 17:20 (AGS)','Matius 17:22 (AGS)',
  'Yohanes 3:35 (AGS)','Yohanes 3:36 (AGS)','Yohanes 4:1 (AGS)','Yohanes 4:2 (AGS)'
 )
 Check (($stored -join '|') -ceq ($expected -join '|')) 'restart list preserves source-edition identity, requested order and missing verse gap'
 if($stored.Count -ne $expected.Count){throw 'Unexpected persisted row count; cannot safely open test reference.'}
 Select-Row $lists 2131 0
 Close-Panel $app $lists 2135
 Check ((Status $app) -match 'Dibuka dari Daftar Ayat: Roma 5:8 \(AYT\)' -and (Source $app) -match 'AYT') 'stored related item reopens exact source edition from AGS'
 Check ((Get-FileHash -LiteralPath $xref -Algorithm SHA256).Hash -eq $xrefHash) 'installed related-data file remained byte-identical throughout'
 Close-App $app
} finally {
 foreach($instance in $instances){
  if(!$instance.HasExited){$instance.Kill();$instance.WaitForExit()}
  $instance.Dispose()
 }
 if($desktop){$desktop.Dispose()}
 foreach($name in @('settings.ini','verse-lists.tsv')){
  $file=Join-Path $settingsDir $name
  if(Test-Path -LiteralPath $file -PathType Leaf){Remove-Item -LiteralPath $file}
 }
 foreach($dir in @($settingsDir,$profile)){
  if((Test-Path -LiteralPath $dir -PathType Container) -and !(Get-ChildItem -LiteralPath $dir -Force)){Remove-Item -LiteralPath $dir}
 }
}
"{0}/{1} isolated related/bulk reference UI checks passed." -f ($tests-$failures),$tests
if($failures){exit 1}
