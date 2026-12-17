param([string]$Binary=(Join-Path $PSScriptRoot '..\build\Alkitab-Klasik.exe'))
$ErrorActionPreference='Stop'
# Big QA from an extracted package; hidden reader windows and disposable profiles only.
# The native probes do not use real clipboard, global input, or system/display settings.
Add-Type -Path (Join-Path $PSScriptRoot 'BibleUiProbe.cs')
Add-Type -TypeDefinition @'
using System;
using System.Runtime.InteropServices;
using System.Text;
public static class BiblePericopeProbe {
 [DllImport("user32.dll")] public static extern uint GetDpiForWindow(IntPtr w);
 [DllImport("user32.dll")] public static extern bool SetWindowPos(IntPtr w,IntPtr after,int x,int y,int width,int height,uint flags);
 [DllImport("user32.dll",CharSet=CharSet.Unicode)] static extern IntPtr SendMessageTimeoutW(IntPtr w,uint msg,IntPtr a,StringBuilder b,uint flags,uint timeout,out IntPtr result);
 [DllImport("user32.dll")] static extern IntPtr GetMenu(IntPtr h);
 [DllImport("user32.dll")] static extern IntPtr GetSubMenu(IntPtr menu,int index);
 [DllImport("user32.dll")] static extern uint GetMenuState(IntPtr menu,uint id,uint flags);
 public static uint State(IntPtr h,uint id) {return GetMenuState(GetSubMenu(GetMenu(h),1),id,0);}
 public static string Text(IntPtr w) {
  var value = new StringBuilder(32768); IntPtr result;
  if(SendMessageTimeoutW(w,0xD,(IntPtr)value.Capacity,value,2,2000,out result)==IntPtr.Zero)
   throw new Exception("RichEdit WM_GETTEXT timed out");
  return value.ToString();
 }
}
'@

$binaryPath=(Resolve-Path -LiteralPath $Binary).Path
$dataDir=Join-Path (Split-Path -Parent $binaryPath) 'data'
$fixtureRoot=Join-Path ([IO.Path]::GetTempPath()) ('qa-pericope-'+[Guid]::NewGuid().ToString('N'))
$p=$null
$h=[IntPtr]::Zero
$checks=0
$failures=0
$cr=[string][char]13
$lf=[string][char]10
$tab=[string][char]9

