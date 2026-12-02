# The Golem Key app: runs GOLEM2.0 inside Windows, on a pretend computer (QEMU).
# Started by GOLEM-KEY.cmd. Installs nothing, needs no admin, and leaves nothing behind:
# everything it makes stays in this folder on the pendrive.
#
# This folder (GOLEMBOX\golem-key):
#   engine\            QEMU (from MSYS2) and its firmware
#   seed.img           made by GOLEM2.0's first start from the boot menu: a copy of the start room
#                      and the system room (so the password is the same). Used once, then deleted.
#   golem-key.qcow2    the app's own pendrive (rooms A and B, data room) and all its saves
#   vars.qcow2         the pretend computer's UEFI settings
#
# GOLEM2.0 inside talks to this script through a private line (virtio port "golem.key"):
#   SAVE name / LOAD name / DELETE name / LIST   game-like saves (disk snapshots; loading restarts into it)
#   NET ON / NET OFF                             internet through Windows' connection
#   FILES / GET / PUT / SWAP                     the friend's files (see Files below); the SWAP folder
# Windows sees only the SWAP folder (GOLEMBOX\SWAP): everything else of GOLEM2.0's is inside the
# app's pendrive, locked with your password.
# Test mode (GOLEMKEY_TEST=1): no window; the text port is a private line whose number goes into
# test-port.txt, so the Windows test can log in and type (tests/key-test.ps1).
$ErrorActionPreference = 'Stop'
$here   = Split-Path -Parent $MyInvocation.MyCommand.Path
$engine = Join-Path $here 'engine'
$disk   = Join-Path $here 'golem-key.qcow2'
$vars   = Join-Path $here 'vars.qcow2'
$seed   = Join-Path $here 'seed.img'
$test   = $env:GOLEMKEY_TEST -eq '1'

# The friend's files, always open to GOLEM2.0 in the app (the Council, 2 Dec): it may see, copy and
# change them. Paths and names travel as base64 (any letters, spaces), files in 64 KB pieces.
#   FILES            the drives, and the SWAP folder      FILES path       what's in a folder
#   GET at path      a 64 KB piece of a file ("OK size piece")
#   PUT at path data write a piece (at 0 the file starts over)   SWAP   the SWAP folder's path
$swap = Join-Path (Split-Path -Parent $here) 'SWAP'
function B64($s) { [Convert]::ToBase64String([Text.Encoding]::UTF8.GetBytes([string]$s)) }
function Un64($s) { [Text.Encoding]::UTF8.GetString([Convert]::FromBase64String($s)) }
function Files($cmd, $rest) {
    try {
        $a = @(); if ($rest) { $a = @($rest -split ' ') }
        switch ($cmd) {
            'SWAP'  { [void](New-Item -ItemType Directory -Force $swap); return 'OK ' + (B64 $swap) }
            'FILES' {
                if ($a.Count -eq 0) {
                    [void](New-Item -ItemType Directory -Force $swap)
                    $e = @(Get-PSDrive -PSProvider FileSystem | ForEach-Object { B64 ('D|' + $_.Root) }) + @(B64 ('D|' + $swap))
                    return 'OK ' + ($e -join ' ') }
                $e = @(Get-ChildItem -LiteralPath (Un64 $a[0]) -Force -ErrorAction Stop | ForEach-Object {
                    if ($_.PSIsContainer) { B64 ('D|' + $_.Name) } else { B64 ('F|' + $_.Length + '|' + $_.Name) } })
                return 'OK ' + ($e -join ' ') }
            'GET'   {
                $fs = [IO.File]::Open((Un64 $a[1]), 'Open', 'Read', 'ReadWrite')
                try { $fs.Position = [long]$a[0]; $buf = New-Object byte[] 65536; $n = $fs.Read($buf, 0, 65536)
                      return "OK $($fs.Length) " + [Convert]::ToBase64String($buf, 0, $n) } finally { $fs.Close() } }
            'PUT'   {
                $off = [long]$a[0]; $d = [byte[]]@(); if ($a.Count -gt 2) { $d = [Convert]::FromBase64String($a[2]) }
                $fs = [IO.File]::Open((Un64 $a[1]), $(if ($off -eq 0) { 'Create' } else { 'OpenOrCreate' }), 'Write')
                try { $fs.Position = $off; $fs.Write($d, 0, $d.Length) } finally { $fs.Close() }
                return 'OK' }
        }
    } catch { return 'ERROR ' + ($_.Exception.Message -replace '[\r\n]+', ' ') }
}

