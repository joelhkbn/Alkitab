param(
 [string]$Binary=(Join-Path $PSScriptRoot '..\build\Alkitab-Klasik.exe'),
 [switch]$ExpectLegacy
)
$ErrorActionPreference='Stop'
Add-Type -Path (Join-Path $PSScriptRoot 'BibleUiProbe.cs')
$binaryPath=(Resolve-Path -LiteralPath $Binary).Path
$profile=Join-Path ([IO.Path]::GetTempPath()) ('qa-history-'+[Guid]::NewGuid().ToString('N'))
$settingsDir=Join-Path $profile 'AlkitabKlasik'
$ini=Join-Path $settingsDir 'settings.ini'
$p=$null
$h=[IntPtr]::Zero
$checks=0
$failures=0

function Start-Reader {
 $start=[Diagnostics.ProcessStartInfo]::new()
 $start.FileName=$binaryPath
 $start.WindowStyle=[Diagnostics.ProcessWindowStyle]::Hidden; $start.Arguments='--no-guide'
 $start.WorkingDirectory=[IO.Path]::GetTempPath()
 $start.UseShellExecute=$false
 $start.EnvironmentVariables['LOCALAPPDATA']=$profile
 $script:p=[Diagnostics.Process]::Start($start)
 foreach($i in 1..50){
  Start-Sleep -Milliseconds 150
  if($p.HasExited){throw "App exited before test: $($p.ExitCode)"}
  foreach($w in [BibleUi]::Top([uint32]$p.Id)){
   if(([BibleUi]::Text($w) -like '*Alkitab*') -and ([BibleUi]::Kids($w).Count -gt 10)){
    $script:h=$w; return
   }
  }
 }
 throw 'No test app window.'
}
function Control([int]$id){
 foreach($child in [BibleUi]::Kids($h)){if([BibleUi]::GetDlgCtrlID($child) -eq $id){return $child}}
 throw "Control $id missing."
}
function Text-Of([int]$id){[BibleUi]::Text((Control $id))}
function Command([int]$id,[int]$notice=0,[IntPtr]$child=[IntPtr]::Zero){
 [void][BibleUi]::Send($h,0x111,($id -bor ($notice -shl 16)),$child)
}
function Find-Passage([string]$q){
 [BibleUi]::SetText((Control 1009),$q)
 Command 1011 0 (Control 1011)
}
function Search-All([string]$q){
 [BibleUi]::SetText((Control 1009),$q)
 Command 1014 0 (Control 1014)
}
function Switch-Edition([int]$index){
 [void][BibleUi]::Send((Control 1001),0x14E,$index,[IntPtr]::Zero)
 Command 1001 1 (Control 1001)
}
function Test-History([bool]$ok,[string]$label){
 $script:checks++
 if($ok){"PASS $label"}
 else{
  $script:failures++
  $msg=if($h -ne [IntPtr]::Zero){Text-Of 1016}else{'(reader closed)'}
  "FAIL $label | Status: $msg"
 }
}
function Close-Reader {
 [void][BibleUi]::Send($h,0x10,0,[IntPtr]::Zero)
 if(!$p.WaitForExit(5000)){throw 'Graceful close timed out.'}
 $p.Dispose(); $script:p=$null; $script:h=[IntPtr]::Zero
}
function Read-History([string]$edition){
 if(!(Test-Path -LiteralPath $ini -PathType Leaf)){return}
 $wanted="[history.$edition]"
 $found=$false
 foreach($raw in Get-Content -LiteralPath $ini){
  $line=$raw.Trim()
  if($line.StartsWith('[')){
   if($found){break}
   $found=$line -eq $wanted
  } elseif($found -and $line -match '^p\d+=(.*)$'){
   $Matches[1]
  }
 }
}
function Has-Chapter([string]$expected){
 $pattern='^\s*'+[regex]::Escape($expected)+'\s*$'
 @([BibleUi]::Kids($h) | Where-Object {[BibleUi]::Kind($_) -eq 'Static' -and [BibleUi]::Text($_) -match $pattern}).Count -gt 0
}

