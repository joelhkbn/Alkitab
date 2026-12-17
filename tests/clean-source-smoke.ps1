$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
$clone=Join-Path $root ('build\clean-source-'+[Guid]::NewGuid().ToString('N'))
$files=@('build-win.bat','BACA-DULU.txt','src\app.ico','src\app.rc','src\app.manifest','data\sample.tsv','data\NOTICES.txt')
$files+=@(Get-ChildItem -LiteralPath (Join-Path $root 'src') -File | Where-Object {$_.Extension -in '.cpp','.h','.hpp','.inl'} | ForEach-Object {Join-Path 'src' $_.Name})
$outfiles=@('build\Alkitab-Klasik.exe','build\main.obj','build\verse_card_render.obj','build\app.res','build\BACA-DULU.txt','build\data\sample.tsv','build\data\NOTICES.txt')
[void][IO.Directory]::CreateDirectory((Join-Path $clone 'src'))
[void][IO.Directory]::CreateDirectory((Join-Path $clone 'data'))
try {
 foreach($f in $files){Copy-Item -LiteralPath (Join-Path $root $f) -Destination (Join-Path $clone $f)}
 & (Join-Path $clone 'build-win.bat')
 if($LASTEXITCODE -ne 0){throw 'Demo-only source failed to build.'}
 $binary=Join-Path $clone 'build\Alkitab-Klasik.exe'
 $builtData=Join-Path $clone 'build\data'
 if(!(Test-Path -LiteralPath $binary -PathType Leaf)){throw 'Missing demo executable'}
 if(@(Get-ChildItem -LiteralPath $builtData -File -Filter '*.tsv').Name -ne 'sample.tsv' -or @(Get-ChildItem -LiteralPath $builtData -File -Filter '*.tsv').Count -ne 1){throw 'Unexpected corpus files in demo build'}
 foreach($notice in @('CROSSREFS-NOTICE.txt','AYT-HEADINGS-NOTICE.txt')){
  if(Test-Path -LiteralPath (Join-Path $builtData $notice)){throw "Unexpected optional notice in demo build: $notice"}
 }
 Add-Type -Path (Join-Path $PSScriptRoot 'BibleUiProbe.cs')
 $start=[Diagnostics.ProcessStartInfo]::new()
 $start.FileName=$binary
 $start.UseShellExecute=$false
 $start.WindowStyle=[Diagnostics.ProcessWindowStyle]::Hidden; $start.Arguments='--no-guide'
 $start.EnvironmentVariables['LOCALAPPDATA']=Join-Path $clone 'qa-profile'
 $p=[Diagnostics.Process]::Start($start)
 try {
  $found=$false
  for($i=0;$i-lt 30 -and !$found;$i++){
   Start-Sleep -Milliseconds 100
   if($p.HasExited){throw 'Demo failed to start'}
   foreach($w in [BibleUi]::Top([uint32]$p.Id)){
    foreach($c in [BibleUi]::Kids($w)){
     if([BibleUi]::GetDlgCtrlID($c) -eq 1017 -and [BibleUi]::Text($c) -match '^DEMO'){$found=$true;break}
    }
   }
  }
  if(!$found){throw 'Labelled demo edition not found'}
  Write-Output 'PASS source-only checkout builds and opens in labelled demo mode'
 } finally {
  if(!$p.HasExited){$p.Kill();$p.WaitForExit()}
  $p.Dispose()
 }
} finally {
 foreach($f in ($files+$outfiles)){
  $path=Join-Path $clone $f
  if(Test-Path -LiteralPath $path -PathType Leaf){Remove-Item -LiteralPath $path}
 }
 foreach($f in @('src','data','build\data','build')){
  $path=Join-Path $clone $f
  if((Test-Path -LiteralPath $path -PathType Container) -and !(Get-ChildItem -LiteralPath $path -Force)){Remove-Item -LiteralPath $path}
 }
 if((Test-Path -LiteralPath $clone -PathType Container) -and !(Get-ChildItem -LiteralPath $clone -Force)){Remove-Item -LiteralPath $clone}
}