function Say($text) {
    if ($test) { Write-Output $text; return }
    Add-Type -AssemblyName PresentationFramework
    [void][System.Windows.MessageBox]::Show($text, 'GOLEM2.0')
}

# 1. First run on this pendrive: make the app's own pendrive from the seed.
if (-not (Test-Path $disk)) {
    if (-not (Test-Path $seed)) {
        Say "Start GOLEM2.0 once from the boot menu first (it prepares the app), then try again."; exit 1
    }
    & "$engine\qemu-img.exe" convert -O qcow2 $seed $disk
    & "$engine\qemu-img.exe" resize -q $disk 16G
    Remove-Item $seed
}
if (-not (Test-Path $vars)) {
    & "$engine\qemu-img.exe" convert -O qcow2 "$engine\share\edk2-i386-vars.fd" $vars
}

# 2. Size the pretend computer: half this laptop's memory (at most 4 GB), half its cores (at most 4).
$ram  = (Get-CimInstance Win32_ComputerSystem).TotalPhysicalMemory
$mem  = [math]::Min(4096, [math]::Floor($ram / 2MB))
$cpus = [math]::Max(1, [math]::Min(4, [math]::Floor([Environment]::ProcessorCount / 2)))

# Two private lines on this laptop only (127.0.0.1): QEMU's control line and GOLEM2.0's line.
function FreePort { $l = [System.Net.Sockets.TcpListener]::new([Net.IPAddress]::Loopback, 0); $l.Start(); $p = $l.LocalEndpoint.Port; $l.Stop(); $p }

function Connect($port) {
    for ($i = 0; $i -lt 100; $i++) {
        try { $c = [System.Net.Sockets.TcpClient]::new('127.0.0.1', $port); return $c } catch { Start-Sleep -Milliseconds 200 }
        if ($script:q.HasExited) { exit 1 }
    }
    throw "can't reach QEMU"
}
function Qmp($cmd) {   # one request on QEMU's control line; returns its answer (event lines are skipped)
    $script:qw.WriteLine($cmd)
    while ($true) { $l = $script:qr.ReadLine(); if ($l -notmatch '"event"') { return ($l | ConvertFrom-Json) } }
}
function Saves {       # the names of the saves on the app's pendrive
    $b = (Qmp '{"execute":"query-block"}').return | Where-Object { $_.device -eq 'disk' }
    return @($b.inserted.image.snapshots | ForEach-Object { $_.name })
}