function Start-Reader([string]$exe,[string]$profile){
 $start=[Diagnostics.ProcessStartInfo]::new()
 $start.FileName=$exe; $start.WindowStyle=[Diagnostics.ProcessWindowStyle]::Hidden; $start.Arguments='--no-guide'
 $start.WorkingDirectory=[IO.Path]::GetTempPath(); $start.UseShellExecute=$false
 $start.EnvironmentVariables['LOCALAPPDATA']=$profile
 $script:p=[Diagnostics.Process]::Start($start)
 foreach($i in 1..60){
  Start-Sleep -Milliseconds 125
  if($p.HasExited){throw "App exited before test: $($p.ExitCode)"}
  foreach($w in [BibleUi]::Top([uint32]$p.Id)){
   if(([BibleUi]::Text($w) -like '*Alkitab*') -and ([BibleUi]::Kids($w).Count -gt 10)){
    $script:h=$w; return
   }
  }
 }
 throw 'No main window from the hidden isolated test app.'
}
function Control([int]$id){
 foreach($child in [BibleUi]::Kids($h)){if([BibleUi]::GetDlgCtrlID($child) -eq $id){return $child}}
 throw "Control $id missing in isolated test app."
}
function Text-Of([int]$id){[BibleUi]::Text((Control $id))}
function Cmd([int]$id,[int]$notice=0,[IntPtr]$child=[IntPtr]::Zero){
 [void][BibleUi]::Send($h,0x111,($id -bor ($notice -shl 16)),$child)
}
function Find-Passage([string]$q,[int]$button=1011){
 [BibleUi]::SetText((Control 1009),$q)
 Cmd $button 0 (Control $button)
}
function Switch-Edition([int]$index,[string]$edition){
 $combo=Control 1001
 [void][BibleUi]::Send($combo,0x14e,$index,[IntPtr]::Zero)
 Cmd 1001 1 $combo
 if((Text-Of 1017) -notmatch [regex]::Escape($edition)){throw "Expected installed edition $edition after switching."}
}
function Assert-Pericope([bool]$ok,[string]$description){
 $script:checks++
 if($ok){"PASS $description"}
 else{
  $script:failures++
  $status=if($h -ne [IntPtr]::Zero){Text-Of 1016}else{'(reader closed)'}
  "FAIL $description | Status: $status"
 }
}
function Menu-State { [BiblePericopeProbe]::State($h,1141) }
function Toggle-Available {
 $state=Menu-State
 $state -ne [uint32]::MaxValue -and ($state -band 3) -eq 0
}
function Toggle-Checked {
 $state=Menu-State
 $state -ne [uint32]::MaxValue -and ($state -band 8) -ne 0
}
function Reader-Text {
 [BiblePericopeProbe]::Text((Control 1008)).Replace($cr+$lf,$cr).Replace($lf,$cr)
}
function Inspect-Verse([int]$verse){
 $reader=Control 1008
 $body=Reader-Text
 $anchor=[regex]::Match($body,'(?:^|\r)(?<n>'+[regex]::Escape([string]$verse)+')  ')
 if(!$anchor.Success){throw "Expected verse $verse not found in rendered reader."}
 $start=$anchor.Groups['n'].Index
 $sel=[BibleUi]::Send($reader,0xb0,0,[IntPtr]::Zero)
 $line=[BibleUi]::Send($reader,0x436,0,[IntPtr]$start)
 $top=[BibleUi]::Send($reader,0xce,0,[IntPtr]::Zero)
 [pscustomobject]@{
  Number=$verse; Start=$start; Caret=($sel -band 0xffff)
  SelectionEnd=(($sel -shr 16) -band 0xffff); VisualLine=$line; FirstLine=$top
 }
}
function Heading-Before([string]$body,[string[]]$titleLines,[int]$verse){
 $escaped=@($titleLines | ForEach-Object {[regex]::Escape($_)})
 $pattern='(?:^|\r)'+($escaped -join '(?:\r[ \t]*)+')+'(?:\r[ \t]*)+'+$verse+'  '
 [regex]::IsMatch($body,$pattern,[Text.RegularExpressions.RegexOptions]::CultureInvariant)
}
function Find-Heading([string]$headings,[string]$book,[int]$chapter,[int]$verse){
 $prefix=$book+$tab+$chapter+$tab+$verse+$tab
 $reader=[IO.StreamReader]::new($headings,[Text.Encoding]::UTF8,$true)
 try{
  while(($line=$reader.ReadLine()) -ne $null){
   if($line.StartsWith($prefix,[StringComparison]::Ordinal)){return $line.Substring($prefix.Length)}
  }
  throw "Exact required source heading missing at $book $chapter verse $verse."
 } finally {$reader.Dispose()}
}
function Close-Reader {
 [void][BibleUi]::Send($h,0x10,0,[IntPtr]::Zero)
 if(!$p.WaitForExit(5000)){throw 'Graceful test-app close timed out.'}
 $p.Dispose(); $script:p=$null; $script:h=[IntPtr]::Zero
}
function Copy-Case([string]$name,[switch]$Malformed){
 $caseDir=Join-Path $fixtureRoot $name
 $destData=Join-Path $caseDir 'data'
 [void][IO.Directory]::CreateDirectory($destData)
 $exe=Join-Path $caseDir 'Alkitab-Klasik.exe'
 Copy-Item -LiteralPath $binaryPath -Destination $exe
 Copy-Item -LiteralPath (Join-Path $dataDir 'ayt.tsv') -Destination (Join-Path $destData 'ayt.tsv')
 if($Malformed){
  Copy-Item -LiteralPath (Join-Path $dataDir 'AYT-HEADINGS-NOTICE.txt') -Destination (Join-Path $destData 'AYT-HEADINGS-NOTICE.txt')
  # Valid-looking first row must not leak through a malformed, partially parsed sidecar.
  $bad='Yohanes'+$tab+'3'+$tab+'1'+$tab+'QA TITLE MUST NOT BE SHOWN'+$lf+'deliberately invalid row'+$lf
  [IO.File]::WriteAllText((Join-Path $destData 'ayt-headings.tsv'),$bad,[Text.UTF8Encoding]::new($false))
 }
 return $exe
}
function Clean-Case([string]$name){
 $caseDir=Join-Path $fixtureRoot $name
 foreach($relative in @('Alkitab-Klasik.exe','data\ayt.tsv','data\AYT-HEADINGS-NOTICE.txt','data\ayt-headings.tsv')){
  $file=Join-Path $caseDir $relative
  if(Test-Path -LiteralPath $file -PathType Leaf){Remove-Item -LiteralPath $file}
 }
 foreach($dir in @((Join-Path $caseDir 'data'),$caseDir)){
  if((Test-Path -LiteralPath $dir -PathType Container) -and !(Get-ChildItem -LiteralPath $dir -Force)){Remove-Item -LiteralPath $dir}
 }
}
function Clean-Profile([string]$name){
 $profile=Join-Path $fixtureRoot $name
 $settingsDir=Join-Path $profile 'AlkitabKlasik'
 $ini=Join-Path $settingsDir 'settings.ini'
 if(Test-Path -LiteralPath $ini -PathType Leaf){Remove-Item -LiteralPath $ini}
 foreach($dir in @($settingsDir,$profile)){
  if((Test-Path -LiteralPath $dir -PathType Container) -and !(Get-ChildItem -LiteralPath $dir -Force)){Remove-Item -LiteralPath $dir}
 }
}

