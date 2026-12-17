[CmdletBinding()]
param(
  [Parameter(Mandatory)][string]$Iscc,
  [string]$Binary = (Join-Path $PSScriptRoot '..\build\Alkitab-Klasik-Tampilan.exe'),
  [string]$BuildDirectory = (Join-Path $PSScriptRoot '..\build'),
  [string]$OutputDirectory = (Join-Path $PSScriptRoot '..\build\installer'),
  [Parameter(Mandatory)][switch]$PrivateNonCommercial,
  [switch]$Qa
)
Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
if (!$PrivateNonCommercial) { throw 'This payload carries AYT. Build only for private noncommercial use.' }
$repo = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '..')).Path
$build = (Resolve-Path -LiteralPath $BuildDirectory).Path
$exe = (Resolve-Path -LiteralPath $Binary).Path
$compiler = (Resolve-Path -LiteralPath $Iscc).Path
$outDir = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($OutputDirectory)
[void][IO.Directory]::CreateDirectory($outDir)
$stage = Join-Path $outDir ('.stage-' + [guid]::NewGuid().ToString('N'))
[void][IO.Directory]::CreateDirectory($stage)
try {
  $known = @('BACA-DULU.txt','data\ayt.tsv','data\ags.tsv','data\web.tsv','data\NOTICES.txt',
             'data\sample.tsv','data\crossrefs.tsv','data\CROSSREFS-NOTICE.txt',
             'data\ayt-headings.tsv','data\AYT-HEADINGS-NOTICE.txt')
  foreach ($check in @(
    @{Notice='data\NOTICES.txt'; Files=@('ayt.tsv','ags.tsv','web.tsv')},
    @{Notice='data\CROSSREFS-NOTICE.txt'; Files=@('crossrefs.tsv')},
    @{Notice='data\AYT-HEADINGS-NOTICE.txt'; Files=@('ayt-headings.tsv')}
  )) {
    $notices = Join-Path $build $check.Notice
    if ((Get-FileHash -LiteralPath $notices).Hash -ne (Get-FileHash -LiteralPath (Join-Path $repo $check.Notice)).Hash) {
      throw "Runtime notice differs from source: $($check.Notice)"
    }
    $info = Get-Content -Raw -LiteralPath $notices
    foreach ($file in $check.Files) {
      $pins = [regex]::Matches($info, '(?im)^SHA-256\s+' + [regex]::Escape($file) + ':[ \t]*([0-9a-f]{64})[ \t]*\r?$')
      if ($pins.Count -ne 1 -or (Get-FileHash -LiteralPath (Join-Path $build "data\$file")).Hash -ne $pins[0].Groups[1].Value) {
        throw "Missing or mismatched stored SHA256: $file"
      }
    }
  }
  . (Join-Path $repo 'tools\atlas-art-tools.ps1')
  $atlas = Join-Path $build 'data\atlas-context'
  $parables = Join-Path $build 'data\parables'
  $known += @('data\atlas-context\manifest.tsv','data\atlas-context\gallery.tsv','data\parables\manifest.tsv')
  $art = @(Read-AtlasArtPack $atlas)
  $gallery = @(Read-AtlasArtPack $atlas -Gallery)
  $par = @(Read-AtlasArtPack $parables -Parables)
  if ($art.Count -lt 103 -or $gallery.Count -lt 16 -or $par.Count -lt 12) { throw 'Art pack incomplete.' }
  $known += ($art + $gallery | ForEach-Object { "data\atlas-context\$_" })
  $known += ($par | ForEach-Object { "data\parables\$_" })
  foreach ($entry in ($known | Sort-Object -Unique)) {
    $src = Join-Path $build $entry
    if (!(Test-Path -LiteralPath $src -PathType Leaf) -or (Get-Item -LiteralPath $src).Length -le 0) {
      throw "Missing payload file: $entry"
    }
    $dst = Join-Path $stage $entry
    [void][IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($dst))
    Copy-Item -LiteralPath $src -Destination $dst
  }
  Copy-Item -LiteralPath $exe -Destination (Join-Path $stage 'Alkitab-Klasik.exe')
  $recipe = Join-Path $PSScriptRoot 'Alkitab-Klasik.iss'
  & $compiler "/DInstallerStage=$stage" "/DInstallerOutput=$outDir" "/DQaOnly=$([int]$Qa.IsPresent)" $recipe
  if ($LASTEXITCODE -ne 0) { throw "Inno Setup compilation failed ($LASTEXITCODE)." }
  $file = if($Qa) {'Alkitab-Klasik-Setup-Uji.exe'} else {'Alkitab-Klasik-Setup-Windows-x64.exe'}
  Write-Output "Staged files: $((Get-ChildItem -LiteralPath $stage -File -Recurse).Count)"
  Write-Output "Input EXE SHA256: $((Get-FileHash -LiteralPath $exe).Hash)"
  Get-FileHash -LiteralPath (Join-Path $outDir $file)
} finally {
  $resolved = (Resolve-Path -LiteralPath $stage).Path
  $prefix = $outDir.TrimEnd('\') + '\.stage-'
  if (!$resolved.StartsWith($prefix,[StringComparison]::OrdinalIgnoreCase) -or
      [IO.Path]::GetFileName($resolved) -notmatch '^\.stage-[0-9a-f]{32}$') { throw 'Unsafe stage cleanup path.' }
  Remove-Item -LiteralPath $resolved -Recurse -Force
}