# Saves are made on the disk while GOLEM2.0 runs (QEMU's internal snapshots of golem-key.qcow2): each holds
# everything on the app's pendrive (system, settings, your files), but not programs that were running.
# (Saving the running state too isn't possible in Windows' fast mode.) Loading one restarts GOLEM2.0 into it.
$loadNext = $null
do {
    if ($loadNext) { & "$engine\qemu-img.exe" snapshot -a $loadNext $disk; $loadNext = $null }
    $qmpPort = FreePort; $keyPort = FreePort      # (fresh ones at every start: Windows holds closed ones for a while)
    if ($test) { $serPort = FreePort; Set-Content "$here\test-port.txt" $serPort }
    $qargs = @(
        '-name', 'GOLEM2.0', '-L', "$engine\share",
        '-machine', 'q35', '-accel', 'whpx,kernel-irqchip=off', '-accel', 'tcg',   # fast mode if Windows has it on
        '-m', "$mem", '-smp', "$cpus",
        '-drive', "if=pflash,format=raw,readonly=on,file=$engine\share\edk2-x86_64-code.fd",
        '-drive', "if=pflash,format=qcow2,file=$vars",
        '-drive', "if=virtio,format=qcow2,file=$disk,id=disk",
        '-nic', 'user,model=virtio-net-pci,id=net0',
        '-device', 'virtio-serial-pci',
        '-chardev', "socket,id=key,host=127.0.0.1,port=$keyPort,server=on,wait=off",
        '-device', 'virtserialport,chardev=key,name=golem.key',
        '-qmp', "tcp:127.0.0.1:$qmpPort,server=on,wait=off",
        '-vga', 'std'
    )
    if ($test) { $qargs += @('-display', 'none', '-serial', "tcp:127.0.0.1:$serPort,server=on,wait=off") }
    else       { $qargs += @('-display', 'sdl,window-close=off', '-full-screen') }
    # (window-close=off: QEMU's close button would switch GOLEM2.0 off at once, like pulling the plug.
    #  Until our own QEMU can turn it into a proper shutdown, you close GOLEM2.0 from inside it.)
    $quoted = $qargs | ForEach-Object { if ($_ -match ' ') { '"' + $_ + '"' } else { $_ } }
    $q = Start-Process -FilePath "$engine\qemu-system-x86_64w.exe" -ArgumentList $quoted -PassThru

    $qmp = Connect $qmpPort
    $qr = [IO.StreamReader]::new($qmp.GetStream()); $qw = [IO.StreamWriter]::new($qmp.GetStream()); $qw.AutoFlush = $true
    [void]$qr.ReadLine()                                   # QEMU's greeting
    [void](Qmp '{"execute":"qmp_capabilities"}')
    [void](Qmp '{"execute":"set_link","arguments":{"name":"net0","up":false}}')   # internet off at start

    $key = Connect $keyPort
    $kr = [IO.StreamReader]::new($key.GetStream()); $kw = [IO.StreamWriter]::new($key.GetStream()); $kw.AutoFlush = $true
    $kw.NewLine = "`n"
    $pending = $kr.ReadLineAsync()

    # 3. Serve GOLEM2.0's requests until it switches itself off.
    while (-not $q.HasExited) {
        try { if (-not $pending.Wait(300)) { continue }; $line = $pending.Result } catch { break }   # (the line closes when GOLEM2.0 switches off)
        if ($null -eq $line) { break }
        $pending = $kr.ReadLineAsync()
        $cmd, $name = ($line.Trim() -split ' ', 2)
        if ($cmd -in 'FILES', 'GET', 'PUT', 'SWAP') { $kw.WriteLine((Files $cmd $name)); continue }
        if ($name -and $name -notmatch '^[A-Za-z0-9_-]{1,40}$') { $kw.WriteLine('ERROR names may use letters, digits, - and _ only'); continue }
        $arg = '{"device":"disk","name":"' + $name + '"}'
        switch ($cmd) {
            'SAVE'   {   # a save with the same name is replaced (the automatic one before each update)
                if ((Saves) -contains $name) { [void](Qmp ('{"execute":"blockdev-snapshot-delete-internal-sync","arguments":' + $arg + '}')) }
                $r = Qmp ('{"execute":"blockdev-snapshot-internal-sync","arguments":' + $arg + '}')
                if ($r.error) { $kw.WriteLine("ERROR $($r.error.desc)") } else { $kw.WriteLine('OK') } }
            'DELETE' {
                $r = Qmp ('{"execute":"blockdev-snapshot-delete-internal-sync","arguments":' + $arg + '}')
                if ($r.error) { $kw.WriteLine("ERROR $($r.error.desc)") } else { $kw.WriteLine('OK') } }
            'LOAD'   {
                if ((Saves) -contains $name) { $loadNext = $name; $kw.WriteLine('OK RESTART') } else { $kw.WriteLine('ERROR no save with that name') } }
            'LIST'   { $kw.WriteLine('OK ' + ((Saves) -join ' ')) }
            'NET'    { $up = ($name -eq 'ON'); [void](Qmp ('{"execute":"set_link","arguments":{"name":"net0","up":' + "$up".ToLower() + '}}')); $kw.WriteLine('OK') }
            default  { $kw.WriteLine('ERROR unknown request') }
        }
    }
    $q.WaitForExit()
    $qmp.Close(); $key.Close()
} while ($loadNext)
