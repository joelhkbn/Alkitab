param([switch]$DemoOnly, [switch]$ReferenceTools, [switch]$AytHeadings, [switch]$VerseCards, [string]$PythonPath)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
$shell=[Diagnostics.Process]::GetCurrentProcess().MainModule.FileName
function Run([string]$Label,[scriptblock]$RunCommand) {
 Write-Output "=== $Label ==="
 & $RunCommand
 if($LASTEXITCODE -ne 0){throw "Failed: $Label ($LASTEXITCODE)"}
}
Push-Location -LiteralPath $root
try {
 Run 'Reader core' {& .\tests\test-reader.bat}
 if(!$DemoOnly){
  Run 'Build Windows' {& .\build-win.bat}
  Run 'Startup guide' {& $shell -NoProfile -File .\tests\startup-guide-smoke.ps1}
  Run 'Native parable collection' {& $shell -NoProfile -File .\tests\parables-smoke.ps1}
  Run 'Study library and reader context' {& $shell -NoProfile -File .\tests\study-library-smoke.ps1}
  Run 'Historical atlas' {& $shell -NoProfile -File .\tests\atlas-smoke.ps1}
  Run 'Atlas story popups' {& $shell -NoProfile -File .\tests\atlas-context-smoke.ps1}
  $galleryManifest=Join-Path $root 'build\data\atlas-context\gallery.tsv'
  if(Test-Path -LiteralPath $galleryManifest -PathType Leaf){
   $galleryArgs=@()
   if(Select-String -LiteralPath $galleryManifest -Pattern '^rasul-' -Quiet){$galleryArgs+='-RequireActs'}
   if(Select-String -LiteralPath $galleryManifest -Pattern '^keluaran-' -Quiet){$galleryArgs+='-RequireExodus'}
   Run 'Atlas image galleries' {& $shell -NoProfile -File .\tests\atlas-gallery-smoke.ps1 @galleryArgs}
  }
  Run 'Pinned corpora' {& .\tests\test-editions.bat}
  Run 'Study tools data' {& .\tests\test-study-data.bat}
  if($VerseCards){Run 'Verse-card PNG encoding' {& .\tests\test-card-renderer.bat}}
  $archive=Join-Path $root 'build\Alkitab-Klasik-QA.zip'
  Run 'Package integrity' {& $shell -NoProfile -File .\tests\package-smoke.ps1}
  $pkgArgs=@()
  $nativeArgs=@()
  if($ReferenceTools){$pkgArgs+='-RequireCrossReferences';$nativeArgs+='-ReferenceTools'}
  if($AytHeadings){$pkgArgs+='-RequireAytHeadings';$nativeArgs+='-AytHeadings'}
  if($VerseCards){$nativeArgs+='-VerseCards'}
  Run 'Package for native smoke' {& $shell -NoProfile -File .\package-preview.ps1 -OutputPath $archive @pkgArgs}
  Run 'Native UI from portable package' {& $shell -NoProfile -File .\tests\portable-regression.ps1 -Archive $archive @nativeArgs}
  Run 'Native reader UX' {& $shell -NoProfile -File .\tests\ui-ux-extra.ps1}
  Run 'Window geometry' {& $shell -NoProfile -File .\tests\geometry-smoke.ps1}
  Run 'Optional reading mode' {& $shell -NoProfile -File .\tests\read-mode-smoke.ps1}
  Run 'Persistent bookmarks' {& $shell -NoProfile -File .\tests\bookmark-smoke.ps1}
  Run 'Per-edition reading history' {& $shell -NoProfile -File .\tests\history-smoke.ps1}
  Run 'Keyboard labels and focus' {& $shell -NoProfile -File .\tests\keyboard-focus-smoke.ps1}
  Run 'Exact verse with viewport context' {& $shell -NoProfile -File .\tests\verse-context-smoke.ps1}
  Run 'Windows session-end message simulation' {& $shell -NoProfile -File .\tests\reader-lifecycle-smoke.ps1}
 } else { Run 'Clean source demo build' {& $shell -NoProfile -File .\tests\clean-source-smoke.ps1} }
 $runtime=$null
 $pyArgs=@()
 if($PythonPath){
  $runtime=(Resolve-Path -LiteralPath $PythonPath).Path
  & $runtime -c 'import sys; sys.exit(sys.version_info < (3,10))'
  if($LASTEXITCODE -ne 0) {throw 'Specified Python must be at least 3.10.'}
 } else {
  foreach($name in @('py','python')){
   $exe=Get-Command $name -ErrorAction SilentlyContinue | Select-Object -First 1
   if(!$exe){continue}
   $tryArgs=@()
   if($name -eq 'py'){$tryArgs=@('-3')}
   try {
    & $exe.Source @tryArgs -c 'import sys; sys.exit(sys.version_info < (3,10))' 2>$null
    if($LASTEXITCODE -eq 0){$runtime=$exe.Source;$pyArgs=$tryArgs;break}
   } catch { continue }
  }
 }
 if($runtime){Run 'Importer fixtures' {& $runtime @pyArgs -B .\tests\test_prepare_editions.py -v}}
 else {Write-Output 'Python 3.10+ not available: use -PythonPath to run importer fixtures.'}
} finally {Pop-Location}
