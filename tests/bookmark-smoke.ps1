param(
 [string]$Binary=(Join-Path $PSScriptRoot '..\build\Alkitab-Klasik.exe'),
 [switch]$ExpectLegacy
)
$ErrorActionPreference='Stop'
Add-Type -Path (Join-Path $PSScriptRoot 'BibleUiProbe.cs')
$binaryPath=(Resolve-Path -LiteralPath $Binary).Path
$profile=Join-Path ([IO.Path]::GetTempPath()) ('qa-bookmarks-'+[Guid]::NewGuid().ToString('N'))
$settingsDir=Join-Path $profile 'AlkitabKlasik'
$ini=Join-Path $settingsDir 'settings.ini'
$p=$null
$h=[IntPtr]::Zero
$checks=0
$failures=0

function Start-Reader {
 $launch=[Diagnostics.ProcessStartInfo]::new()
 $launch.FileName=$binaryPath
 $launch.WindowStyle=[Diagnostics.ProcessWindowStyle]::Hidden; $launch.Arguments='--no-guide'
 $launch.WorkingDirectory=[IO.Path]::GetTempPath()
 $launch.UseShellExecute=$false
 $launch.EnvironmentVariables['LOCALAPPDATA']=$profile
 $script:p=[Diagnostics.Process]::Start($launch)
 foreach($i in 1..50){
  Start-Sleep -Milliseconds 150
  if($p.HasExited){throw "App exited before test: $($p.ExitCode)"}
  foreach($window in [BibleUi]::Top([uint32]$p.Id)){
   if(([BibleUi]::Text($window) -like '*Alkitab*') -and ([BibleUi]::Kids($window).Count -gt 10)){
    $script:h=$window; return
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
function Find-Passage([string]$reference){
 [BibleUi]::SetText((Control 1009),$reference)
 Command 1011 0 (Control 1011)
}
function Switch-Edition([int]$index){
 [void][BibleUi]::Send((Control 1001),0x14E,$index,[IntPtr]::Zero)
 Command 1001 1 (Control 1001)
}
function Test-Bookmark([bool]$ok,[string]$label){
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
function Read-Bookmarks([string]$edition){
 if(!(Test-Path -LiteralPath $ini -PathType Leaf)){return}
 $wanted="[bookmarks.$edition]"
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

try {
 Start-Reader
 Find-Passage 'Yoh 3:16'
 Command 1110
 if($ExpectLegacy){
  Test-Bookmark ((Text-Of 1016) -notmatch 'Penanda disimpan') 'legacy binary has no persistent Add command'
  Close-Reader
  Test-Bookmark ((Test-Path -LiteralPath $ini) -and @(Read-Bookmarks AYT).Count -eq 0) 'legacy reader saves ordinary settings but no durable bookmark'
  Start-Reader
  Command 1200
  Test-Bookmark ((Text-Of 1016) -notmatch 'Penanda dibuka') 'legacy binary cannot reopen a bookmark after restart'
  Close-Reader
 } else {
  Test-Bookmark ((Text-Of 1016) -match 'Penanda disimpan') 'add AYT bookmark'
  Command 1110
  Test-Bookmark ((Text-Of 1016) -match 'sudah|telah|ada') 'duplicate bookmark provides feedback'
  Command 1106
  Switch-Edition 2
  Find-Passage 'John 3:16'
  Command 1110
  Test-Bookmark ((Text-Of 1017) -match 'WEB' -and (Text-Of 1016) -match 'Penanda disimpan') 'same reference can be marked separately in WEB'
  Close-Reader
  $ayt=@(Read-Bookmarks AYT)
  $web=@(Read-Bookmarks WEB)
  Test-Bookmark ($ayt.Count -eq 1 -and $ayt[0] -eq 'yohanes|3|16') 'one normalized AYT entry saved without duplicates'
  Test-Bookmark ($web.Count -eq 1 -and $web[0] -eq 'yohanes|3|16') 'distinct WEB entry saved for same passage'
  Start-Reader
  Find-Passage 'John 4:2'
  Command 1200
  Test-Bookmark ((Text-Of 1016) -match 'Penanda dibuka.*3:16' -and (Text-Of 1017) -match 'WEB') 'restart reopens saved WEB bookmark'
  Command 1111
  Test-Bookmark ((Text-Of 1016) -match 'Penanda dihapus') 'remove active WEB bookmark'
  Switch-Edition 0
  Find-Passage 'Yoh 4:2'
  Command 1200
  Test-Bookmark ((Text-Of 1016) -match 'Penanda dibuka.*3:16' -and (Text-Of 1017) -match 'AYT') 'WEB removal leaves the AYT bookmark intact'
  Find-Passage 'Yoh 3'
  Command 1112
  Test-Bookmark ((Text-Of 1016) -match 'Penanda disimpan') 'toggle adds a chapter-only bookmark'
  Close-Reader
  $entries=@(Read-Bookmarks AYT)
  Test-Bookmark ($entries.Count -eq 2 -and $entries -contains 'yohanes|3|0') 'chapter-only bookmark saves verse 0'
  Test-Bookmark (@(Read-Bookmarks WEB).Count -eq 0) 'WEB removal survives restart'
  Start-Reader
  Command 1201
  Test-Bookmark ((Text-Of 1016) -match 'Penanda dibuka.*Yohanes 3') 'reopens chapter-only bookmark by index'
  Command 1112
  Test-Bookmark ((Text-Of 1016) -match 'Penanda dihapus') 'toggle removes chapter-only bookmark'
  $beforeLock=@(Read-Bookmarks AYT) -join ';'
  Find-Passage 'Kej 2:1'
  $locked=[IO.File]::Open($ini,[IO.FileMode]::Open,[IO.FileAccess]::Read,[IO.FileShare]::Read)
  try {
   Command 1110
   Test-Bookmark ((Text-Of 1016) -match 'tidak bisa disimpan' -and (@(Read-Bookmarks AYT) -join ';') -eq $beforeLock) 'locked settings reject add and leave durable entries unchanged'
  } finally {$locked.Dispose()}
  Command 1201
  Test-Bookmark ((Text-Of 1016) -notmatch 'Penanda dibuka') 'failed add is rolled back in memory'
  Find-Passage 'Yoh 3:16'
  $locked=[IO.File]::Open($ini,[IO.FileMode]::Open,[IO.FileAccess]::Read,[IO.FileShare]::Read)
  try {
   Command 1111
   Test-Bookmark ((Text-Of 1016) -match 'tidak bisa disimpan' -and (@(Read-Bookmarks AYT) -join ';') -eq $beforeLock) 'locked settings reject removal and leave durable entries unchanged'
  } finally {$locked.Dispose()}
  Command 1200
  Test-Bookmark ((Text-Of 1016) -match 'Penanda dibuka.*3:16') 'failed removal is rolled back in memory'
  foreach($n in 1..29){Find-Passage ("Kej 1:"+$n); Command 1110}
  Find-Passage 'Kej 1:30'; Command 1110
  Test-Bookmark ((Text-Of 1016) -match '30|penuh|batas') '31st bookmark is visibly refused'
  Close-Reader
  $bounded=@(Read-Bookmarks AYT)
  Test-Bookmark ($bounded.Count -eq 30 -and $bounded[0] -eq 'yohanes|3|16' -and $bounded -contains 'kejadian|1|29' -and $bounded -notcontains 'kejadian|1|30') 'bound preserves original entry and refuses the 31st'
  [IO.File]::WriteAllLines($ini,[string[]]@(
   '[reader]','edition=AYT','book=Yohanes','chapter=4','verse=1','font=16',
   '[bookmarks.AYT]','p1=truncated|3','p2=|2|3','p3=yohanes|3|16','p4=yohanes|3|16',
   'p5=yohanes|0|0','p6=yohanes|3|-16','p7=yohanes|3|999999999999','p8=yohanes|4|2',
   '[bookmarks.AGS]','p1=matius|17|21','p2=matius|17|22'
  ))
  Start-Reader
  Command 1200
  Test-Bookmark ((Text-Of 1016) -match 'Penanda dibuka.*3:16') 'malformed entries are skipped before valid bookmarks'
  Command 1201
  Test-Bookmark ((Text-Of 1016) -match 'Penanda dibuka.*4:2') 'canonical duplicate and invalid coordinates do not occupy indices'
  Command 1106
  Test-Bookmark ((Text-Of 1016) -match '17 pt$') 'bookmark parsing does not disturb independently restored reading zoom'
  Switch-Edition 1
  Command 1200
  $agsFirst=Text-Of 1016
  Test-Bookmark ($agsFirst -notmatch 'Penanda dibuka.*17:21') 'unavailable AGS verse is never reopened under the wrong number'
  if($agsFirst -notmatch 'Penanda dibuka.*17:22'){Command 1201}
  Test-Bookmark ((Text-Of 1016) -match 'Penanda dibuka.*17:22') 'neighboring valid AGS bookmark stays available'
  Close-Reader
 }
} finally {
 if($p){if(!$p.HasExited){$p.Kill();$p.WaitForExit()};$p.Dispose()}
 if(Test-Path -LiteralPath $ini -PathType Leaf){Remove-Item -LiteralPath $ini}
 foreach($dir in @($settingsDir,$profile)){
  if((Test-Path -LiteralPath $dir -PathType Container) -and !(Get-ChildItem -LiteralPath $dir -Force)){Remove-Item -LiteralPath $dir}
 }
}
"{0}/{1} bookmark checks passed." -f ($checks-$failures),$checks
if($failures){exit 1}
