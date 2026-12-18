# OnePlus 15 (infiniti) RAM boot probe v55 - PRIVATE. Nothing flashed/wiped.
# v54 result: logo stuck, capture 20/20, panel scan OK (121 Hz,
# modelOk 1, phase-aligned vsync), vsyncDelivered 17946, but
# swapBegin/swapEnd stayed 2, zero signal 10, CoreData disk-full x40.
# Root cause found by disassembling IOMobileFramebuffer.framework
# (Darwin 27): notification type 9 is ReqDCPReset, not vsync --
# vsync is type 5, NeedSwap 6, Relbufinfo 7, FrameInfo 3. Since v52
# the kernel sent type 9 at 60 Hz, so CoreAnimation reset the
# display 60x/s (req_dcp_reset_callback -> set_power_state;
# swapWait/power selectors at 120/s) and never committed a frame.
# CA also never enabled VSync/NeedSwap/FrameInfo, IsMainDisplay
# (selector 18) answered 0, GetDisplayArea (29) answered 0x0, and
# SupportedFrameInfo (74) answered 0 tags (frame info disabled).
# v55 (kernel only; same bootargs/system chunks/hakios-small):
# type 9 never sent; vsync type 5 only, NeedSwap rides the refresh
# timer, Relbufinfo + FrameInfo follow each swap; IsMainDisplay=1,
# GetDisplayArea=display size, gamma table stored/returned,
# SupportedFrameInfo lists 7 timestamp tags, ChangeFrameInfo mask
# recorded; fb-state shows per-type delivered counts + callback
# pids + frame-info mask. No auto reboot.
# Screen expectation: logo may still stay if CA still does not
# enable vsync/need-swap or commit; if the DCP-reset spam / main-
# display / frame-info answers were the blocker, lock/Home Screen
# may appear. Either way power/swapWait counts should collapse.
$ErrorActionPreference = "Continue"
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
$logFile = Join-Path $here "probe-log.txt"
function Log($msg) {
  Write-Host $msg
  Add-Content -Path $logFile -Value $msg -Encoding UTF8
}
function Run-Fb($fb, $fbArgs) {
  $argLine = ($fbArgs | ForEach-Object { '"' + $_ + '"' }) -join ' '
  $out = & cmd.exe /c "`"$fb`" $argLine 2>&1"
  $script:LastFbExit = $LASTEXITCODE
  return ($out | Out-String).Trim()
}
function FbOk($out) { return ($out -notmatch "FAILED" -and $out -notmatch "FAIL" -and $out -notmatch "error:") }
function Stop-Fail($what) {
  Log "STOP: $what failed. oem run NOT started (or already reported above). Send probe-log.txt + loader-log.txt + log.txt + screen photo. Hold Power to force restart back to Android. Do not rerun."
  exit 1
}
if (Test-Path $logFile) { Remove-Item $logFile }
Log "OnePlus 15 RAM boot probe v55 (RAM only, no flash, no wipe)"
Log "v54: logo stuck, panel scan OK 121Hz modelOk1, vsyncDelivered 17946, swap stayed 2. Root cause: notification type 9 is ReqDCPReset, not vsync (vsync=5, NeedSwap=6, Relbufinfo=7, FrameInfo=3); kernel sent type 9 at 60Hz since v52, CA reset display 60x/s. v55: type 9 never sent, vsync type 5 + NeedSwap on refresh timer, Relbufinfo/FrameInfo after swap, IsMainDisplay=1, DisplayArea fixed, SupportedFrameInfo 7 tags. Screen: logo may stay; lock/Home possible if that was the blocker. Same bootargs. No auto reboot."

foreach ($line in (Get-Content (Join-Path $here "SHA256SUMS.txt") -Encoding UTF8)) {
  if ($line -match '^([0-9a-f]{64})\s+(.+)$') {
    $name = $Matches[2].Trim()
    $f = Join-Path $here $name
    if (-not (Test-Path $f)) { Log "STOP: missing file $name"; exit 1 }
    $h = (Get-FileHash $f -Algorithm SHA256).Hash.ToLower()
    if ($h -ne $Matches[1]) { Log "STOP: hash mismatch $name"; exit 1 }
  }
}
Log "hash OK"

$img = Join-Path $here "probe-loader.img"
$fb = "C:\platform-tools\fastboot.exe"
if (-not (Test-Path $fb)) {
  $cmd = Get-Command fastboot -ErrorAction SilentlyContinue
  if ($cmd) { $fb = $cmd.Source } else { Log "STOP: fastboot.exe not found (expected C:\platform-tools\fastboot.exe or PATH). Nothing sent."; exit 1 }
}
Log "fastboot: $fb"
$devs = Run-Fb $fb @("devices")
Log "fastboot devices: $devs"
if (-not $devs) {
  Log "STOP: no phone in fastboot mode. Turn phone off, hold Power + Volume Down until the fastboot screen appears, connect USB, then run 1-probe.cmd again. Nothing sent."
  exit 1
}
$prod = Run-Fb $fb @("getvar", "product")
Log "getvar product: $prod"
if ($prod -notmatch "product:\s*(canoe|infiniti|OP611\w*|PLK110|CPH2747)") {
  Log "STOP: product does not match OnePlus 15 (expected canoe). Send probe-log.txt - do not rerun. Nothing sent."
  exit 1
}
$unl = Run-Fb $fb @("getvar", "unlocked")
Log "getvar unlocked: $unl"
if ($unl -notmatch "unlocked:\s*yes") {
  Log "STOP: bootloader is not unlocked (compatibility check failed). Nothing sent. Do not rerun."
  exit 1
}
Log "fastboot boot probe-loader.img (RAM only) ..."
$out = Run-Fb $fb @("boot", $img)
Log $out
Log "fastboot exit code: $script:LastFbExit"
if ($script:LastFbExit -ne 0) { Log "STOP: fastboot boot failed. Send probe-log.txt - do not rerun."; exit 1 }

Log "Waiting up to 120s for xnuloader on USB (v33 saw it at t+35s)..."
$ok = $false
for ($t = 5; $t -le 120; $t += 5) {
  Start-Sleep -Seconds 5
  $d = Run-Fb $fb @("devices")
  Log "t+${t}s fastboot: [$d]"
  if ($d -match "xnuloader") { $ok = $true; break }
}
if (-not $ok) {
  Log "STOP: xnuloader did not appear in 120s. Photo the screen, send probe-log.txt. Hold Power to force restart back to Android. Do not rerun."
  exit 1
}
Log "xnuloader is up."
$out = Run-Fb $fb @("-s", "xnuloader", "getvar", "product"); Log $out
$out = Run-Fb $fb @("-s", "xnuloader", "getvar", "result"); Log $out
Run-Fb $fb @("-s", "xnuloader", "oem", "log") | Out-Null
& cmd.exe /c "`"$fb`" -s xnuloader get_staged `"$(Join-Path $here 'loader-log.txt')`" 2>&1" | Out-Null
Log "loader log saved as loader-log.txt (if supported)"
$loaderLog = Join-Path $here "loader-log.txt"
$platLine = ""
if (Test-Path $loaderLog) {
  foreach ($line in (Get-Content $loaderLog -Encoding UTF8 -ErrorAction SilentlyContinue)) {
    if ($line -match "display .* at |platform |unknown framebuffer|no GOP") { Log "loader: $line" }
    if ($line -match "platform\s+(infiniti|peridot|qemu-virt)\s*$") { $platLine = $Matches[1] }
  }
}
Log "loader platform: $platLine"
if ($platLine -ne "infiniti") {
  Log "STOP (diagnostic complete): loader platform is '$platLine', not infiniti - kernel NOT run (it would panic in the qemu-virt UART init like v34/v37). Send probe-log.txt + loader-log.txt + screen photo. Hold Power to force restart back to Android. Do not rerun. Nothing was flashed."
  exit 0
}
Log "Platform is infiniti - continuing with the kernel run."

# Resident system image: 9 chunks become root md0 via oem ramdisk +
# append (loader adds rd=md0; payload ramdisk hakios-small = md1,
# stage0 mounts it at /hakios). Proven peridot RAM-boot route.
$chunks = @(Get-ChildItem (Join-Path $here "system-*.chunk") | Sort-Object Name)
if ($chunks.Count -ne 9) { Stop-Fail "system chunks missing: found $($chunks.Count) of 9" }
$total = ($chunks | Measure-Object Length -Sum).Sum
Log "system image: $($chunks.Count) chunks, $total bytes"
if ($total -ne 4639444992) { Stop-Fail "system image size mismatch" }
$out = Run-Fb $fb @("-s", "xnuloader", "oem", "ramdisk"); Log $out
if (-not (FbOk $out)) { Stop-Fail "oem ramdisk" }
$i = 0
foreach ($c in $chunks) {
  $i++
  if ($i -gt 1) {
    $out = Run-Fb $fb @("-s", "xnuloader", "oem", "ramdisk", "append"); Log $out
    if (-not (FbOk $out)) { Stop-Fail "oem ramdisk append chunk $i" }
  }
  Log "staging system chunk $i/9 ($([math]::Round($c.Length/1MB,1)) MB): $($c.Name)"
  $out = Run-Fb $fb @("-s", "xnuloader", "stage", $c.FullName); Log $out
  if (-not (FbOk $out)) { Stop-Fail "system chunk $i stage" }
}
Log "system image resident. CRC check:"
$out = Run-Fb $fb @("-s", "xnuloader", "oem", "ramdisk", "crc"); Log $out
Log "Building kernel+ramdisk payload..."
$args1 = ((Get-Content (Join-Path $here "bootargs.txt") -Raw) -replace "\s+", " ").Trim()
$epoch = [DateTimeOffset]::UtcNow.ToUnixTimeSeconds() + 30
$cmdline = "$args1 epoch=$epoch"
Log "cmdline: $cmdline"
$ms = New-Object System.IO.MemoryStream
$bw = New-Object System.IO.BinaryWriter($ms)
function Add-Entry([string]$name, [byte[]]$data) {
  $n = New-Object byte[] 16
  $nb = [Text.Encoding]::ASCII.GetBytes($name); [Array]::Copy($nb, $n, $nb.Length)
  $bw.Write($n); $bw.Write([uint32]$data.Length); $bw.Write([uint32]0); $bw.Write($data)
  $pad = (16 - ($data.Length % 16)) % 16
  if ($pad) { $bw.Write((New-Object byte[] $pad)) }
}
Add-Entry "kernel" ([IO.File]::ReadAllBytes((Join-Path $here "kernel")))
Add-Entry "ramdisk" ([IO.File]::ReadAllBytes((Join-Path $here "hakios-small.apfs")))
Add-Entry "cmdline" ([Text.Encoding]::ASCII.GetBytes($cmdline + [char]0))
Add-Entry "usb" ([Text.Encoding]::ASCII.GetBytes("1" + [char]0))
$bw.Write((New-Object byte[] 24)); $bw.Flush()
$body = $ms.ToArray()
$payload = Join-Path $here "payload.bin"
$fs = [IO.File]::Create($payload)
$hw = New-Object System.IO.BinaryWriter($fs)
$hw.Write([uint32]0x50554E58); $hw.Write([uint32]$body.Length); $hw.Write($body); $hw.Close()
$payMB = [math]::Round((Get-Item $payload).Length/1MB,1)
Log "payload size: $payMB MB (limit 63 MB)"
if ((Get-Item $payload).Length -gt 63MB) { Stop-Fail "payload too big" }
Log "Staging kernel payload..."
$out = Run-Fb $fb @("-s", "xnuloader", "stage", $payload); Log $out
if (-not (FbOk $out)) { Stop-Fail "kernel payload stage" }
Log "Staged. oem run..."
$out = Run-Fb $fb @("-s", "xnuloader", "oem", "run"); Log $out
if (-not (FbOk $out)) { Stop-Fail "oem run" }
Log "Kernel started (oem run OK). Capturing log every 15s for 5 minutes (20 captures); watch/photo the screen."
for ($i = 1; $i -le 20; $i++) {
  Start-Sleep -Seconds 15
  Run-Fb $fb @("-s", "xnuloader", "oem", "log") | Out-Null
  & cmd.exe /c "`"$fb`" -s xnuloader get_staged `"$(Join-Path $here 'log.txt')`" 2>&1" | Out-Null
  $sz = if (Test-Path (Join-Path $here "log.txt")) { (Get-Item (Join-Path $here "log.txt")).Length } else { 0 }
  $d = Run-Fb $fb @("devices")
  Log "log capture $i/20: log.txt $sz bytes; fastboot: [$d]"
}
Log "Log capture done: 20/20 captures complete. No auto reboot (owner cancelled)."
Log "Done. Send probe-log.txt + loader-log.txt + log.txt + screen photo/video."
Log "Recovery: hold Power to force restart back to Android. Do not rerun if it failed. Nothing was flashed."
