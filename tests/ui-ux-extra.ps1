param([string]$Binary=(Join-Path $PSScriptRoot '..\build\Alkitab-Klasik.exe'))
$ErrorActionPreference='Stop'
Add-Type -Path (Join-Path $PSScriptRoot 'BibleUiProbe.cs')
Add-Type -TypeDefinition @'
using System;
using System.Runtime.InteropServices;
public static class BibleUxKeys {
 [DllImport("user32.dll")] public static extern bool PostMessageW(IntPtr w,uint msg,IntPtr a,IntPtr b);
 [DllImport("user32.dll")] public static extern int GetWindowLongW(IntPtr w, int index);
 [DllImport("user32.dll")] public static extern uint GetDpiForWindow(IntPtr w);
 [DllImport("user32.dll")] public static extern bool SetWindowPos(IntPtr w,IntPtr after,int x,int y,int width,int height,uint flags);
 [StructLayout(LayoutKind.Sequential)] public struct Rect { public int Left,Top,Right,Bottom; }
 [DllImport("user32.dll")] static extern bool GetWindowRect(IntPtr w,out Rect bounds);
 public static Rect Bounds(IntPtr w) { Rect r; if (!GetWindowRect(w,out r)) throw new Exception("GetWindowRect failed"); return r; }
}
'@
$binaryPath=(Resolve-Path -LiteralPath $Binary).Path
$profile=Join-Path (Split-Path -Parent $binaryPath) ('qa-ux-'+[Guid]::NewGuid().ToString('N'))
$ini=Join-Path $profile 'AlkitabKlasik\settings.ini'
$p=$null
$h=[IntPtr]::Zero
$nTests=0
$nFailures=0
function Start-Reader {
 $start=[Diagnostics.ProcessStartInfo]::new()
 $start.FileName=$binaryPath
 $start.UseShellExecute=$false
 $start.EnvironmentVariables['LOCALAPPDATA']=$profile
 $start.WindowStyle=[Diagnostics.ProcessWindowStyle]::Hidden; $start.Arguments='--no-guide'
 $start.WorkingDirectory=[IO.Path]::GetTempPath()
 $script:p=[Diagnostics.Process]::Start($start)
 foreach($i in 1..44){
  Start-Sleep -Milliseconds 180
  if($p.HasExited){throw "App exited early: $($p.ExitCode)"}
  foreach($window in [BibleUi]::Top([uint32]$p.Id)){
   if(([BibleUi]::Text($window) -like '*Alkitab*') -and ([BibleUi]::Kids($window).Count -gt 10)){
    $script:h=$window; return
   }
  }
 }
 throw 'Main window not found.'
}
function Control([int]$id) {
 foreach($child in [BibleUi]::Kids($h)){ if([BibleUi]::GetDlgCtrlID($child) -eq $id){return $child} }
 throw "Control $id missing"
}
function Text-Of([int]$id){[BibleUi]::Text((Control $id))}
function Status { Text-Of 1016 }
function Notify([int]$id,[int]$code=0) {
 [void][BibleUi]::Send($h,0x111,($id -bor ($code -shl 16)),(Control $id))
}
function Find-Text([string]$q,[int]$button=1011) {
 [BibleUi]::SetText((Control 1009),$q)
 Notify $button
}
function Post-Key([int]$id,[int]$vk) {
 if(![BibleUxKeys]::PostMessageW((Control $id),0x100,[IntPtr]$vk,[IntPtr]1)){throw 'PostMessage failed'}
 Start-Sleep -Milliseconds 150
}
function Test-UX([bool]$ok,[string]$label) {
 $script:nTests++
 if($ok){"PASS $label"}
 else {$script:nFailures++; $detail=if($h -ne [IntPtr]::Zero){Status}else{'(reader closed)'}; "FAIL $label | Current status: $detail"}
}
function Close-Reader {
 [void][BibleUi]::Send($h,0x10,0,[IntPtr]::Zero)
 if(!$p.WaitForExit(5000)){throw 'Graceful app close timed out'}
 $p.Dispose()
 $script:p=$null
 $script:h=[IntPtr]::Zero
}
try {
 Start-Reader
 Test-UX ((Text-Of 1017) -match 'AYT') 'default source AYT'
 $p.Refresh()
 'INFO AYT startup working set: {0:N1} MiB, private bytes: {1:N1} MiB' -f ($p.WorkingSet64/1MB),($p.PrivateMemorySize64/1MB)
 $arrowNames=@(1006,1007,1012,1013 | ForEach-Object {Text-Of $_})
 Test-UX (@($arrowNames | Sort-Object -Unique).Count -eq 4 -and ($arrowNames -join ' ') -match 'Pasal' -and ($arrowNames -join ' ') -match 'Hasil') 'all four arrow controls expose distinct meaningful names'
 $dpi=[BibleUxKeys]::GetDpiForWindow($h)
 if(!$dpi){$dpi=96}
 foreach($w in @(695,1080)){
  $wpx=[int]($w*[double]$dpi/96)
  $hpx=[int](560*[double]$dpi/96)
  if(![BibleUxKeys]::SetWindowPos($h,[IntPtr]::Zero,0,0,$wpx,$hpx,0x16)){throw 'Hidden test-window resize failed'}
  $book=[BibleUxKeys]::Bounds((Control 1004)); $chapter=[BibleUxKeys]::Bounds((Control 1005)); $reader=[BibleUxKeys]::Bounds((Control 1008))
  Test-UX ($book.Right -lt $chapter.Left -and $chapter.Right -lt $reader.Left -and $reader.Right -gt $reader.Left) ('book, chapter and reader panels do not overlap at '+$w+' logical px')
  $x=[BibleUxKeys]::Bounds((Control 1009)); $ordered=$x.Right -gt $x.Left
  foreach($id in 1010,1011,1012,1013,1014){$y=[BibleUxKeys]::Bounds((Control $id)); if($x.Right -gt $y.Left){$ordered=$false}; $x=$y}
  Test-UX $ordered ('search field and controls remain ordered at '+$w+' logical px')
 }
 Find-Text 'Kej 1:1'
 Notify 1006
 Test-UX ((Text-Of 1008) -match 'menciptakan') 'previous chapter at first canonical chapter never wraps'
 Find-Text 'Why 22:21'
 Notify 1007
 Test-UX ((Status) -match '22:21') 'next chapter at final canonical chapter never wraps'
 foreach($dash in @([char]45,[char]0x2013,[char]0x2014)){
  Find-Text ('Yoh 3:16'+$dash+'18')
  Test-UX ((Status) -match '^Dibuka:') ('direct range dash U+{0:X4}' -f [int]$dash)
 }
 foreach($natural in @('Yoh 3 ayat 16','Yoh pasal 3 ayat 16','Yoh 3 16')) {
  Find-Text $natural
  Test-UX ((Status) -match '^Dibuka:' -and (Text-Of 1008) -match 'dunia') ('direct natural reference: '+$natural)
 }
 Find-Text 'Yoh 3:35-4:2'
 $crossCount=[BibleUi]::Send((Control 1015),0x18B,0,[IntPtr]::Zero)
 Test-UX ($crossCount -eq 4 -and (Status) -match '^4 hasil') 'cross-chapter range shows four ordered results'
 [void][BibleUi]::Send((Control 1015),0x186,0,[IntPtr]::Zero)
 Post-Key 1015 0x0D
 Test-UX ((Status) -match 'Hasil 1/4.*3:35') 'posted Enter opens selected cross-chapter result'
 Find-Text 'Yoh 3:35-4:2'
 [void][BibleUi]::Send((Control 1015),0x186,3,[IntPtr]::Zero)
 Notify 1019
 Test-UX ((Status) -match 'Hasil 4/4.*4:2') 'open last cross-chapter result locates the right verse'
 Find-Text 'Yoh 3:16-999'
 Test-UX ((Status) -match 'tidak ada|tidak ditemukan|tidak tersedia|tidak valid') 'same-chapter range rejects invalid final verse'
 Find-Text 'Yoh 3:999-4:2'
 Test-UX ((Status) -match 'tidak ada|tidak ditemukan|tidak tersedia|tidak valid') 'cross-chapter range rejects invalid first verse'
 Find-Text 'Yoh 3:35-99:1'
 Test-UX ((Status) -match 'tidak ada|tidak ditemukan|tidak tersedia|tidak valid') 'cross-chapter range rejects absent end chapter'
 $timer=[Diagnostics.Stopwatch]::StartNew()
 Find-Text 'a' 1014
 $timer.Stop()
 $broadCount=[BibleUi]::Send((Control 1015),0x18B,0,[IntPtr]::Zero)
 Test-UX ($broadCount -eq 2000 -and (Status) -match 'menampilkan 2\.000') ('broad search caps visible results and discloses cap ('+[int]$timer.ElapsedMilliseconds+' ms)')
 Find-Text 'Yoh 99:2'
 Test-UX ((Status) -match 'Pasal .*tidak ada') 'missing chapter has actionable feedback'
 Find-Text 'Yoh 3:999'
 Test-UX ((Status) -match 'Ayat .*tidak ada') 'missing verse has actionable feedback'
 Find-Text 'zasfnosuchword999'
 Test-UX ((Status) -match 'Tidak ada ayat') 'unmatched query has actionable feedback'
 Find-Text '1 Yoh 4:8'
 Test-UX ((Status) -match '4:8' -and (Text-Of 1008) -match 'kasih') 'numbered-book reference'
 [void][BibleUi]::Send((Control 1010),0x14E,2,[IntPtr]::Zero)
 Notify 1010 1
 Find-Text 'kasih' 1014
 $count=[BibleUi]::Send((Control 1015),0x18B,0,[IntPtr]::Zero)
 Test-UX ($count -gt 1 -and $count -lt 24) 'chapter-scoped search returns only a bounded set'
 Test-UX (([BibleUxKeys]::GetWindowLongW((Control 1015),-16) -band 0x10000000) -ne 0) 'all search results shown'
 Post-Key 1015 0x1B
 Test-UX (([BibleUxKeys]::GetWindowLongW((Control 1015),-16) -band 0x10000000) -eq 0 -and ([BibleUxKeys]::GetWindowLongW((Control 1008),-16) -band 0x10000000) -ne 0) 'Escape hides results and restores reader'
 Find-Text 'kasih'
 Test-UX ((Status) -match 'Hasil 1/') 'ordinary text search opens first hit'
 Post-Key 1009 0x72
 Test-UX ((Status) -match 'Hasil 2/') 'posted F3 opens next hit'
 Notify 1012
 Test-UX ((Status) -match 'Hasil 1/') 'previous-hit button returns to first hit'
 [BibleUi]::SetText((Control 1009),'zasfnosuchword999')
 Post-Key 1009 0x72
 Test-UX ((Status) -match 'Tidak ada ayat') 'F3 after editing query does not cycle stale matches'
 Find-Text 'kasih'
 [void][BibleUi]::Send((Control 1010),0x14E,0,[IntPtr]::Zero)
 Notify 1010 1
 Post-Key 1009 0x72
 $now=[regex]::Match((Status),'^Hasil \d+/(\d+)')
 Test-UX ($now.Success -and ([int]$now.Groups[1].Value) -gt $count) 'F3 after changing scope refreshes match set'
 Find-Text '1 Yoh 4:8'
 Notify 1007
 Test-UX ((Status) -match '1 Yohanes 5') 'next chapter stays in numbered book'
 Notify 1104
 Test-UX ((Status) -match '1 Yohanes 4') 'session history returns previous chapter'
 [void][BibleUi]::Send((Control 1010),0x14E,2,[IntPtr]::Zero)
 Notify 1010 1
 Find-Text 'kasih'
 Test-UX ((Status) -match '1 Yohanes 4:') 'chapter search starts inside current chapter'
 Notify 1007
 Post-Key 1009 0x72
 Test-UX ((Status) -match '1 Yohanes 5:') 'chapter-scoped F3 refreshes after manual chapter navigation'
 Notify 1105
 Test-UX ((Status) -match '12 pt$') 'zoom minus'
 Notify 1106
 Notify 1106
 Test-UX ((Status) -match '14 pt$') 'zoom plus'
 Find-Text 'Mat 17:21'
 [void][BibleUi]::Send((Control 1001),0x14E,1,[IntPtr]::Zero)
 Notify 1001 1
 Test-UX ((Text-Of 1017) -match 'AGS' -and (Status) -match 'Ayat 21 tidak tersedia.*Matius 17') 'switching edition reports an absent verse without renumbering'
 Find-Text 'Mat 17:20-22'
 Test-UX ((Status) -match '^Dibuka:') 'range may contain an absent interior verse of the selected edition'
 Find-Text 'Mat 17:20-21'
 Test-UX ((Status) -match 'tidak ada|tidak ditemukan|tidak tersedia|tidak valid') 'selected edition rejects an absent range endpoint'
 [void][BibleUi]::Send((Control 1001),0x14E,2,[IntPtr]::Zero)
 Notify 1001 1
 Find-Text 'John 3:16'
 Close-Reader
 $saved=if(Test-Path -LiteralPath $ini){Get-Content -Raw -LiteralPath $ini}else{''}
 Test-UX ($saved -match 'edition=WEB' -and $saved -match 'book=Yohanes' -and $saved -match 'chapter=3' -and $saved -match 'verse=16' -and $saved -match 'font=14') 'graceful close saves edition, passage and zoom'
 Start-Reader
 $restored=@([BibleUi]::Kids($h) | Where-Object {[BibleUi]::Kind($_) -eq 'Static' -and [BibleUi]::Text($_) -match 'Yohanes 3'}).Count -gt 0
 Test-UX ($restored -and (Text-Of 1017) -match 'WEB') 'restart restores selected chapter and edition'
 Notify 1106
 Test-UX ((Status) -match '15 pt$') 'restart restores prior zoom'
 foreach($n in 1..24){Notify 1106}
 Test-UX ((Status) -match '28 pt$') 'zoom upper clamp remains usable'
 foreach($n in 1..25){Notify 1105}
 Test-UX ((Status) -match '10 pt$') 'zoom lower clamp remains usable'
 Close-Reader
 [IO.File]::WriteAllLines($ini,[string[]]@('[reader]','edition=UNKNOWN','book=Not A Book','chapter=999999','verse=999999','font=999999'))
 Start-Reader
 Test-UX ((Text-Of 1017) -match 'AYT' -and (Text-Of 1008) -match 'menciptakan') 'bad saved edition/location falls back to safe opening chapter'
 Notify 1106
 Test-UX ((Status) -match '28 pt$') 'bad saved zoom cannot exceed the upper clamp'
 Close-Reader
} finally {
 if($p){if(!$p.HasExited){$p.Kill();$p.WaitForExit()};$p.Dispose()}
 if(Test-Path -LiteralPath $ini){Remove-Item -LiteralPath $ini}
 foreach($dir in @((Join-Path $profile 'AlkitabKlasik'),$profile)){
  if((Test-Path -LiteralPath $dir) -and !(Get-ChildItem -LiteralPath $dir -Force)){Remove-Item -LiteralPath $dir}
 }
}
"{0}/{1} UX checks passed." -f ($nTests-$nFailures),$nTests
if($nFailures){exit 1}
