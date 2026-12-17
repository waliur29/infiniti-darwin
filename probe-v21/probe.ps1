# OnePlus 15 (infiniti) RAM boot probe v21 - PRIVATE. Nothing flashed/wiped.
$ErrorActionPreference = "Continue"
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
$logFile = Join-Path $here "probe-log.txt"
function Log($msg) {
  Write-Host $msg
  Add-Content -Path $logFile -Value $msg -Encoding UTF8
}
function Run-Fb($fb, $fbArgs) {
  # Run through cmd.exe so fastboot's stderr is plain text, not PowerShell error records.
  $argLine = ($fbArgs | ForEach-Object { '"' + $_ + '"' }) -join ' '
  $out = & cmd.exe /c "`"$fb`" $argLine 2>&1"
  $script:LastFbExit = $LASTEXITCODE
  return ($out | Out-String).Trim()
}
if (Test-Path $logFile) { Remove-Item $logFile }
Log "OnePlus 15 RAM boot probe v21 (RAM only, no flash, no wipe)"
Log "v21: v20 video showed cyan band, then magenta, a repaint with white2, green band, then black at ~18.4s; no loader text, no yellow seen in sampled frames, no fastboot/adb to t+95s. Root cause found in code: loader board.dts had no loader fb-base section, so the infiniti platform was missing from loader.efi. v21 fixes that, holds each launch band 3s with white stage blocks (cyan+1 searching, yellow+2 LoadImage, green+3 StartImage, magenta+4 failed/returned, magenta+5 not found), and the loader paints white stage blocks in a black row near the top (1 entry, 2 GOP/platform, 3 watchdog, 4 payload parsed, 5 USB start, 6 USB started, 7 USB unavailable holding, 8 kernel payload). Video the whole run + probe-log.txt."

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
if (-not (Test-Path $img)) { Log "STOP: probe-loader.img missing, nothing sent to phone."; exit 1 }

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
if ($script:LastFbExit -ne 0) {
  Log "STOP: fastboot boot failed. Send probe-log.txt - do not rerun."
  exit 1
}
Log "WATCH THE SCREEN NOW. Colour stripes accumulate; take a photo before any reboot. Count/name every stripe colour."
Log "v21: wait full poll. Video screen; note bottom band colour+blocks and top white block count. Check PC fastboot devices after loader starts."
Log "Polling USB/fastboot/adb for 240 seconds..."
$adb = "C:\platform-tools\adb.exe"
for ($t = 5; $t -le 240; $t += 5) {
  Start-Sleep -Seconds 5
  $d = Run-Fb $fb @("devices")
  $a = ""
  if (Test-Path $adb) { $a = (& cmd.exe /c "`"$adb`" devices 2>&1" | Out-String).Trim() -replace "`r?`n", " | " }
  Log "t+${t}s fastboot: [$d] adb: [$a]"
}
Log "Send screen photos + probe-log.txt. Tell us: bottom white block count, UEFI screen/logo yes/no, reboot at about how many seconds?"
Log "Recovery: hold Power to force restart back to Android. Do not rerun if it failed."
