param(
 [string]$BuildDir = (Join-Path $PSScriptRoot 'build'),
 [string]$OutputPath = (Join-Path $PSScriptRoot 'Alkitab-Klasik-Preview-0.1-Windows-x64.zip'),
 [switch]$RequireCrossReferences
)
$ErrorActionPreference = 'Stop'
$source = (Resolve-Path -LiteralPath $BuildDir).Path
$out = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($OutputPath)
$entries = @('Alkitab-Klasik.exe','BACA-DULU.txt','data\ayt.tsv','data\ags.tsv','data\web.tsv','data\NOTICES.txt','data\sample.tsv')
$crossrefs = @('data\crossrefs.tsv','data\CROSSREFS-NOTICE.txt')
$present = @($crossrefs | Where-Object {Test-Path -LiteralPath (Join-Path $source $_)})
if($present.Count -eq 1) {throw 'Cross-reference packaging requires data and its notice together.'}
if($RequireCrossReferences -and $present.Count -ne 2) {throw 'Cross-reference data and notice are required for this preview.'}
if($present.Count -eq 2) {$entries += $crossrefs}
$hashes = @{}
foreach($file in $entries) {
 $path = Join-Path $source $file
 if(!(Test-Path -LiteralPath $path -PathType Leaf)) {throw "Missing required release file: $file"}
 if((Get-Item -LiteralPath $path).Length -eq 0) {throw "Empty release file: $file"}
 $hashes[$file.Replace('\','/')] = (Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash
}
$noticeSource = Join-Path $PSScriptRoot 'data\NOTICES.txt'
if($hashes['data/NOTICES.txt'] -ne (Get-FileHash -LiteralPath $noticeSource -Algorithm SHA256).Hash) {
 throw 'Build license notice differs from source; rebuild before packaging.'
}
foreach($edition in @('ayt.tsv','ags.tsv','web.tsv')) {
 $m = [regex]::Match((Get-Content -Raw -LiteralPath $noticeSource), '(?im)^SHA-256\s+' + [regex]::Escape($edition) + ':\s*([a-f0-9]{64})\s*$')
 if(!$m.Success -or $hashes["data/$edition"] -ne $m.Groups[1].Value) {
  throw "Release data checksum mismatch: $edition. Restore the pinned edition before packaging."
 }
}
if($present.Count -eq 2) {
 $crossrefNotice = Get-Content -Raw -LiteralPath (Join-Path $source $crossrefs[1])
 $pins = [regex]::Matches($crossrefNotice, '(?im)^SHA-256\s+crossrefs\.tsv:[ \t]*([a-f0-9]{64})[ \t]*\r?$')
 if($pins.Count -ne 1 -or $hashes['data/crossrefs.tsv'] -ne $pins[0].Groups[1].Value) {
  throw 'Cross-reference checksum mismatch; restore its data and notice before packaging.'
 }
}
Add-Type -AssemblyName System.IO.Compression
Add-Type -AssemblyName System.IO.Compression.FileSystem
$tmp = $out + '.tmp-' + [Guid]::NewGuid().ToString('N')
try {
 $stream=[IO.File]::Open($tmp,[IO.FileMode]::CreateNew,[IO.FileAccess]::ReadWrite)
 try {
  $zip=[IO.Compression.ZipArchive]::new($stream,[IO.Compression.ZipArchiveMode]::Create,$true)
  try {
   foreach($file in $entries) {
    [void][IO.Compression.ZipFileExtensions]::CreateEntryFromFile($zip,(Join-Path $source $file),$file.Replace('\','/'),[IO.Compression.CompressionLevel]::Optimal)
   }
  } finally {$zip.Dispose()}
 } finally {$stream.Dispose()}
 $zip=[IO.Compression.ZipFile]::OpenRead($tmp)
 try {
  if($zip.Entries.Count -ne $hashes.Count) {throw 'Archive entry count mismatch'}
  $seen=@{}
  foreach($entry in $zip.Entries) {
   if(!$hashes.ContainsKey($entry.FullName) -or $seen.ContainsKey($entry.FullName)){throw "Unexpected archive entry: $($entry.FullName)"}
   $seen[$entry.FullName]=$true
   $input=$entry.Open()
   try {$hash=(Get-FileHash -InputStream $input -Algorithm SHA256).Hash}
   finally {$input.Dispose()}
   if($hash -ne $hashes[$entry.FullName]){throw "Archive data changed: $($entry.FullName)"}
  }
 } finally {$zip.Dispose()}
 if([IO.File]::Exists($out)) { $backup=$tmp + ".previous"; [IO.File]::Replace($tmp,$out,$backup); [IO.File]::Delete($backup) }
 else { [IO.File]::Move($tmp,$out) }
} finally {
 if([IO.File]::Exists($tmp)) {[IO.File]::Delete($tmp)}
}
Get-Item -LiteralPath $out | Select-Object Name,Length
Get-FileHash -LiteralPath $out -Algorithm SHA256 | Select-Object Hash
