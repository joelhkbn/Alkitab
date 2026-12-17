param([string]$Binary = (Join-Path (Join-Path $PSScriptRoot '..') 'build\Alkitab-Klasik.exe'))
$ErrorActionPreference='Stop'
Add-Type -Path (Join-Path $PSScriptRoot 'BibleUiProbe.cs')
$full = (Resolve-Path -LiteralPath $Binary).Path
$start = [Diagnostics.ProcessStartInfo]::new()
$start.FileName=$full
$start.UseShellExecute=$false
$testHome=Join-Path (Split-Path -Parent $full) ('qa-profile-'+[Guid]::NewGuid().ToString('N'))
$start.EnvironmentVariables['LOCALAPPDATA']=$testHome
$start.WindowStyle=[Diagnostics.ProcessWindowStyle]::Hidden; $start.Arguments='--no-guide'
$start.WorkingDirectory=[IO.Path]::GetTempPath()
$p=[Diagnostics.Process]::Start($start)
try {
 $h=[IntPtr]::Zero
 for($i=0;$i-lt 40;$i++) {
  Start-Sleep -Milliseconds 180
  if($p.HasExited) {throw "App exited early: $($p.ExitCode)"}
  foreach($w in [BibleUi]::Top([uint32]$p.Id)) {
   if(([BibleUi]::Text($w) -like '*Alkitab*') -and (([BibleUi]::Kids($w)).Count -gt 5)){$h=$w;break}
  }
  if($h -ne [IntPtr]::Zero){break}
 }
 if($h -eq [IntPtr]::Zero){throw 'Main window not found.'}
 $controls=[BibleUi]::Kids($h) | ForEach-Object {[PSCustomObject]@{ID=[BibleUi]::GetDlgCtrlID($_);Class=[BibleUi]::Kind($_);Text=[BibleUi]::Text($_);Handle=$_}}
 $controls | ForEach-Object { $x=($_.Text -replace '\s+',' '); if($x.Length -gt 140){$x=$x.Substring(0,140)}; '{0,-6} {1,-20} {2}' -f $_.ID,$_.Class,$x }

 function Control([int]$id) {
  $x=$controls | Where-Object ID -EQ $id | Select-Object -First 1
  if(!$x){throw "Control $id missing"}
  return [IntPtr]$x.Handle
 }
 function Assert([bool]$ok,[string]$label){
  if(!$ok){throw "FAIL $label. Status: $([BibleUi]::Text((Control 1016)))"}
  "PASS $label"
 }
 function Call([int]$id,[int]$notice=0){
  [void][BibleUi]::Send($h,0x111,($id -bor ($notice -shl 16)),(Control $id))
 }
 function Find([string]$q,[int]$id=1011) {
  [BibleUi]::SetText((Control 1009),$q)
  Call $id
 }
 $ed=Control 1001
 Assert (([BibleUi]::Send($ed,0x146,0,[IntPtr]::Zero)) -ge 3) 'all three editions listed'
 Assert (([BibleUi]::Text((Control 1017))) -match 'AYT') 'starts with AYT from app data outside current working directory'
 Find 'Yoh 3:16'
 Assert (([BibleUi]::Text((Control 1016))) -match 'AYT' -and ([BibleUi]::Text((Control 1016))) -match '3:16') 'reference jump Yoh 3:16'
 Find 'kasih' 1014
 Assert (([BibleUi]::Send((Control 1015),0x18B,0,[IntPtr]::Zero)) -gt 10) 'all-book text search returns matches'
 Call 1019
 Assert (([BibleUi]::Text((Control 1016))) -match 'AYT') 'open selected match in current edition'
 [void][BibleUi]::Send($ed,0x14E,1,[IntPtr]::Zero)
 Call 1001 1
 Assert (([BibleUi]::Text((Control 1017))) -match 'AGS') 'switch to AGS draft'
 Find 'Yoh 3:16'
 Assert (([BibleUi]::Text((Control 1016))) -match 'AGS') 'AGS reference stays in selected edition'
 [void][BibleUi]::Send($ed,0x14E,2,[IntPtr]::Zero)
 Call 1001 1
 Assert (([BibleUi]::Text((Control 1017))) -match 'WEB') 'switch to WEB'
 Find 'John 3:16'
 Assert (([BibleUi]::Text((Control 1016))) -match 'WEB' -and ([BibleUi]::Text((Control 1008))) -match 'God') 'English reference and verse text rendered'


 [void][BibleUi]::Send($ed,0x14E,0,[IntPtr]::Zero)
 Call 1001 1
 Find 'Zak 1:1'
 Assert (([BibleUi]::Text((Control 1016))) -match '1:1' -and ([BibleUi]::Text((Control 1016))) -match 'AYT') 'Zakharia alias'
 Find 'Kej 21:3'
 [void][BibleUi]::Send($ed,0x14E,1,[IntPtr]::Zero)
 Call 1001 1
 Assert (($controls | Where-Object {$_.Class -eq 'Static' -and ([BibleUi]::Text($_.Handle)) -match 'Matius 1$'} | Measure-Object).Count -ge 1) 'OT to AGS resets to Matius 1 rather than copying verse coordinates'

} finally {
 if(!$p.HasExited){$p.Kill();$p.WaitForExit()}
 $p.Dispose()
 $ini=Join-Path $testHome 'AlkitabKlasik\settings.ini'
 if(Test-Path -LiteralPath $ini) { Remove-Item -LiteralPath $ini }
 foreach($dir in @((Join-Path $testHome 'AlkitabKlasik'),$testHome)){
  if((Test-Path -LiteralPath $dir) -and !(Get-ChildItem -LiteralPath $dir -Force)){Remove-Item -LiteralPath $dir}
 }
}
