param([string]$BuildDir = (Join-Path (Split-Path -Parent $PSScriptRoot) 'build'))
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
$scenario=Join-Path $root ('build\package-qa-é '+[Guid]::NewGuid().ToString('N'))
$inputDir=Join-Path $scenario 'source'
$out=Join-Path $scenario 'checked ZIP.zip'
$expected=@('Alkitab-Klasik.exe','BACA-DULU.txt','data\ayt.tsv','data\ags.tsv','data\web.tsv','data\NOTICES.txt','data\sample.tsv')
[void][IO.Directory]::CreateDirectory((Join-Path $inputDir 'data'))
try {
 foreach($f in $expected){
  Copy-Item -LiteralPath (Join-Path $BuildDir $f) -Destination (Join-Path $inputDir $f)
 }
 $p=Join-Path $root 'package-preview.ps1'
 & $p -BuildDir $inputDir -OutputPath $out | Out-Null
 & $p -BuildDir $inputDir -OutputPath $out | Out-Null
 $good=(Get-FileHash -LiteralPath $out).Hash
 Write-Output 'PASS valid archive created and replaced safely under Unicode path'
 Add-Content -LiteralPath (Join-Path $inputDir 'data\ayt.tsv') -Value 'intentionally corrupt QA row'
 $rejected=$false
 try {& $p -BuildDir $inputDir -OutputPath $out | Out-Null}
 catch {if($_.Exception.Message -notmatch 'checksum mismatch'){throw};$rejected=$true}
 if(!$rejected -or (Get-FileHash -LiteralPath $out).Hash -ne $good){throw 'Packaging changed an existing valid archive on failed validation.'}
 if(@(Get-ChildItem -LiteralPath $scenario -File -Filter '*.tmp-*').Count){throw 'Unfinished archive escaped cleanup.'}
 Write-Output 'PASS modified corpus rejected; existing ZIP preserved'
 Remove-Item -LiteralPath (Join-Path $inputDir 'data\ags.tsv')
 $rejected=$false
 try {& $p -BuildDir $inputDir -OutputPath $out | Out-Null}
 catch {if($_.Exception.Message -notmatch 'Missing required release file'){throw};$rejected=$true}
 if(!$rejected -or (Get-FileHash -LiteralPath $out).Hash -ne $good){throw 'Incomplete package was not safely rejected.'}
 Write-Output 'PASS missing edition rejected and last valid ZIP preserved'
} finally {
 foreach($f in $expected){$path=Join-Path $inputDir $f;if(Test-Path -LiteralPath $path -PathType Leaf){Remove-Item -LiteralPath $path}}
 if(Test-Path -LiteralPath $out -PathType Leaf){Remove-Item -LiteralPath $out}
 foreach($p in @((Join-Path $inputDir 'data'),$inputDir,$scenario)){
  if((Test-Path -LiteralPath $p -PathType Container) -and !(Get-ChildItem -LiteralPath $p -Force)){Remove-Item -LiteralPath $p}
 }
}