try {
 $headings=Join-Path $dataDir 'ayt-headings.tsv'
 $notice=Join-Path $dataDir 'AYT-HEADINGS-NOTICE.txt'
 if(!(Test-Path -LiteralPath $headings -PathType Leaf) -or !(Test-Path -LiteralPath $notice -PathType Leaf)){
  throw 'Extracted portable package must ship the exact AYT heading sidecar and attributed notice.'
 }
 $headingsHash=(Get-FileHash -LiteralPath $headings -Algorithm SHA256).Hash
 $versesHash=(Get-FileHash -LiteralPath (Join-Path $dataDir 'ayt.tsv') -Algorithm SHA256).Hash
 $gen=Find-Heading $headings 'Kejadian' 1 1
 $first=Find-Heading $headings 'Yohanes' 3 1
 $mid=Find-Heading $headings 'Yohanes' 3 22
 $luk=(Find-Heading $headings 'Lukas' 15 11) -split '<br/>'
 $mzm=(Find-Heading $headings 'Mazmur' 1 1) -split '<br/>'
 Assert-Pericope ($gen -ceq 'Permulaan Penciptaan' -and $first -ceq 'Arti Dilahirkan Kembali' -and
                 $mid -ceq 'Yohanes Bersaksi tentang Yesus' -and $luk.Count -eq 2 -and $mzm.Count -eq 3) 'published test anchors exist verbatim in the extracted sidecar'
 $fresh=Join-Path $fixtureRoot 'profile-valid'
 Start-Reader $binaryPath $fresh
 Assert-Pericope ((Text-Of 1017) -match 'AYT' -and (Toggle-Available) -and (Toggle-Checked)) 'fresh packaged AYT enables and checks the heading menu'
 Find-Passage 'Kej 1:1'
 Assert-Pericope (Heading-Before (Reader-Text) @($gen) 1) 'official Genesis chapter opening title appears before verse 1'
 $s=Inspect-Verse 1
 Assert-Pericope ($s.Caret -eq $s.Start -and $s.SelectionEnd -eq $s.Start -and $s.Start -gt 0) 'jump to first verse lands on its number, after the title'

 Find-Passage 'Yoh 3:22'
 $body=Reader-Text
 Assert-Pericope ((Heading-Before $body @($first) 1) -and (Heading-Before $body @($mid) 22)) 'same rendered chapter shows official headings at verse 1 and verse 22'
 $s=Inspect-Verse 22
 Assert-Pericope ((Text-Of 1016) -match '3:22' -and $s.Caret -eq $s.Start -and $s.VisualLine -ge $s.FirstLine) 'mid-chapter exact reference jumps to displayed verse 22 and not to the title'

 Find-Passage 'Yoh 3:21-23'
 $range=Inspect-Verse 21
 Assert-Pericope ((Text-Of 1016) -match '3:21-23' -and $range.Caret -eq $range.Start -and
                 $range.SelectionEnd -eq $range.Start -and (Heading-Before (Reader-Text) @($mid) 22)) 'same-chapter selected range crossing the heading anchors caret at verse 21'
 $s=Inspect-Verse 22
 # Keep an actual body selection while the total character positions move.
 [void][BibleUi]::Send((Control 1008),0xb1,($s.Start+4),[IntPtr]($s.Start+9))
 Cmd 1141
 $off=Inspect-Verse 22
 Assert-Pericope (!(Toggle-Checked) -and (Toggle-Available) -and
                  !(Reader-Text).Contains($first) -and !(Reader-Text).Contains($mid)) 'AYT toggle hides both titles but keeps the edition capable'
 Assert-Pericope ($off.Caret -eq ($off.Start+4) -and $off.SelectionEnd -eq ($off.Start+9) -and
                 $off.Start -lt $s.Start) 'toggle relocates selection by verse and in-verse offsets, not absolute character position'
 Cmd 1141
 $back=Inspect-Verse 22
 Assert-Pericope ((Toggle-Checked) -and $back.Caret -eq ($back.Start+4) -and $back.SelectionEnd -eq ($back.Start+9) -and
                 (Heading-Before (Reader-Text) @($mid) 22)) 'toggle on restores the heading and same verse selection'
 $headingChar=(Reader-Text).IndexOf($mid,[StringComparison]::Ordinal)
 if($headingChar -lt 0){throw 'Visible mid-chapter heading missing for anchor check.'}
 [void][BibleUi]::Send((Control 1008),0xb1,($headingChar+1),[IntPtr]($headingChar+1))
 Cmd 1141
 $mapped=Inspect-Verse 22
 Assert-Pericope ($mapped.Caret -eq $mapped.Start -and $mapped.SelectionEnd -eq $mapped.Start) 'a caret in the title maps to that title anchor verse, not the preceding verse'
 Cmd 1141

 # Search remains verse-text-only; this known exact heading is not a phrase in Yohanes 3 verse text.
 [void][BibleUi]::Send((Control 1010),0x14e,2,[IntPtr]::Zero)
 Cmd 1010 1 (Control 1010)
 Find-Passage $mid
 Assert-Pericope ((Text-Of 1016) -match 'Tidak ada ayat' -and (Reader-Text).Contains($mid)) 'search does not mis-index visible heading text as an ayat hit'
 Find-Passage 'Yoh 3:16'
 $v16=Inspect-Verse 16
 Assert-Pericope ((Text-Of 1016) -match '3:16' -and $v16.Caret -eq $v16.Start) 'direct verse lookup remains exact in the titled chapter'

 Find-Passage 'Luk 15:11'
 $l=Reader-Text
 Assert-Pericope ((Heading-Before $l $luk 11) -and $l -notmatch '<br\s*/?>') 'official Lukas title line break renders as text lines, never raw HTML'
 Find-Passage 'Mzm 1:1'
 Assert-Pericope (Heading-Before (Reader-Text) $mzm 1) 'multi-line publisher heading retains all lines before Mazmur 1:1'

 Find-Passage 'Yoh 3:22'
 Cmd 1141
 Switch-Edition 1 'AGS'
 Find-Passage 'Yoh 3:22'
 $a=Inspect-Verse 22
 Assert-Pericope (!(Toggle-Available) -and !(Toggle-Checked) -and $a.Caret -eq $a.Start -and
                 !(Reader-Text).Contains($first) -and !(Reader-Text).Contains($mid)) 'AGS gets exact verse navigation but no AYT heading labels'
 Switch-Edition 2 'WEB'
 Find-Passage 'John 3:22'
 $w=Inspect-Verse 22
 Assert-Pericope (!(Toggle-Available) -and !(Toggle-Checked) -and $w.Caret -eq $w.Start -and
                 !(Reader-Text).Contains($first) -and !(Reader-Text).Contains($mid)) 'WEB gets exact verse navigation but no AYT heading labels'
 Switch-Edition 0 'AYT'
 Find-Passage 'Yoh 3:22'
 Assert-Pericope ((Toggle-Available) -and !(Toggle-Checked) -and !(Reader-Text).Contains($mid)) 'returning to AYT retains the session toggle choice'
 Close-Reader
 Start-Reader $binaryPath $fresh
 $restored=Inspect-Verse 22
 Assert-Pericope ((Toggle-Available) -and (Toggle-Checked) -and $restored.Caret -eq $restored.Start -and
                 (Heading-Before (Reader-Text) @($mid) 22)) 'restart keeps saved verse but defaults to headings on'
 Close-Reader

 $none=Copy-Case 'no-sidecar'
 Start-Reader $none (Join-Path $fixtureRoot 'profile-no-sidecar')
 Find-Passage 'Yoh 3:22'
 $plain=Inspect-Verse 22
 Assert-Pericope ((Text-Of 1017) -match 'AYT' -and $plain.Caret -eq $plain.Start -and
                 !(Toggle-Available) -and !(Reader-Text).Contains($first) -and !(Reader-Text).Contains($mid)) 'AYT without sidecar still reads exact verses with no fabricated headings'
 Close-Reader

 $invalid=Copy-Case 'malformed-sidecar' -Malformed
 Start-Reader $invalid (Join-Path $fixtureRoot 'profile-malformed')
 Find-Passage 'Yoh 3:1'
 $safe=Inspect-Verse 1
 $fallback=Reader-Text
 Assert-Pericope ((Text-Of 1017) -match 'AYT' -and $safe.Caret -eq $safe.Start -and
                 !(Toggle-Available) -and !$fallback.Contains('QA TITLE MUST NOT BE SHOWN') -and
                 !$fallback.Contains($first) -and !$fallback.Contains($mid)) 'malformed sidecar fails closed without displaying a partial invented heading or disturbing verses'
 Close-Reader

 Assert-Pericope ((Get-FileHash -LiteralPath $headings -Algorithm SHA256).Hash -eq $headingsHash -and
                 (Get-FileHash -LiteralPath (Join-Path $dataDir 'ayt.tsv') -Algorithm SHA256).Hash -eq $versesHash) 'extracted official headings and AYT text remain byte-identical'
} finally {
 if($p){if(!$p.HasExited){$p.Kill();$p.WaitForExit()};$p.Dispose()}
 foreach($profile in @('profile-valid','profile-no-sidecar','profile-malformed')){Clean-Profile $profile}
 foreach($name in @('no-sidecar','malformed-sidecar')){Clean-Case $name}
 if((Test-Path -LiteralPath $fixtureRoot -PathType Container) -and !(Get-ChildItem -LiteralPath $fixtureRoot -Force)){Remove-Item -LiteralPath $fixtureRoot}
}
"{0}/{1} native pericope UI checks passed." -f ($checks-$failures),$checks
if($failures){exit 1}
