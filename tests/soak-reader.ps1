# Pass -Binary from an isolated extracted package if rebuilding in parallel; Windows keeps the running EXE in use.
param(
 [string]$Binary=(Join-Path (Split-Path -Parent $PSScriptRoot) 'build\Alkitab-Klasik.exe'),
 [ValidateRange(1,180)][int]$Rounds=18,
 [ValidateRange(1,60)][int]$DelaySeconds=10
)
$ErrorActionPreference='Stop'
Add-Type -Path (Join-Path $PSScriptRoot 'BibleUiProbe.cs')
Add-Type -Namespace ClassicSoak -Name Win -MemberDefinition '[System.Runtime.InteropServices.DllImport("user32.dll")] public static extern uint GetGuiResources(System.IntPtr process,uint flag);'
$path=(Resolve-Path -LiteralPath $Binary).Path
$profile=Join-Path ([IO.Path]::GetTempPath()) ('AlkitabReaderSoak-'+[Guid]::NewGuid().ToString('N'))
$info=[Diagnostics.ProcessStartInfo]::new()
$info.FileName=$path
$info.UseShellExecute=$false
$info.WindowStyle=[Diagnostics.ProcessWindowStyle]::Hidden; $info.Arguments='--no-guide'
$info.EnvironmentVariables['LOCALAPPDATA']=$profile
$p=[Diagnostics.Process]::Start($info)
try {
 $w=[IntPtr]::Zero
 $ctrl=@{}
 for($i=0;$i-lt 50 -and $w -eq [IntPtr]::Zero;$i++){
  Start-Sleep -Milliseconds 150
  if($p.HasExited){throw "App exited before soak began: $($p.ExitCode)"}
  foreach($win in [BibleUi]::Top([uint32]$p.Id)){
   if([BibleUi]::Text($win) -notmatch 'Alkitab'){continue}
   foreach($child in [BibleUi]::Kids($win)){
    $id=[BibleUi]::GetDlgCtrlID($child)
    if($id -gt 0){$ctrl[$id]=$child}
   }
   if($ctrl.ContainsKey(1001) -and $ctrl.ContainsKey(1017)){$w=$win;break}
  }
 }
 if($w -eq [IntPtr]::Zero){throw 'App window not found'}
 function Call([int]$id,[int]$notify=0){[void][BibleUi]::Send($w,0x111,($id -bor ($notify -shl 16)),[IntPtr]$ctrl[$id])}
 function Find([string]$query,[int]$id){
  [BibleUi]::SetText([IntPtr]$ctrl[1009],$query)
  Call $id
 }
 $names=@('AYT','AGS','WEB')
 $refs=@('Kej 1:3','Yoh 3:16','John 3:16')
 $terms=@('allah','kasih','love')
 $maxGdi=0; $maxUser=0; $maxPrivate=0
 $baseGdi=0;$baseUser=0
 $sum=0
 for($round=1;$round -le $Rounds;$round++){
  if($p.HasExited){throw "App exited on round $round"}
  for($e=0;$e -lt $names.Count;$e++){
   [void][BibleUi]::Send([IntPtr]$ctrl[1001],0x14E,$e,[IntPtr]::Zero)
   Call 1001 1
   if([BibleUi]::Text([IntPtr]$ctrl[1017]) -notmatch "^$($names[$e])"){throw "Edition switch failed: round $round / $($names[$e])"}
   Find $refs[$e] 1011
   if([BibleUi]::Text([IntPtr]$ctrl[1016]) -notmatch '^Dibuka'){throw "Reference failed: round $round / $($refs[$e])"}
   Find $terms[$e] 1014
   if([BibleUi]::Send([IntPtr]$ctrl[1015],0x18B,0,[IntPtr]::Zero) -le 0){throw "Results empty: round $round / $($terms[$e])"}
   Call 1018
   $sum+=3
  }
  $p.Refresh()
  $gdi=[ClassicSoak.Win]::GetGuiResources($p.Handle,0)
  $usr=[ClassicSoak.Win]::GetGuiResources($p.Handle,1)
  if(!$gdi -or !$usr){throw 'Could not sample native GUI resources.'}
  if($round -eq 1){$baseGdi=$gdi;$baseUser=$usr}
  if(($gdi-$baseGdi) -gt 8 -or ($usr-$baseUser) -gt 8){throw "Retained handle growth: round $round GDI=$gdi USER=$usr"}
  $maxGdi=[math]::Max($maxGdi,$gdi)
  $maxUser=[math]::Max($maxUser,$usr)
  $maxPrivate=[math]::Max($maxPrivate,[long]$p.PrivateMemorySize64)
  if($round -eq 1 -or $round -eq $Rounds -or ($round%5 -eq 0)){Write-Output "ROUND $round / $Rounds GDI=$gdi USER=$usr"}
  if($round -lt $Rounds){Start-Sleep -Seconds $DelaySeconds}
 }
 Write-Output "PASS $Rounds rounds, $sum edition/reference/search operations; GDI $baseGdi->$maxGdi->$gdi, USER $baseUser->$maxUser->$usr, peak private MiB $([math]::Round($maxPrivate/1MB,1))"
} finally {
 if(!$p.HasExited){$p.Kill();$p.WaitForExit()}
 $p.Dispose()
 $cfg=Join-Path $profile 'AlkitabKlasik'
 foreach($f in @((Join-Path $cfg 'settings.ini'))){if(Test-Path -LiteralPath $f -PathType Leaf){Remove-Item -LiteralPath $f}}
 foreach($dir in @($cfg,$profile)){
  if((Test-Path -LiteralPath $dir -PathType Container) -and !(Get-ChildItem -LiteralPath $dir -Force)){Remove-Item -LiteralPath $dir}
 }
}
