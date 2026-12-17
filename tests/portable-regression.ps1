param([string]$Archive = (Join-Path (Split-Path -Parent $PSScriptRoot) 'Alkitab-Klasik-Preview-0.1-Windows-x64.zip'))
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
 $start.WindowStyle=[Diagnostics.ProcessWindowStyle]::Hidden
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
} finally {
 $relative=@('Paket Unicode é\Alkitab-Klasik.exe','Paket Unicode é\BACA-DULU.txt','Paket Unicode é\data\ayt.tsv','Paket Unicode é\data\ags.tsv','Paket Unicode é\data\web.tsv','Paket Unicode é\data\NOTICES.txt','Paket Unicode é\data\sample.tsv','data\sample.tsv','Executable saja\Alkitab-Klasik.exe')
 foreach($f in $relative){$p=Join-Path $outer $f;if(Test-Path -LiteralPath $p -PathType Leaf){Remove-Item -LiteralPath $p}}
 foreach($p in @((Join-Path $portable 'data'),$portable,(Join-Path $outer 'data'),(Join-Path $outer 'Executable saja'),$outer,$dir)){
  if((Test-Path -LiteralPath $p -PathType Container) -and !(Get-ChildItem -LiteralPath $p -Force)){Remove-Item -LiteralPath $p}
 }
}
