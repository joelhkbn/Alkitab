$ErrorActionPreference = 'Stop'
$root = $PSScriptRoot
$out = Join-Path $root 'Alkitab-Klasik-Preview-0.1-Windows-x64.zip'
$source = Join-Path $root 'build'
$entries = @('Alkitab-Klasik.exe','BACA-DULU.txt','data\ayt.tsv','data\ags.tsv','data\web.tsv','data\NOTICES.txt','data\sample.tsv')
foreach($file in $entries) {
 $path = Join-Path $source $file
 if(!(Test-Path -LiteralPath $path -PathType Leaf)) {throw "Missing required release file: $file"}
 if((Get-Item -LiteralPath $path).Length -eq 0) {throw "Empty release file: $file"}
}
Add-Type -AssemblyName System.IO.Compression
Add-Type -AssemblyName System.IO.Compression.FileSystem
$stream=[IO.File]::Open($out,[IO.FileMode]::Create,[IO.FileAccess]::ReadWrite)
try {
 $zip=[IO.Compression.ZipArchive]::new($stream,[IO.Compression.ZipArchiveMode]::Create,$true)
 try {
  foreach($file in $entries) {
   [void][IO.Compression.ZipFileExtensions]::CreateEntryFromFile($zip,(Join-Path $source $file),$file.Replace('\','/'),[IO.Compression.CompressionLevel]::Optimal)
  }
 } finally {$zip.Dispose()}
} finally {$stream.Dispose()}
$zip=[IO.Compression.ZipFile]::OpenRead($out)
try {
 $actual=@($zip.Entries | ForEach-Object FullName)
 if($actual.Count -ne $entries.Count -or (Compare-Object $actual @($entries.ForEach({$_.Replace('\','/')})))) {throw 'Archive contents mismatch'}
} finally {$zip.Dispose()}
Get-Item -LiteralPath $out | Select-Object Name,Length
Get-FileHash -LiteralPath $out -Algorithm SHA256 | Select-Object Hash
