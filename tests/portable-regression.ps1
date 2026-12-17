param([string]$Archive = (Join-Path (Split-Path -Parent $PSScriptRoot) 'Alkitab-Klasik-Preview-0.1-Windows-x64.zip'),[switch]$ReferenceTools,[switch]$AytHeadings,[switch]$VerseCards)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
$dir=Join-Path $root ('build\qa-portable '+[Guid]::NewGuid().ToString('N'))
$outer=Join-Path $dir 'Induk'
$portable=Join-Path $outer 'Paket Unicode é'
$probe=Join-Path $PSScriptRoot 'BibleUiProbe.cs'
Add-Type -AssemblyName System.IO.Compression.FileSystem
[IO.Compression.ZipFile]::ExtractToDirectory((Resolve-Path -LiteralPath $Archive).Path,$portable)
try {
 & (Join-Path $PSScriptRoot 'ui-smoke.ps1') -Binary (Join-Path $portable 'Alkitab-Klasik.exe')
 if($ReferenceTools){
  foreach($suite in @('study-ui-smoke.ps1','related-references-ui-smoke.ps1')){
   $LASTEXITCODE=0
   & (Join-Path $PSScriptRoot $suite) -Binary (Join-Path $portable 'Alkitab-Klasik.exe')
   if($LASTEXITCODE -ne 0){throw "Portable suite failed: $suite ($LASTEXITCODE)"}
  }
 }
 if($AytHeadings){
  $LASTEXITCODE=0
  & (Join-Path $PSScriptRoot 'pericope-ui-smoke.ps1') -Binary (Join-Path $portable 'Alkitab-Klasik.exe')
  if($LASTEXITCODE -ne 0){throw "Portable pericope UI suite failed ($LASTEXITCODE)"}
 }
 if($VerseCards){
  $LASTEXITCODE=0
  & (Join-Path $PSScriptRoot 'verse-card-ui-smoke.ps1') -Binary (Join-Path $portable 'Alkitab-Klasik.exe')
  if($LASTEXITCODE -ne 0){throw "Portable verse-card UI suite failed ($LASTEXITCODE)"}
 }
 Add-Type -Path $probe
 $otherData=Join-Path $outer 'data'
 [void][IO.Directory]::CreateDirectory($otherData)
 Copy-Item -LiteralPath (Join-Path $portable 'data\sample.tsv') -Destination (Join-Path $otherData 'sample.tsv')
 $temp=Join-Path $outer 'Executable saja'
 [void][IO.Directory]::CreateDirectory($temp)
 $binary=Join-Path $temp 'Alkitab-Klasik.exe'
 Copy-Item -LiteralPath (Join-Path $portable 'Alkitab-Klasik.exe') -Destination $binary
 $start=[Diagnostics.ProcessStartInfo]::new()
 $start.FileName=$binary
 $start.UseShellExecute=$false
 $start.WindowStyle=[Diagnostics.ProcessWindowStyle]::Hidden; $start.Arguments='--no-guide'
 $start.EnvironmentVariables['LOCALAPPDATA']=Join-Path $dir 'qa-profile'
 $start.WorkingDirectory=$outer
 $p=[Diagnostics.Process]::Start($start)
 try {
  $status=''
  for($i=0;$i-lt 40 -and !$status;$i++){
   Start-Sleep -Milliseconds 150
   if($p.HasExited){throw 'App exited without a missing-data screen.'}
   foreach($w in [BibleUi]::Top([uint32]$p.Id)){
    foreach($c in [BibleUi]::Kids($w)){
     if([BibleUi]::GetDlgCtrlID($c) -eq 1017){$status=[BibleUi]::Text($c);break}
    }
   }
  }
  if($status -ne 'TANPA DATA'){throw "Portable app loaded another folder's content or did not start: '$status'"}
  Write-Output 'PASS package missing its own data will not silently use parent data'
 } finally {
  if(!$p.HasExited){$p.Kill();$p.WaitForExit()}
  $p.Dispose()
 }

 $corrupt=Join-Path $outer 'Edisi gagal'
 $corruptData=Join-Path $corrupt 'data'
 [void][IO.Directory]::CreateDirectory($corruptData)
 Copy-Item -LiteralPath (Join-Path $portable 'Alkitab-Klasik.exe') -Destination (Join-Path $corrupt 'Alkitab-Klasik.exe')
 Copy-Item -LiteralPath (Join-Path $portable 'data\ags.tsv') -Destination (Join-Path $corruptData 'ags.tsv')
 [IO.File]::WriteAllText((Join-Path $corruptData 'ayt.tsv'),"corrupt QA fixture", [Text.UTF8Encoding]::new($false))
 $start.FileName=Join-Path $corrupt 'Alkitab-Klasik.exe'
 $start.EnvironmentVariables['LOCALAPPDATA']=Join-Path $dir 'qa-corrupt-profile'
 $p=[Diagnostics.Process]::Start($start)
 try {
  $h=[IntPtr]::Zero;$a=[IntPtr]::Zero;$b=[IntPtr]::Zero
  for($i=0;$i-lt 40 -and $b -eq [IntPtr]::Zero;$i++){
   Start-Sleep -Milliseconds 150
   if($p.HasExited){throw 'App exited with corrupt preferred edition.'}
   foreach($w in [BibleUi]::Top([uint32]$p.Id)){
    foreach($c in [BibleUi]::Kids($w)){
     $id=[BibleUi]::GetDlgCtrlID($c)
     if($id -eq 1001){$a=$c}
     if($id -eq 1017){$b=$c;$h=$w}
    }
   }
  }
  if($b -eq [IntPtr]::Zero -or [BibleUi]::Text($b) -ne 'TANPA DATA'){throw 'Corrupt preferred edition must be clearly unavailable.'}
  if($a -eq [IntPtr]::Zero -or [BibleUi]::Send($a,0x146,0,[IntPtr]::Zero) -lt 2){throw 'Valid alternative edition is not available to select.'}
  [void][BibleUi]::Send($a,0x14E,1,[IntPtr]::Zero)
  [void][BibleUi]::Send($h,0x111,(1001 -bor (1 -shl 16)),$a)
  if([BibleUi]::Text($b) -notmatch '^AGS'){throw 'Explicit AGS selection did not recover.'}
  Write-Output 'PASS corrupt AYT stays unavailable and explicit valid AGS selection recovers'
 } finally {
  if(!$p.HasExited){$p.Kill();$p.WaitForExit()}
  $p.Dispose()
 }

} finally {
 function Remove-PortableTestArtifact([string]$file){
  if(!(Test-Path -LiteralPath $file -PathType Leaf)){return}
  for($attempt=0;$attempt -lt 12;$attempt++){
   try {Remove-Item -LiteralPath $file -ErrorAction Stop;return}
   catch {
    if(!(Test-Path -LiteralPath $file -PathType Leaf)){return}
    if($attempt -eq 11){Write-Warning "Temporary test file still busy: $([IO.Path]::GetFileName($file))";return}
    Start-Sleep -Milliseconds 150
   }
  }
 }
 $relative=@('Paket Unicode é\Alkitab-Klasik.exe','Paket Unicode é\BACA-DULU.txt','Paket Unicode é\data\ayt.tsv','Paket Unicode é\data\ags.tsv','Paket Unicode é\data\web.tsv','Paket Unicode é\data\NOTICES.txt','Paket Unicode é\data\sample.tsv','data\sample.tsv','Executable saja\Alkitab-Klasik.exe','Edisi gagal\Alkitab-Klasik.exe','Edisi gagal\data\ayt.tsv','Edisi gagal\data\ags.tsv')
 foreach($sidecar in @('crossrefs.tsv','CROSSREFS-NOTICE.txt','ayt-headings.tsv','AYT-HEADINGS-NOTICE.txt')){
  $sidecarPath=Join-Path (Join-Path $portable 'data') $sidecar
  Remove-PortableTestArtifact $sidecarPath
 }
 foreach($f in $relative){$p=Join-Path $outer $f;Remove-PortableTestArtifact $p}
 foreach($p in @((Join-Path $portable 'data'),$portable,(Join-Path $outer 'data'),(Join-Path $outer 'Executable saja'),(Join-Path $outer 'Edisi gagal\data'),(Join-Path $outer 'Edisi gagal'),$outer,$dir)){
  if((Test-Path -LiteralPath $p -PathType Container) -and !(Get-ChildItem -LiteralPath $p -Force)){Remove-Item -LiteralPath $p}
 }
}