try {
 Start-Reader
 Find-Passage 'Yoh 3:16'
 Find-Passage 'Yoh 4:2'
 if($ExpectLegacy){
  Command 1104
  Test-History (Has-Chapter 'Yohanes 3') 'legacy Back works during the same session'
  Close-Reader
  Test-History ((Test-Path -LiteralPath $ini) -and @(Read-History AYT).Count -eq 0) 'legacy saves reader settings but no durable recent section'
  Start-Reader
  Command 1104
  Test-History ((Text-Of 1016) -match 'Belum ada riwayat') 'legacy session Back is empty after restart'
  $legacyStatus=Text-Of 1016
  Command 1300
  Test-History ((Text-Of 1016) -eq $legacyStatus) 'legacy binary has no persistent recent Open command'
  Close-Reader
 } else {
  Find-Passage 'Kej 1:1'
  Find-Passage 'Yoh 3:16'
  Find-Passage 'zzzQaRawHistoryProbeNoMatch8821'
  Search-All 'kasih'
  Test-History (([BibleUi]::Send((Control 1015),0x18B,0,[IntPtr]::Zero)) -gt 0) 'opening an unselected search-results list is not a read'
  Switch-Edition 2
  $savedAyt=@(Read-History AYT)
  Test-History ($savedAyt.Count -ge 3 -and $savedAyt[0] -eq 'yohanes|3|16' -and $savedAyt[1] -eq 'kejadian|1|1' -and $savedAyt[2] -eq 'yohanes|4|2') 'edition switch flushes AYT newest-first in passage order'
  Test-History (@($savedAyt | Where-Object {$_ -eq 'yohanes|3|16'}).Count -eq 1) 'repeat visit moves one identity to front without a duplicate'
  Test-History ((Get-Content -LiteralPath $ini -Raw) -notmatch 'zzzQaRawHistoryProbeNoMatch8821') 'unsuccessful query text is not stored'
  Test-History ((Text-Of 1017) -match 'WEB') 'edition switch succeeds after flushing old-edition history'
  Find-Passage 'John 4:3'
  Find-Passage 'John 1:5'
  Close-Reader
  $savedWeb=@(Read-History WEB)
  Test-History ($savedWeb.Count -ge 2 -and $savedWeb[0] -eq 'yohanes|1|5' -and $savedWeb[1] -eq 'yohanes|4|3') 'graceful shutdown flushes separate WEB recent references'
  Test-History (@(Read-History AYT)[0] -eq 'yohanes|3|16') 'WEB close does not overwrite AYT history'
  Start-Reader
  Command 1104
  Test-History ((Text-Of 1016) -match 'Belum ada riwayat') 'persistent recents do not populate session Back after restart'
  Command 1300
  Test-History ((Has-Chapter 'Yohanes 1') -and (Text-Of 1016) -match '1:5' -and (Text-Of 1017) -match 'WEB') 'restart reopens newest WEB reference with exact verse'
  Command 1301
  Test-History ((Has-Chapter 'Yohanes 4') -and (Text-Of 1016) -match '4:3') 'opens second-newest persisted reference'
  Command 1104
  Test-History (Has-Chapter 'Yohanes 1') 'Back still returns to the previous in-session chapter'
  Switch-Edition 0
  foreach($n in 1..13){Find-Passage ('Kej 1:'+$n)}
  Close-Reader
  $bounded=@(Read-History AYT)
  Test-History ($bounded.Count -eq 10 -and $bounded[0] -eq 'kejadian|1|13' -and $bounded[-1] -eq 'kejadian|1|4') 'recent list retains exactly ten newest valid references'
  Test-History (@(Read-History WEB) -contains 'yohanes|4|3') 'AYT capacity eviction does not touch WEB history'
  Start-Reader
  Find-Passage 'Mzm 23:4'
  $beforeLock=(Read-History AYT) -join ';'
  $locked=[IO.File]::Open($ini,[IO.FileMode]::Open,[IO.FileAccess]::Read,[IO.FileShare]::Read)
  try {
   Switch-Edition 2
   Test-History (((Read-History AYT) -join ';') -eq $beforeLock -and (Text-Of 1017) -match 'WEB') 'locked history preserves durable entries without blocking edition switch'
   Test-History ((Text-Of 1016) -match 'Riwayat edisi sebelumnya gagal disimpan') 'locked history explicitly reports unsaved old-edition history'
  } finally {$locked.Dispose()}
  Search-All 'Jesus wept'
  Command 1019 0 (Control 1019)
  Test-History ((Has-Chapter 'Yohanes 11') -and (Text-Of 1016) -match '11:35') 'selected result actually opens the matching WEB passage'
  Close-Reader
  Test-History (@(Read-History WEB)[0] -eq 'yohanes|11|35') 'a selected search result becomes newest recent passage'

  [IO.File]::WriteAllLines($ini,[string[]]@(
   '[reader]','edition=AYT','book=Yohanes','chapter=3','verse=16','font=16',
   '[history.AYT]','p1=truncated|3','p2=yohanes|0|0','p3=yohanes|3|16','p4=yohanes|3|16',
   'p5=yohanes|3|-16','p6=unknown|1|1','p7=yohanes|3|999999999999','p8=yohanes|4|2',
   '[history.AGS]','p1=matius|17|21','p2=matius|17|22',
   '[bookmarks.AYT]','p1=yohanes|1|5'
  ))
  Start-Reader
  Command 1300
  Test-History ((Text-Of 1016) -match '3:16') 'malformed earlier rows do not prevent reopening the first valid reference'
  Command 1301
  Test-History ((Text-Of 1016) -match '4:2') 'duplicate and invalid rows do not displace later valid reference'
  Switch-Edition 1
  Command 1300
  $agsFirst=Text-Of 1016
  Test-History ($agsFirst -notmatch 'Dibuka.*17:21') 'unavailable AGS verse is not reopened under the wrong number'
  foreach($index in 1301,1302){if((Text-Of 1016) -notmatch '17:22'){Command $index}}
  Test-History ((Text-Of 1016) -match '17:22') 'neighboring valid AGS reference remains usable'
  Close-Reader
  Test-History ((Get-Content -LiteralPath $ini -Raw) -match '(?s)\[bookmarks\.AYT\]\s+p1=yohanes\|1\|5') 'history never overwrites bookmarks in same profile'
 }
} finally {
 if($p){if(!$p.HasExited){$p.Kill();$p.WaitForExit()};$p.Dispose()}
 if(Test-Path -LiteralPath $ini -PathType Leaf){Remove-Item -LiteralPath $ini}
 foreach($dir in @($settingsDir,$profile)){
  if((Test-Path -LiteralPath $dir -PathType Container) -and !(Get-ChildItem -LiteralPath $dir -Force)){Remove-Item -LiteralPath $dir}
 }
}
"{0}/{1} history checks passed." -f ($checks-$failures),$checks
if($failures){exit 1}
