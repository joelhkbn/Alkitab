param([string]$Binary=(Join-Path $PSScriptRoot '..\build\Alkitab-Klasik.exe'))

# Sends two window messages only to the newly created reader test process.
# It does not request, broadcast, or perform a Windows shutdown/logoff.
$ErrorActionPreference='Stop'
$binaryPath=(Resolve-Path -LiteralPath $Binary).Path
if(-not ('BibleUi' -as [type])) { Add-Type -Path (Join-Path $PSScriptRoot 'BibleUiProbe.cs') }

$testRoot=Join-Path ([IO.Path]::GetTempPath()) ('qa-lifecycle-'+[Guid]::NewGuid().ToString('N'))
[void][IO.Directory]::CreateDirectory($testRoot)
$p=$null
$h=[IntPtr]::Zero
$checks=0
$failures=0

function Start-Reader([string]$profile) {
 if($null -ne $script:p) { throw 'Prior isolated reader is still open.' }
 [void][IO.Directory]::CreateDirectory($profile)
 $start=[Diagnostics.ProcessStartInfo]::new()
 $start.FileName=$binaryPath
 $start.WindowStyle=[Diagnostics.ProcessWindowStyle]::Hidden; $start.Arguments='--no-guide'
 $start.WorkingDirectory=$testRoot
 $start.UseShellExecute=$false
 $start.EnvironmentVariables['LOCALAPPDATA']=$profile
 $script:p=[Diagnostics.Process]::Start($start)
 $script:h=[IntPtr]::Zero
 foreach($i in 1..55) {
  Start-Sleep -Milliseconds 150
  if($p.HasExited) { throw "Test app exited before window discovery ($($p.ExitCode))." }
  foreach($w in [BibleUi]::Top([uint32]$p.Id)) {
   if([BibleUi]::Text($w) -like '*Alkitab*' -and [BibleUi]::Kids($w).Count -gt 10) {
    $script:h=$w
    return
   }
  }
 }
 throw 'Did not find the isolated test reader window.'
}

function Send-Owned([uint32]$message,[int]$word=0,[IntPtr]$data=[IntPtr]::Zero) {
 if($null -eq $p -or $p.HasExited -or $h -eq [IntPtr]::Zero -or
    -not ([BibleUi]::Top([uint32]$p.Id) -contains $h)) {
  throw 'Refusing to send a message outside the isolated reader process.'
 }
 [BibleUi]::Send($h,$message,$word,$data)
}

function Control([int]$id) {
 foreach($child in [BibleUi]::Kids($h)) { if([BibleUi]::GetDlgCtrlID($child) -eq $id) { return $child } }
 throw "Control $id is missing."
}

function Find-Passage([string]$q) {
 [BibleUi]::SetText((Control 1009),$q)
 [void](Send-Owned 0x0111 1011 (Control 1011))
}

function Has-Chapter([string]$title) {
 $pattern='^\s*'+[regex]::Escape($title)+'\s*$'
 @([BibleUi]::Kids($h) | Where-Object {
   [BibleUi]::Kind($_) -eq 'Static' -and [BibleUi]::Text($_) -match $pattern
 }).Count -gt 0
}

function Check([bool]$ok,[string]$label) {
 $script:checks++
 if($ok) { Write-Output "PASS $label" }
 else { $script:failures++; Write-Output "FAIL $label" }
}

function Stop-TestReader([switch]$Graceful) {
 if($null -eq $p) { return }
 try {
  if(!$p.HasExited) {
   if($Graceful) {
    [void](Send-Owned 0x0010)
    if(!$p.WaitForExit(5000)) { throw 'Isolated WM_CLOSE timed out.' }
   } else { $p.Kill(); [void]$p.WaitForExit(5000) }
  }
 } finally {
  if(!$p.HasExited) { $p.Kill(); [void]$p.WaitForExit(5000) }
  $p.Dispose()
  $script:p=$null
  $script:h=[IntPtr]::Zero
 }
}

function Read-Setting([string]$ini,[string]$section,[string]$key) {
 if(!(Test-Path -LiteralPath $ini -PathType Leaf)) { return '' }
 $active=$false
 $pattern='^'+[regex]::Escape($key)+'=(.*)$'
 foreach($raw in Get-Content -LiteralPath $ini) {
  $line=$raw.Trim()
  if($line.StartsWith('[')) { $active=$line -eq ('['+$section+']') }
  elseif($active -and $line -match $pattern) { return $Matches[1] }
 }
 return ''
}

