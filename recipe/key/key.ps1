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
#   SAVE name / LOAD name / DELETE name / LIST   game-like saves (QEMU snapshots: everything)
#   NET ON / NET OFF                             internet through Windows' connection
# Test mode (GOLEMKEY_TEST=1): no window; the text port is a private line whose number goes into
# test-port.txt, so the Windows test can log in and type (tests/key-test.ps1).
$ErrorActionPreference = 'Stop'
$here   = Split-Path -Parent $MyInvocation.MyCommand.Path
$engine = Join-Path $here 'engine'
$disk   = Join-Path $here 'golem-key.qcow2'
$vars   = Join-Path $here 'vars.qcow2'
$seed   = Join-Path $here 'seed.img'
$test   = $env:GOLEMKEY_TEST -eq '1'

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
$qmpPort = FreePort; $keyPort = FreePort

$qargs = @(
    '-name', 'GOLEM2.0', '-L', "$engine\share",
    '-machine', 'q35', '-accel', 'whpx,kernel-irqchip=off', '-accel', 'tcg',   # fast mode if Windows has it on
    '-m', "$mem", '-smp', "$cpus",
    '-drive', "if=pflash,format=raw,readonly=on,file=$engine\share\edk2-x86_64-code.fd",
    '-drive', "if=pflash,format=qcow2,file=$vars",
    '-drive', "if=virtio,format=qcow2,file=$disk",
    '-nic', 'user,model=virtio-net-pci,id=net0',
    '-device', 'virtio-serial-pci',
    '-chardev', "socket,id=key,host=127.0.0.1,port=$keyPort,server=on,wait=off",
    '-device', 'virtserialport,chardev=key,name=golem.key',
    '-qmp', "tcp:127.0.0.1:$qmpPort,server=on,wait=off",
    '-vga', 'std'
)
if ($test) { $serPort = FreePort; Set-Content "$here\test-port.txt" $serPort
             $qargs += @('-display', 'none', '-serial', "tcp:127.0.0.1:$serPort,server=on,wait=off") }
else       { $qargs += @('-display', 'sdl,window-close=off', '-full-screen') }
# (window-close=off: QEMU's close button would switch GOLEM2.0 off at once, like pulling the plug.
#  Until our own QEMU can turn it into a proper shutdown, you close GOLEM2.0 from inside it.)

$quoted = $qargs | ForEach-Object { if ($_ -match ' ') { '"' + $_ + '"' } else { $_ } }
$q = Start-Process -FilePath "$engine\qemu-system-x86_64w.exe" -ArgumentList $quoted -PassThru

function Connect($port) {
    for ($i = 0; $i -lt 100; $i++) {
        try { $c = [System.Net.Sockets.TcpClient]::new('127.0.0.1', $port); return $c } catch { Start-Sleep -Milliseconds 200 }
        if ($q.HasExited) { exit 1 }
    }
    throw "can't reach QEMU"
}
$qmp = Connect $qmpPort
$qr = [IO.StreamReader]::new($qmp.GetStream()); $qw = [IO.StreamWriter]::new($qmp.GetStream()); $qw.AutoFlush = $true
[void]$qr.ReadLine()                                   # QEMU's greeting
function Qmp($cmd) {
    $qw.WriteLine($cmd)
    while ($true) { $l = $qr.ReadLine(); if ($l -notmatch '"event"') { return $l } }   # skip event lines
}
function Hmp($line) {
    $r = Qmp ('{"execute":"human-monitor-command","arguments":{"command-line":"' + $line + '"}}')
    return ($r | ConvertFrom-Json).return
}
[void](Qmp '{"execute":"qmp_capabilities"}')
[void](Qmp '{"execute":"set_link","arguments":{"name":"net0","up":false}}')   # internet off at start

$key = Connect $keyPort
$kr = [IO.StreamReader]::new($key.GetStream()); $kw = [IO.StreamWriter]::new($key.GetStream()); $kw.AutoFlush = $true
$kw.NewLine = "`n"
$pending = $kr.ReadLineAsync()

# 3. Serve GOLEM2.0's requests until it switches itself off.
while (-not $q.HasExited) {
    if (-not $pending.Wait(300)) { continue }
    $line = $pending.Result; if ($null -eq $line) { break }
    $pending = $kr.ReadLineAsync()
    $cmd, $name = ($line.Trim() -split ' ', 2)
    if ($name -and $name -notmatch '^[A-Za-z0-9_-]{1,40}$') { $kw.WriteLine('ERROR names may use letters, digits, - and _ only'); continue }
    switch ($cmd) {
        'SAVE'   { $out = Hmp "savevm $name"; if ($out) { $kw.WriteLine("ERROR $out".Trim()) } else { $kw.WriteLine('OK') } }
        'LOAD'   { $out = Hmp "loadvm $name"; if ($out) { $kw.WriteLine("ERROR $out".Trim()) } else { $kw.WriteLine('OK') } }
        'DELETE' { $out = Hmp "delvm $name";  if ($out) { $kw.WriteLine("ERROR $out".Trim()) } else { $kw.WriteLine('OK') } }
        'LIST'   {
            $names = @(); $inTable = $false
            foreach ($l in ((Hmp 'info snapshots') -split "`r?`n")) {
                if ($l -match '^ID\s+TAG') { $inTable = $true; continue }
                if ($inTable -and $l.Trim() -eq '') { break }
                if ($inTable) { $names += ($l.Trim() -split '\s+')[1] }
            }
            $kw.WriteLine('OK ' + ($names -join ' '))
        }
        'NET'    { $up = ($name -eq 'ON'); [void](Qmp ('{"execute":"set_link","arguments":{"name":"net0","up":' + "$up".ToLower() + '}}')); $kw.WriteLine('OK') }
        default  { $kw.WriteLine('ERROR unknown request') }
    }
}
$q.WaitForExit()
