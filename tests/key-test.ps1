# The Golem Key app test, on GitHub's Windows computer (PLAN 1.2d).
# Takes the app exactly as GOLEM2.0's first start left it in the letterbox (seed included), runs
# it in test mode (no window), logs in on its text port and checks, like a person would:
#   the app makes its own pendrive from the seed; GOLEM2.0 starts with the same password;
#   memory is auto (at most 4 GB); internet is off at start and "doas wifi" turns it on;
#   saves: make, list, delete; "doas poweroff" shuts down properly and the app ends by itself;
#   nothing is left behind on the laptop (temp and app-data folders).
param([string]$App)
$ErrorActionPreference = 'Stop'
$dir  = Join-Path (Resolve-Path $App) 'golem-key'
$log  = Join-Path $dir 'serial.log'
# (Write-Host, so the words show even inside "| Out-Null")
function Fail($why) { Write-Host "FAIL: $why"; Write-Host "---- the last thing on the text port ----"; if (Test-Path $log) { Get-Content $log -Tail 60 | Write-Host }; exit 1 }
function Ok($what)  { Write-Host "OK: $what" }

# What's in the laptop's temp and app-data folders before (to check nothing is left behind).
$watch = @($env:TEMP, $env:APPDATA, $env:LOCALAPPDATA)
$before = $watch | ForEach-Object { Get-ChildItem $_ -Force -ErrorAction SilentlyContinue | ForEach-Object FullName }

if (-not (Test-Path "$dir\seed.img")) { Fail "no seed.img: the first start didn't prepare the app" }
Write-Host "seed.img: $((Get-Item "$dir\seed.img").Length / 1MB) MB"
$env:GOLEMKEY_TEST = '1'
$proc = Start-Process powershell -ArgumentList '-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', "`"$dir\key.ps1`"" -PassThru -NoNewWindow
for ($i = 0; $i -lt 600 -and -not (Test-Path "$dir\test-port.txt"); $i++) { Start-Sleep 1 }
if (-not (Test-Path "$dir\golem-key.qcow2")) { Fail "the app didn't make its own pendrive" }
if (Test-Path "$dir\seed.img") { Fail "the seed wasn't removed after use" }
Ok "the app made its own pendrive from the seed (and removed the seed)"

function Plug {   # (re)connect to the text port (GOLEM2.0 restarts when a save is loaded; a new port each start)
    $script:c = $null
    for ($i = 0; $i -lt 300 -and -not $script:c; $i++) {
        if ($proc.HasExited) { Fail "the app ended by itself (exit code $($proc.ExitCode))" }
        try { $port = [int](Get-Content "$dir\test-port.txt"); $script:c = [Net.Sockets.TcpClient]::new('127.0.0.1', $port) } catch { Start-Sleep -Milliseconds 300 } }
    if (-not $script:c) { Fail "can't reach the text port" }
    $script:s = $script:c.GetStream(); $script:seen = ''
}
$buf = New-Object byte[] 4096
Plug
function Wait([string[]]$words, [int]$timeout = 120, [string]$password) {
    $end = (Get-Date).AddSeconds($timeout)
    while ((Get-Date) -lt $end) {
        foreach ($w in $words) {                       # (it may already have arrived)
            $i = $script:seen.IndexOf($w)
            if ($i -ge 0) { $script:seen = $script:seen.Substring($i + $w.Length); return $w }
        }
        if ($s.DataAvailable) {
            $n = $s.Read($buf, 0, $buf.Length); $t = [Text.Encoding]::UTF8.GetString($buf, 0, $n)
            Add-Content $log $t -NoNewline; $script:seen += $t
            $last = ($script:seen -split "`n")[-1].ToLower()
            if ($password -and $last.Contains('password:')) { $script:seen = ''; Send $password }
        } else { Start-Sleep -Milliseconds 200 }
        if ($proc.HasExited) { Fail "the app ended by itself while waiting for $words" }
    }
    Fail "waited $timeout s for $words, never saw it"
}
function Send($line) { Start-Sleep -Milliseconds 500; $b = [Text.Encoding]::UTF8.GetBytes("$line`r"); $s.Write($b, 0, $b.Length) }

# No fast mode on GitHub's Windows computer, so the first start (making room B and the data room) is slow.
if ((Wait 'your password:', 'login:' 1800) -eq 'your password:') { Send 'arise'; Wait 'login:' 600 | Out-Null }   # (the rooms are locked)
Send 'lilgolemwitch'
Wait 'assword:' | Out-Null; Send 'arise'
if ((Wait '$ ', 'incorrect' 60) -ne '$ ') { Fail "login refused: the password isn't the pendrive's" }
Ok "GOLEM2.0 started inside the app; logged in with the pendrive's password"

Send "grep -q ' /home ' /proc/mounts && echo DATA-`$((40+2))"; Wait 'DATA-42' | Out-Null; Wait '$ ' | Out-Null
Ok "the app's own data room was made and is in use"

Send "[ `$(grep MemTotal /proc/meminfo | tr -s ' ' | cut -d' ' -f2) -le 4194304 ] && echo MEM-`$((40+2))"
Wait 'MEM-42' | Out-Null; Wait '$ ' | Out-Null
Ok "memory is at most 4 GB"