$cancel=Join-Path $testRoot 'cancel'
$end=Join-Path $testRoot 'end'
$endIni=Join-Path $end 'AlkitabKlasik\settings.ini'
$clear=Join-Path $testRoot 'clear'
$locked=Join-Path $testRoot 'locked'
$clearIni=Join-Path $clear 'AlkitabKlasik\settings.ini'
$lockedIni=Join-Path $locked 'AlkitabKlasik\settings.ini'
try {
 Start-Reader $cancel
 Find-Passage 'Yoh 3:16'
 Check (Has-Chapter 'Yohanes 3') 'isolated reader opens a known reference'
 Check ((Send-Owned 0x0011) -ne 0) 'WM_QUERYENDSESSION allows ending the session'
 [void](Send-Owned 0x0016 0)
 Check ((!$p.HasExited) -and (Has-Chapter 'Yohanes 3')) 'canceled WM_ENDSESSION leaves selection and process intact'
 Find-Passage 'Yoh 4:2'
 Check (Has-Chapter 'Yohanes 4') 'reader still navigates after canceled session end'
 Stop-TestReader -Graceful

 Start-Reader $end
 Find-Passage 'Yoh 3:16'
 Find-Passage 'Yoh 4:2'
 Check (Has-Chapter 'Yohanes 4') 'confirmed shutdown probe reaches a chapter away from startup'
 Check ((Send-Owned 0x0011) -ne 0) 'second WM_QUERYENDSESSION does not block termination'
 [void](Send-Owned 0x0016 1)
 $saved=Read-Setting $endIni 'reader' 'chapter'
 Check ($saved -eq '4' -and (Read-Setting $endIni 'reader' 'book') -eq 'Yohanes' -and
        (Read-Setting $endIni 'reader' 'verse') -eq '2') 'confirmed WM_ENDSESSION saves exact reading position without WM_CLOSE'
 Check ((Read-Setting $endIni 'history.AYT' 'p1') -eq 'yohanes|4|2' -and
        (Read-Setting $endIni 'history.AYT' 'p2') -eq 'yohanes|3|16') 'confirmed WM_ENDSESSION flushes pending reading history'

 $afterFirst=if(Test-Path -LiteralPath $endIni -PathType Leaf){[IO.File]::ReadAllText($endIni)}else{''}
 [void](Send-Owned 0x0016 1)
 Check ($afterFirst -ne '' -and (Test-Path -LiteralPath $endIni -PathType Leaf) -and ([IO.File]::ReadAllText($endIni) -eq $afterFirst)) 'repeated TRUE notification leaves the complete saved state unchanged'


 # If the process remains alive after the simulated message, terminate ONLY our test
 # process, avoiding a later WM_CLOSE that would hide a missing persistence handler.
 Stop-TestReader
 Start-Reader $end
 Check (Has-Chapter 'Yohanes 4') 'fresh reader restores confirmed-session reading position'
 Stop-TestReader -Graceful

 # Simulate a committed clear by a second instance at the on-disk boundary,
 # with pending stale visits still in the first hidden reader.
 Start-Reader $clear
 Find-Passage 'Yoh 5:3'
 $epoch=[Guid]::NewGuid().ToString('B')
 [void][IO.Directory]::CreateDirectory((Split-Path -Parent $clearIni))
 [IO.File]::WriteAllLines($clearIni,[string[]]@('[history.AYT]',('reset='+$epoch)))
 Check ((Send-Owned 0x0011) -ne 0) 'reader still allows end after another instance clears history'
 [void](Send-Owned 0x0016 1)
 Check ((Read-Setting $clearIni 'history.AYT' 'reset') -eq $epoch -and
        (Read-Setting $clearIni 'history.AYT' 'p1') -eq '' -and
        (Read-Setting $clearIni 'reader' 'chapter') -eq '5' -and
        (Read-Setting $clearIni 'reader' 'verse') -eq '3') 'end session preserves the cleared history while saving reading position'
 Stop-TestReader

 # Lock the file against write/delete in the launcher, then measure the targeted GUI message.
 [void][IO.Directory]::CreateDirectory((Split-Path -Parent $lockedIni))
 [IO.File]::WriteAllLines($lockedIni,[string[]]@('[reader]','edition=AYT','book=Yohanes','chapter=1','verse=5',
  '[history.AYT]','p1=yohanes|1|5'))
 Start-Reader $locked
 Find-Passage 'Yoh 4:2'
 $initial=[IO.File]::ReadAllText($lockedIni)
 $fileLock=[IO.File]::Open($lockedIni,[IO.FileMode]::Open,[IO.FileAccess]::Read,[IO.FileShare]::Read)
 try {
  Check ((Send-Owned 0x0011) -ne 0) 'locked private settings do not block query end'
  $timer=[Diagnostics.Stopwatch]::StartNew()
  [void](Send-Owned 0x0016 1)
  $timer.Stop()
  Check ($timer.ElapsedMilliseconds -lt 2000) ('locked private settings return without a dialog in '+$timer.ElapsedMilliseconds+' ms')
  Check ([IO.File]::ReadAllText($lockedIni) -eq $initial) 'locked write leaves the exact existing contents intact'
 } finally { $fileLock.Dispose() }
 Stop-TestReader

} finally {
 Stop-TestReader
 foreach($profile in @($cancel,$end,$clear,$locked)) {
  $dir=Join-Path $profile 'AlkitabKlasik'
  $path=Join-Path $dir 'settings.ini'
  if(Test-Path -LiteralPath $path -PathType Leaf) { Remove-Item -LiteralPath $path }
  foreach($candidate in @($dir,$profile)) {
   if((Test-Path -LiteralPath $candidate -PathType Container) -and
      !(Get-ChildItem -LiteralPath $candidate -Force)) { Remove-Item -LiteralPath $candidate }
  }
 }
 if((Test-Path -LiteralPath $testRoot -PathType Container) -and
     !(Get-ChildItem -LiteralPath $testRoot -Force)) { Remove-Item -LiteralPath $testRoot }
}
'{0}/{1} lifecycle checks passed.' -f ($checks-$failures),$checks
if($failures) { exit 1 }
