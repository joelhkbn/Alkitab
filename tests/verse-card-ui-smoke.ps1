param([string]$Binary=(Join-Path $PSScriptRoot '..\build\Alkitab-Klasik.exe'), [string]$SaveSamplesDirectory, [string]$CaptureDirectory)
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

public sealed class BibleVerseCardDesktop : IDisposable {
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
 [StructLayout(LayoutKind.Sequential)] struct Rect { public int Left, Top, Right, Bottom; }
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
 [DllImport("user32.dll")] static extern bool GetWindowRect(IntPtr w,out Rect r);
 [DllImport("user32.dll",SetLastError=true)] static extern bool PrintWindow(IntPtr hwnd,IntPtr dc,uint flags);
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

 public BibleVerseCardDesktop() {
  desktopName="Ecun-Card-QA-"+Guid.NewGuid().ToString("N");
  desktopSpec=desktopName;
  desktop=CreateDesktopW(desktopName,IntPtr.Zero,IntPtr.Zero,0,0xc7,IntPtr.Zero);
  if(desktop!=IntPtr.Zero) return;
  int oldError=Marshal.GetLastWin32Error();
  // The runner may lack desktop-creation rights in its inherited station. A newly
  // created station is noninteractive; only this process is attached to it.
  string stationName="Ecun-Card-Station-"+Guid.NewGuid().ToString("N");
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
 public Process Launch(string exe,string profile, bool skipGuide=true) {
  string sys=Environment.GetEnvironmentVariable("SystemRoot");
  string temp=System.IO.Path.GetTempPath();
  string env="LOCALAPPDATA="+profile+"\0SystemRoot="+sys+"\0TEMP="+temp+"\0TMP="+temp+"\0WINDIR="+sys+"\0\0";
  IntPtr memory=Marshal.StringToHGlobalUni(env);
  try {
   var info=new Startup(); info.size=(uint)Marshal.SizeOf(typeof(Startup));
   info.desktop=desktopSpec; info.flags=1; info.show=5;
   ProcessInfo result;
   if(!CreateProcessW(exe,new StringBuilder("\""+exe+"\""+(skipGuide ? " --no-guide" : "")),IntPtr.Zero,IntPtr.Zero,false,0x400,memory,temp,ref info,out result))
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
 public int Id(IntPtr w) {return Within(() => GetDlgCtrlID(w));}
 public int[] Extent(IntPtr w) {
  return Within(() => { Rect r; if(!GetWindowRect(w,out r))throw new Exception("Cannot determine isolated window rectangle");
   return new int[]{r.Right-r.Left,r.Bottom-r.Top}; });
 }
 public void Print(IntPtr w,IntPtr dc) {
  Within(() => {
   if(!PrintWindow(w,dc,2)&&!PrintWindow(w,dc,0))throw new Win32Exception(Marshal.GetLastWin32Error(),"PrintWindow on isolated test app");
   return 0;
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
$profile=Join-Path ([IO.Path]::GetTempPath()) ('qa-verse-card-'+[Guid]::NewGuid().ToString('N'))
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
 $w=Wait-Panel $app $title
 if($w -ne [IntPtr]::Zero){return $w}
 throw "Expected '$title' did not appear. Reader status: $(Status $app)"
}
function Wait-Panel($app,[string]$title,[int]$tries=75){
 foreach($n in 1..$tries){
  foreach($w in $desktop.Windows($app.Process.Id)){
   if($desktop.Kind($w) -eq '#32770' -and $desktop.Text($w) -ceq $title){return $w}
  }
  if($app.Process.HasExited){throw "App stopped while opening isolated test panel '$title'."}
  Start-Sleep -Milliseconds 90
 }
 return [IntPtr]::Zero
}
# Native menu navigation uses only the app-owned test HWND, never global inputs.
function Activate-ContextCard($app,[string]$label){
 $menu=[IntPtr]::Zero
 foreach($n in 1..25){
  $menu=@($desktop.Windows($app.Process.Id) | Where-Object {$desktop.Kind($_) -eq '#32768'}) | Select-Object -First 1
  if($menu){break}
  Start-Sleep -Milliseconds 70
 }
 if(!$menu){throw "$label did not open a native popup."}
 Check ($menu -ne [IntPtr]::Zero) "$label opens a native popup" | Out-Host
 $desktop.Post($app.Window,0x102,0x6b,[IntPtr]::Zero) # WM_CHAR k invokes &Kartu.
 $panel=Wait-Panel $app 'Buat Kartu Ayat' 25
 if($panel -eq [IntPtr]::Zero){
  $desktop.Post($app.Window,0x1f,0,[IntPtr]::Zero)
  throw "$label menu item did not open Kartu Ayat."
 }
 return $panel
}
function Verse-ClientPoint([IntPtr]$reader,[string]$number){
 $body=$desktop.Text($reader).Replace("`r`n","`r").Replace("`n","`r")
 $marker="`r$number  "
 $index=$body.IndexOf($marker,[StringComparison]::Ordinal)
 if($index -lt 0){throw "Verse $number not found for pointer test."}
 # Rich Edit 3+ supports backward-compatible packed client coords from the Rich Edit 2 form.
 $xy=$desktop.Send($reader,0xd6,$index+$marker.Length+1,[IntPtr]::Zero)
 $x=$xy -band 0xffff
 $y=($xy -shr 16) -band 0xffff
 $extent=$desktop.Extent($reader)
 if($x -ge ($extent[0]-2) -or $y -ge ($extent[1]-4)){throw "Verse $number not visible at test coordinates ($x,$y)."}
 [IntPtr]((($y+3) -shl 16) -bor ($x+1))
}

function Save-WindowCapture([IntPtr]$window,[string]$path){
 if(Test-Path -LiteralPath $path){throw "Will not overwrite screenshot: $path"}
 $extent=$desktop.Extent($window)
 if($extent[0] -lt 40 -or $extent[1] -lt 40 -or $extent[0] -gt 4000 -or $extent[1] -gt 4000){
  throw "Unusable test window extent $($extent -join ' x ')"
 }
 $bitmap=[Drawing.Bitmap]::new($extent[0],$extent[1])
 $g=[Drawing.Graphics]::FromImage($bitmap)
 try {
  $dc=$g.GetHdc()
  try {$desktop.Print($window,$dc)} finally {$g.ReleaseHdc($dc)}
  $colors=[Collections.Generic.HashSet[int]]::new()
  for($x=8;$x -lt $bitmap.Width;$x+=13){
   for($y=8;$y -lt $bitmap.Height;$y+=13){
    [void]$colors.Add($bitmap.GetPixel($x,$y).ToArgb())
   }
  }
  if($colors.Count -lt 4){throw "PrintWindow produced a blank capture: $path"}
  $bitmap.Save($path,[Drawing.Imaging.ImageFormat]::Png)
 } finally {$g.Dispose();$bitmap.Dispose()}
}
function Dialog-Labels([IntPtr]$window){
 ($desktop.Children($window) | Where-Object {$desktop.Kind($_) -eq 'Static'} |
  ForEach-Object {$desktop.Text($_)}) -join ' '
}
function Click([IntPtr]$window,[int]$id){
 [void]$desktop.Send($window,0x111,$id,(Control $window $id))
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

function Select-Combo([IntPtr]$window,[int]$id,[int]$index){
 $combo=Control $window $id
 [void]$desktop.Send($combo,0x14e,$index,[IntPtr]::Zero)
 [void]$desktop.Send($window,0x111,($id -bor (1 -shl 16)),$combo)
}
function Edit-Size([IntPtr]$panel,[int]$id,[string]$value){
 $control=Control $panel $id
 $desktop.WriteText($control,$value)
 [void]$desktop.Send($panel,0x111,($id -bor (0x300 -shl 16)),$control)
}
function Export-Enabled([IntPtr]$panel){$desktop.Enabled((Control $panel 2175))}
function Shares-Enabled([IntPtr]$panel,[bool]$expected){
 foreach($id in 2186,2187,2188){if($desktop.Enabled((Control $panel $id)) -ne $expected){return $false}}
 return $true
}
function Card-Status([IntPtr]$panel){$desktop.Text((Control $panel 2176))}
function Check-Size([IntPtr]$panel,[int]$w,[int]$h,[string]$label){
 $pattern='(?<!\d)'+$w+'\s*[x×]\s*'+$h+'\s*piksel'
 $labels=Dialog-Labels $panel
 Check ($labels -match $pattern) "$label (native size label $w by $h)"
 if($labels -notmatch $pattern){ Write-Output "  actual labels: $labels" }
}
function Open-Card($app){Open-Panel $app 1155 'Buat Kartu Ayat'}
# Exercise the native Save dialog only when a new sample output directory was
# explicitly supplied for this isolated run. Never writes to the real profile.
function Save-CardSample($app,[IntPtr]$panel,[string]$path,[int]$expectedWidth=1080,[int]$expectedHeight=1920) {
 if(Test-Path -LiteralPath $path){throw 'Cannot replace an existing QA image.'}
 $desktop.Post($panel,0x111,2175,(Control $panel 2175))
 $picker=[IntPtr]::Zero
 for($page=1;$page -le 60 -and $picker -eq [IntPtr]::Zero;$page++){
  foreach($w in $desktop.Windows($app.Process.Id)){
   if($w -ne $panel -and $desktop.Kind($w) -eq '#32770' -and
      $desktop.Text($w) -ceq 'Simpan kartu ayat sebagai PNG'){$picker=$w;break;}
  }
  if($picker -eq [IntPtr]::Zero){Start-Sleep -Milliseconds 100}
 }
 if($picker -eq [IntPtr]::Zero){throw 'Cannot find the isolated Save PNG dialog.'}
 $filename=$null
 for($n=0;$n -lt 25 -and !$filename; $n++){
  $box=$desktop.Child($picker,1148) # Common-dialog filename combo (cmb13/ComboBoxEx32).
  if($box -ne [IntPtr]::Zero){
   $filename=@($desktop.Children($box) | Where-Object {$desktop.Kind($_) -eq 'Edit'}) | Select-Object -First 1
  }
  if(!$filename){
   $filename=@($desktop.Children($picker) | Where-Object {$desktop.Kind($_) -eq 'Edit' -and $desktop.Text($_) -like 'Kartu Ayat - *'}) | Select-Object -First 1
  }
  if(!$filename){Start-Sleep -Milliseconds 80}
 }
 if(!$filename){
  $shape=($desktop.Children($picker) | ForEach-Object {($desktop.Kind($_))+":"+($desktop.Id($_))}) -join ", "
  throw ('Cannot find the isolated filename field; controls: '+$shape)
 }
 $desktop.WriteText($filename,$path)
 $desktop.Post($picker,0x111,1,(Control $picker 1))
 for($page=1;$page -le 70;$page++){
  if((Test-Path -LiteralPath $path -PathType Leaf) -and (Card-Status $panel) -match 'Kartu ayat disimpan:'){break}
  Start-Sleep -Milliseconds 90
 }
 $header=[IO.File]::ReadAllBytes($path)
 Check ($header.Length -gt 24 -and $header[0] -eq 137 -and $header[1] -eq 80 -and
        (($header[16] -shl 24)+($header[17] -shl 16)+([int]$header[18] -shl 8)+$header[19]) -eq $expectedWidth -and
        (($header[20] -shl 24)+($header[21] -shl 16)+([int]$header[22] -shl 8)+$header[23]) -eq $expectedHeight -and
        (Card-Status $panel) -match 'Kartu ayat disimpan:') "native Save PNG exports to the selected $expectedWidth x $expectedHeight destination"
}

function Select-ReaderSpan($app,[string]$start,[string]$end=$start){
 $control=Control $app.Window 1008
 $content=$desktop.Text($control).Replace("`r`n","`r").Replace("`n","`r")
 $first=$content.IndexOf($start,[StringComparison]::Ordinal)
 if($first -lt 0){throw "Reader start span missing: $start"}
 $last=$content.IndexOf($end,$first,[StringComparison]::Ordinal)
 if($last -lt 0){throw "Reader end span missing: $end"}
 [void]$desktop.Send($control,0xb1,$first,[IntPtr]($last+$end.Length))
}

try {
 if(!(Test-Path -LiteralPath (Join-Path $dataDir 'ayt-headings.tsv') -PathType Leaf)){throw 'This package smoke needs the official AYT pericope sidecar.'}
 $desktop=[BibleVerseCardDesktop]::new()
 $app=Start-Isolated
 Find-Passage $app 'Yoh 3:16'
 $reader=Control $app.Window 1008
 $originalText=$desktop.Text($reader)
 $originalStatus=Status $app
 $quickTool=Control $app.Window 1107
 Check (($desktop.Kind($quickTool) -eq 'Button') -and $desktop.Enabled($quickTool) -and
        ($desktop.Text($quickTool) -match 'Kartu Ayat')) 'toolbar button has accessible Kartu Ayat name'
 if($CaptureDirectory){
  Add-Type -AssemblyName System.Drawing
  $captures=$ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($CaptureDirectory)
  if(Test-Path -LiteralPath $captures){throw 'Choose a new directory for isolated UI screenshots.'}
  [void][IO.Directory]::CreateDirectory($captures)
  Save-WindowCapture $app.Window (Join-Path $captures 'Alkitab-Klasik-Toolbar.png')
 }
 $desktop.Post($quickTool,0xf5,0,[IntPtr]::Zero) # BM_CLICK, only in the private desktop.
 $panel=Wait-Panel $app 'Buat Kartu Ayat'
 if($panel -eq [IntPtr]::Zero){throw 'Native Kartu Ayat toolbar click did not open its panel.'}
 Check ($panel -ne [IntPtr]::Zero) 'native toolbar click opens Kartu Ayat with an immediate preview'
 if($CaptureDirectory){
  Save-WindowCapture $panel (Join-Path $captures 'Alkitab-Klasik-Kartu-Ayat.png')
 }
 Check ((Dialog-Labels $panel) -match 'Yohanes 3:16\s*·\s*AYT') 'current verse makes a card with exact source edition'
 Check-Size $panel 1080 1920 'default 9:16'
 Check ($desktop.Text((Control $panel 2171)) -ceq 'Sketsa') 'default card uses Sketsa, independent of reader colors'
 Check ((Export-Enabled $panel) -and (Card-Status $panel) -match 'Pratinjau siap') 'default preview is ready (does not export)'
 $presets=@(
  @('16:9',1920,1080),@('9:16',1080,1920),@('1:1',1080,1080),
  @('3:4',1080,1440),@('4:3',1440,1080),@('4:5',1080,1350))
 for($i=0;$i -lt $presets.Count;$i++){
  $entry=$presets[$i]
  $ratioId=2180+$i
  $desktop.Post((Control $panel $ratioId),0xf5,0,[IntPtr]::Zero)
  foreach($attempt in 1..25){
   if($desktop.Send((Control $panel 2170),0x147,0,[IntPtr]::Zero) -eq $i){break}
   Start-Sleep -Milliseconds 70
  }
  Check ($desktop.Send((Control $panel 2170),0x147,0,[IntPtr]::Zero) -eq $i) "quick ratio $($entry[0]) synchronizes size selector"
  Check-Size $panel $entry[1] $entry[2] "quick ratio $($entry[0])"
  Check ((Export-Enabled $panel) -and (Card-Status $panel) -match 'Pratinjau siap') "quick ratio $($entry[0]) refreshes without extra clicks"
 }
 foreach($i in 0..1){
  Select-Combo $panel 2171 $i
  Check ((Export-Enabled $panel) -and ($desktop.Text((Control $panel 2171)) -ceq @('Terang','Klasik')[$i])) 'prior theme still works without manual refresh'
 }
 Select-Combo $panel 2171 2
 Check ((Export-Enabled $panel) -and (Card-Status $panel) -match 'Pratinjau siap') 'theme refreshes PNG immediately without opening the file dialog'

 Select-Combo $panel 2171 3
 Click $panel 2174
 Check ((Export-Enabled $panel) -and $desktop.Text((Control $panel 2171)) -ceq 'Sketsa') 'Sketsa is reselectable'
 $themeNames=@('Kertas Lawas','Catatan Stabilo','Serif Editorial','Ilustrasi Hangat','Buku Spiral')
 for($theme=0;$theme -lt $themeNames.Count;$theme++){
  Select-Combo $panel 2171 ($theme+4)
  Check (($desktop.Text((Control $panel 2171)) -ceq $themeNames[$theme]) -and
         (Export-Enabled $panel) -and (Card-Status $panel) -match 'Pratinjau siap') "$($themeNames[$theme]) updates immediately from the same verse"
 }
 Select-Combo $panel 2170 6
 Check ($desktop.Enabled((Control $panel 2172)) -and $desktop.Enabled((Control $panel 2173))) 'custom ratio exposes enabled inputs'
 Edit-Size $panel 2172 '0'
 Edit-Size $panel 2173 '5'
 Check (!(Export-Enabled $panel) -and (Shares-Enabled $panel $false)) 'invalid custom edits disable export and sharing immediately'
 Click $panel 2174
 Check (!(Export-Enabled $panel) -and (Shares-Enabled $panel $false) -and
        (Card-Status $panel) -notmatch 'Pratinjau siap') 'invalid custom ratio cannot export/share a stale image'
 Edit-Size $panel 2172 '7'
 Click $panel 2174
 $ratioLabel=Dialog-Labels $panel
 $ratioDims=[regex]::Match($ratioLabel,'(?<!\d)(\d+)\s*[x×]\s*(\d+)\s*piksel')
 Check ((Export-Enabled $panel) -and $ratioDims.Success -and ([math]::Abs([int]$ratioDims.Groups[1].Value * 5 - [int]$ratioDims.Groups[2].Value * 7) -le 7)) 'valid custom ratio yields a proportional, ready image'

 Select-Combo $panel 2170 7
 Edit-Size $panel 2172 '9999'
 Edit-Size $panel 2173 '800'
 Click $panel 2174
 Check (!(Export-Enabled $panel) -and (Card-Status $panel) -notmatch 'Pratinjau siap') 'oversize custom pixels rejected'
 Edit-Size $panel 2172 '1024'
 foreach($attempt in 1..45){
  if((Export-Enabled $panel) -and (Shares-Enabled $panel $true)){break}
  Start-Sleep -Milliseconds 70
 }
 Check-Size $panel 1024 800 'explicit custom pixels'
 Check ((Export-Enabled $panel) -and (Shares-Enabled $panel $true)) 'stable valid dimensions refresh and enable PNG and all share controls'
 Close-Panel $app $panel
 Check (($desktop.Text($reader) -ceq $originalText) -and ((Status $app) -ceq $originalStatus)) 'closing card leaves actual current passage and body unchanged'

 Find-Passage $app 'Yoh 3:21-23'
 Select-ReaderSpan $app ("`r21  ") ("`r23  ")
 $selectionBefore=$desktop.Send($reader,0xb0,0,[IntPtr]::Zero) # EM_GETSEL packed form, test chapter < 64K.
 $desktop.Post($quickTool,0xf5,0,[IntPtr]::Zero)
 $panel=Wait-Panel $app 'Buat Kartu Ayat'
 if($panel -eq [IntPtr]::Zero){throw 'Toolbar did not open card for selected passage.'}
 Check ((Dialog-Labels $panel) -match 'Yohanes 3:21[–-]23\s*·\s*AYT') 'toolbar preserves selected endpoints even across a pericope'
 Close-Panel $app $panel
 Check ($desktop.Send($reader,0xb0,0,[IntPtr]::Zero) -eq $selectionBefore) 'closing toolbar card preserves exact reader selection'

 $desktop.Post($reader,0x7b,$reader.ToInt32(),[IntPtr](-1)) # WM_CONTEXTMENU keyboard invocation.
 $panel=Activate-ContextCard $app 'reader keyboard context'
 Check ((Dialog-Labels $panel) -match 'Yohanes 3:21[–-]23\s*·\s*AYT') 'keyboard context action uses exact selected verse endpoints'
 Close-Panel $app $panel

 foreach($case in @(@('22','Yohanes 3:21[–-]23','right-click inside the selection uses the selected range'),
                     @('20','Yohanes 3:20','right-click outside the selection uses the clicked verse'))){
  $point=Verse-ClientPoint $reader $case[0]
  $desktop.Post($reader,0x204,2,$point) # WM_RBUTTONDOWN, MK_RBUTTON.
  $desktop.Post($reader,0x205,0,$point) # WM_RBUTTONUP; production subclass opens the context menu.
  $panel=Activate-ContextCard $app ('pointer context on verse '+$case[0])
  Check ((Dialog-Labels $panel) -match ($case[1]+'\s*·\s*AYT')) $case[2]
  Close-Panel $app $panel
  Check ($desktop.Send($reader,0xb0,0,[IntPtr]::Zero) -eq $selectionBefore) ('right-clicking verse '+$case[0]+' preserves the exact reader selection')
 }
 [void]$desktop.Send($reader,0xb1,($selectionBefore -band 0xffff),[IntPtr]($selectionBefore -band 0xffff))
 $point=Verse-ClientPoint $reader '20'
 $desktop.Post($reader,0x204,2,$point)
 $desktop.Post($reader,0x205,0,$point)
 $panel=Activate-ContextCard $app 'pointer context with no active highlight'
 Check ((Dialog-Labels $panel) -match 'Yohanes 3:20\s*·\s*AYT') 'right-click with no active highlight uses the clicked verse'
 Close-Panel $app $panel

 Select-ReaderSpan $app 'Yohanes Bersaksi tentang Yesus'
 $desktop.Post($app.Window,0x111,1155,[IntPtr]::Zero)
 foreach($attempt in 1..30){
  if((Status $app) -match 'Sorot teks ayat, bukan judul perikop'){break}
  Start-Sleep -Milliseconds 60
 }
 $cardModal=@($desktop.Windows($app.Process.Id) | Where-Object {$desktop.Kind($_) -eq '#32770' -and $desktop.Text($_) -ceq 'Buat Kartu Ayat'})
 Check ($cardModal.Count -eq 0 -and (Status $app) -match 'Sorot teks ayat, bukan judul perikop') 'heading-only selected text is rejected without opening a dialog'

 if($SaveSamplesDirectory){
  $samples=$ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($SaveSamplesDirectory)
  if(Test-Path -LiteralPath $samples){throw 'Choose a new directory for native save fixtures.'}
  [void][IO.Directory]::CreateDirectory($samples)
  Find-Passage $app 'Amsal 23:18'
  $allThemes=@('Terang','Klasik','Malam','Sketsa')+$themeNames
  foreach($t in 7,8,3,4,5,6,0,1,2){
   $panel=Open-Card $app
   Select-Combo $panel 2171 $t
   Click $panel 2174
   $prefix=($allThemes[$t].Replace(' ','-'))+'-Amsal-23-18-AYT-'
   Save-CardSample $app $panel (Join-Path $samples ($prefix+'1080x1920.png'))
   if($t -ge 7){
    Select-Combo $panel 2170 0
    Click $panel 2174
    Save-CardSample $app $panel (Join-Path $samples ($prefix+'1920x1080.png')) 1920 1080
   }
   Close-Panel $app $panel
  }
 }

 Switch-Edition $app 1 'AGS'
 Find-Passage $app 'Mat 17:20-22'
 $panel=Open-Card $app
 Check ((Dialog-Labels $panel) -match 'Matius 17:20[–-]22\s*·\s*AGS') 'sparse AGS range label retains requested actual endpoints and edition'
 Close-Panel $app $panel
 Close-App $app
} finally {
 foreach($instance in $instances){
  if(!$instance.HasExited){$instance.Kill();$instance.WaitForExit()}
  $instance.Dispose()
 }
 if($desktop){$desktop.Dispose()}
 $settings=Join-Path $settingsDir 'settings.ini'
 if(Test-Path -LiteralPath $settings -PathType Leaf){Remove-Item -LiteralPath $settings}
 foreach($dir in @($settingsDir,$profile)){
  if((Test-Path -LiteralPath $dir -PathType Container) -and !(Get-ChildItem -LiteralPath $dir -Force)){Remove-Item -LiteralPath $dir}
 }
}
"{0}/{1} isolated verse-card UI checks passed." -f ($tests-$failures),$tests
if($failures){exit 1}