Send "curl -s -m 8 -o /dev/null https://github.com && echo NET-ON || echo NET-OFF-`$((40+2))"
Wait 'NET-OFF-42' 60 | Out-Null; Wait '$ ' | Out-Null
Ok "internet is off at start"
Send "doas lantern lit"; Wait 'The Lantern is lit' 60 'arise' | Out-Null; Wait '$ ' | Out-Null
Send "doas wifi"; if ((Wait "Windows' connection.", 'Is Windows online?' 120 'arise') -ne "Windows' connection.") { Fail "doas wifi didn't get online" }
Wait '$ ' | Out-Null
Send "curl -s -m 20 -o /dev/null https://github.com && echo ONLINE-`$((40+2))"; Wait 'ONLINE-42' 60 | Out-Null; Wait '$ ' | Out-Null
Ok "doas wifi turned the internet on through Windows' connection"

# The friend's files: always open to GOLEM2.0 in the app (see, copy, change); Windows sees only SWAP.
$ft = 'C:\friendtest'; New-Item -ItemType Directory -Force $ft | Out-Null
Set-Content -NoNewline "$ft\hello.txt" 'hi from Windows'
$big = New-Object byte[] 200000; (New-Object Random 7).NextBytes($big); [IO.File]::WriteAllBytes("$ft\big.bin", $big)
$bigSum = (Get-FileHash "$ft\big.bin" -Algorithm SHA256).Hash.ToLower()
Send "doas friend ls 'C:\friendtest'"; Wait 'big.bin' 60 'arise' | Out-Null; Wait '$ ' | Out-Null
Send "doas friend get 'C:\friendtest\hello.txt'; doas friend get 'C:\friendtest\big.bin'"; Wait 'big.bin (200000 bytes)' 300 'arise' | Out-Null; Wait '$ ' | Out-Null
Send "cat ~/hello.txt; echo; sha256sum ~/big.bin"
if ((Wait $bigSum, 'No such' 60) -ne $bigSum) { Fail "a 200 KB file came over changed (or not at all)" }
Wait '$ ' | Out-Null
Send "echo changed-by-golem > ~/hello.txt; doas friend put ~/hello.txt 'C:\friendtest'; doas friend swap put ~/big.bin"
Wait 'SWAP\big.bin (200000 bytes)' 300 'arise' | Out-Null; Wait '$ ' | Out-Null
if ((Get-Content "$ft\hello.txt" -Raw).Trim() -ne 'changed-by-golem') { Fail "changing a friend's file from GOLEM2.0 didn't reach Windows" }
$swapBig = Join-Path (Split-Path -Parent $dir) 'SWAP\big.bin'
if (-not (Test-Path $swapBig) -or (Get-FileHash $swapBig -Algorithm SHA256).Hash.ToLower() -ne $bigSum) { Fail "the file put into SWAP didn't arrive whole" }
Ok "the friend's files: GOLEM2.0 lists, copies and changes them (a 200 KB file arrives whole); SWAP gets files for Windows"
Remove-Item -Recurse -Force $ft, (Split-Path -Parent $swapBig)

Send "doas save make test-save"; if ((Wait 'Saved.', 'ERROR' 900 'arise') -ne 'Saved.') { Fail "making a save failed" }
Wait '$ ' | Out-Null
Send "doas save list"; Wait 'test-save' 60 'arise' | Out-Null; Wait '$ ' | Out-Null
Send "doas save delete test-save"; if ((Wait 'Deleted.', 'ERROR' 300 'arise') -ne 'Deleted.') { Fail "deleting a save failed" }
Wait '$ ' | Out-Null
Ok "saves: made, listed and deleted"

Send "echo before > ~/marker; echo MARK-`$((40+2))"; Wait 'MARK-42' | Out-Null; Wait '$ ' | Out-Null
Send "doas save make s1"; if ((Wait 'Saved.', 'ERROR' 900 'arise') -ne 'Saved.') { Fail "making a save failed" }
Wait '$ ' | Out-Null
Send "echo after > ~/marker"; Wait '$ ' | Out-Null
Send "doas save load s1"; Wait 'restarts into' 120 'arise' | Out-Null
$c.Close(); Remove-Item "$dir\test-port.txt"
for ($i = 0; $i -lt 300 -and -not (Test-Path "$dir\test-port.txt"); $i++) { if ($proc.HasExited) { Fail "the app ended instead of restarting into the save" }; Start-Sleep 1 }
Plug
if ((Wait 'your password:', 'login:' 1800) -eq 'your password:') { Send 'arise'; Wait 'login:' 600 | Out-Null }   # (the rooms are locked)
Send 'lilgolemwitch'; Wait 'assword:' | Out-Null; Send 'arise'; Wait '$ ' 60 | Out-Null
Send "cat ~/marker"; if ((Wait 'before', 'after' 60) -ne 'before') { Fail "loading the save didn't bring the file back as it was" }
Wait '$ ' | Out-Null
Ok "loading a save restarted GOLEM2.0 into it (a file changed after saving came back as it was)"

Send "doas poweroff"   # (no password for doas: the Shadow Lantern way)
if (-not $proc.WaitForExit(300000)) { Fail "the app didn't end after GOLEM2.0 switched off" }
Ok "doas poweroff shut GOLEM2.0 down properly and the app ended by itself"

Remove-Item "$dir\test-port.txt" -ErrorAction SilentlyContinue
$after = $watch | ForEach-Object { Get-ChildItem $_ -Force -ErrorAction SilentlyContinue | ForEach-Object FullName }
$new = $after | Where-Object { $before -notcontains $_ } | Where-Object { $_ -match 'qemu|golem|sdl|msys' }
if ($new) { Fail "left behind on the laptop: $new" }
Ok "nothing left behind on the laptop"
