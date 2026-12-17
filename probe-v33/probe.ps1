# OnePlus 15 (infiniti) RAM boot probe v33 - PRIVATE. Nothing flashed/wiped.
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
Log "OnePlus 15 RAM boot probe v33 (RAM only, no flash, no wipe)"
Log "v33: v32 video showed bottom band white 5 (KingMark5) from ~8.5s to the end, loader never launched; probe-log saw no fastboot/adb to t+90s. Regressed vs v31. Stub Clock protocol moved to KingMark6, UsbConfigDxe dispatched after it, CPRDxe skipped, orange sub-checkpoints between KingMark5 and KingMark6 (1 SPI/HSUart/PmicGlink, 2 UsbPwrCtrl/OplusSecurity/UsbfnDwc3, 3 AcpiTable/Buttons/Display/SimpleFb). Middle diagnostic rows: blue=EFI_USBFN_IO handles, yellow=Qcom USB device handles, white 1/0=USB config protocol present, green 1/0=Clock present. Watch for white 6, stage 6, cyan 3 / yellow 10 and xnuloader fastboot in the poll. Wait the full 240s poll. Video/photo + probe-log.txt."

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
Log "v33: wait full poll even if screen goes black. Video screen; note bottom band colour+blocks, orange sub-checkpoint count, top white/cyan/magenta/yellow block counts, and middle blue/yellow/white/green diagnostic row counts. Check PC fastboot devices after loader starts."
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
