# OnePlus 15 (infiniti, SM8850) firmware extract - READ ONLY
# Copies firmware files from YOUR phone to this PC. No flash, no wipe,
# no partition is written. The only file created on the phone is a
# temporary archive in /data/local/tmp, deleted right after copying.
#
# Run extract-oneplus15-firmware.bat (double click), or:
#   powershell -ExecutionPolicy Bypass -File .\extract-oneplus15-firmware.ps1

$ErrorActionPreference = "Continue"
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
$stamp = Get-Date -Format "yyyyMMdd-HHmm"
$outDir = Join-Path $here "oneplus15-firmware-$stamp"
$zipPath = Join-Path $here "oneplus15-firmware-$stamp.zip"

function Say($msg) { Write-Host "`n=== $msg ===" -ForegroundColor Cyan }
function Fail($msg) { Write-Host "`nERROR: $msg" -ForegroundColor Red; Read-Host "Press Enter to close"; exit 1 }

Say "Step 1/6: Looking for adb (Android platform-tools)"
$adb = $null
$candidates = @(
    (Join-Path $here "platform-tools\adb.exe"),
    (Join-Path $env:USERPROFILE "platform-tools\adb.exe"),
    "C:\platform-tools\adb.exe",
    (Join-Path $env:LOCALAPPDATA "Android\Sdk\platform-tools\adb.exe")
)
foreach ($c in $candidates) { if (Test-Path $c) { $adb = $c; break } }
if (-not $adb) {
    $cmd = Get-Command adb -ErrorAction SilentlyContinue
    if ($cmd) { $adb = $cmd.Source }
}
if (-not $adb) {
    Fail "adb.exe not found. Download platform-tools from https://developer.android.com/tools/releases/platform-tools , unzip it, and put the platform-tools folder next to this script. Then run again."
}
Write-Host "Found adb: $adb"
& $adb version | Select-Object -First 1

Say "Step 2/6: Looking for your phone (USB debugging must be ON)"
& $adb start-server | Out-Null
$devices = & $adb devices
Write-Host ($devices -join "`n")
if ($devices -match "unauthorized") {
    Fail "Phone says 'unauthorized'. Unlock the phone and tap ALLOW on the USB debugging popup, then run again."
}
$state = (& $adb get-state 2>$null)
if ($state -ne "device") {
    Fail "No phone found. Check: USB cable connected, USB debugging ON (Settings > Developer options), phone unlocked. Then run again."
}

Say "Step 3/6: Checking the phone model and root"
$model = (& $adb shell getprop ro.product.model).Trim()
$device = (& $adb shell getprop ro.product.device).Trim()
$build = (& $adb shell getprop ro.build.display.id).Trim()
Write-Host "Model: $model   Device: $device   Build: $build"
if ($device -ne "infiniti") {
    Write-Host "WARNING: device codename is '$device', expected 'infiniti'." -ForegroundColor Yellow
    $ans = Read-Host "Continue anyway? Type YES to continue"
    if ($ans -ne "YES") { Fail "Stopped by user." }
}
Write-Host "Asking for root (KernelSU may show a popup on the phone - tap ALLOW)..."
$uid = (& $adb shell "su -c id" 2>$null)
if ($uid -notmatch "uid=0") {
    Fail "Root not granted to adb shell. Open KernelSU Next > Superuser, allow 'Shell' (or [SharedUID] Shell), then run again."
}
Write-Host "Root OK: $uid"

Say "Step 4/6: Collecting phone info (serial number removed)"
New-Item -ItemType Directory -Force -Path $outDir | Out-Null
$props = & $adb shell getprop
$props = $props | Where-Object { $_ -notmatch "serialno|imei|mac|bluetooth.*address|wifi.*address" }
$props | Out-File -Encoding utf8 (Join-Path $outDir "getprop.txt")
@("model=$model", "device=$device", "build=$build", "date=$stamp") |
    Out-File -Encoding utf8 (Join-Path $outDir "phone-info.txt")

# soc0 ids (no serial_number) and the live device tree
$socDir = Join-Path $outDir "soc0"; New-Item -ItemType Directory -Force -Path $socDir | Out-Null
foreach ($f in @("family","hw_platform","machine","platform_subtype","platform_subtype_id","platform_version","raw_id","raw_version","revision","soc_id","vendor")) {
    $v = & $adb shell "su -c 'cat /sys/devices/soc0/$f' 2>/dev/null"
    if ($v) { ($v -join "`n") | Out-File -Encoding utf8 (Join-Path $socDir $f) }
}
& $adb pull /sys/firmware/fdt (Join-Path $outDir "fdt.dtb") 2>$null | Out-Null
if (-not (Test-Path (Join-Path $outDir "fdt.dtb"))) {
    & $adb shell "su -c 'cp /sys/firmware/fdt /data/local/tmp/oneplus15-fdt.dtb; chmod 644 /data/local/tmp/oneplus15-fdt.dtb'" | Out-Null
    & $adb pull /data/local/tmp/oneplus15-fdt.dtb (Join-Path $outDir "fdt.dtb") | Out-Null
    & $adb shell "su -c 'rm -f /data/local/tmp/oneplus15-fdt.dtb'" | Out-Null
}

Say "Step 5/6: Copying firmware files (read only, may take a few minutes)"
# One archive made under root on the phone, pulled, then deleted on the phone.
# Patterns cover: Adreno 735 GPU, WCN6750 Wi-Fi/Bluetooth, ADSP audio,
# AW882xx amp, AW8697 haptics, Goodix/FocalTech touch, sensors.
$stage = "/data/local/tmp/oneplus15-fw.tar"
$tarCmd = "cd / && tar -cf $stage " +
  "vendor/firmware/a840_* vendor/firmware/gen8* vendor/firmware/*zap* " +
  "vendor/firmware_mnt/image/adsp.* vendor/firmware_mnt/image/cdsp.* " +
  "vendor/firmware_mnt/image/slpi.* vendor/firmware_mnt/image/venus.* " +
  "vendor/firmware_mnt/image/ipa_fws.* vendor/firmware_mnt/image/wlanmdsp.* " +
  "vendor/firmware_mnt/image/bdwlan* vendor/firmware_mnt/image/regdb* " +
  "vendor/firmware/*syna* vendor/firmware/*s3910* vendor/firmware/*touch* " +
  "vendor/firmware/*aw* vendor/firmware/*haptic* vendor/etc/sensors " +
  "2>/dev/null; chmod 644 $stage"
& $adb shell "su -c '$tarCmd'" | Out-Null
& $adb pull $stage (Join-Path $outDir "firmware.tar")
& $adb shell "su -c 'rm -f $stage'" | Out-Null
if (-not (Test-Path (Join-Path $outDir "firmware.tar"))) {
    Fail "Firmware copy failed. Make sure KernelSU allowed root, then run again."
}
# Full file listing of the firmware folders, so anything missing can be asked for later
& $adb shell "su -c 'ls -laR /vendor/firmware /vendor/firmware_mnt/image /odm/firmware 2>/dev/null'" |
    Out-File -Encoding utf8 (Join-Path $outDir "firmware-listing.txt")

Say "Step 6/6: Making sha256 list and zip"
$manifest = Join-Path $outDir "SHA256SUMS.txt"
Get-ChildItem -Path $outDir -Recurse -File | Where-Object { $_.FullName -ne $manifest } | ForEach-Object {
    $h = (Get-FileHash -Algorithm SHA256 $_.FullName).Hash.ToLower()
    $rel = $_.FullName.Substring($outDir.Length + 1)
    "$h  $rel"
} | Out-File -Encoding utf8 $manifest
if (Test-Path $zipPath) { Remove-Item $zipPath }
Compress-Archive -Path "$outDir\*" -DestinationPath $zipPath
$zipHash = (Get-FileHash -Algorithm SHA256 $zipPath).Hash.ToLower()

Write-Host "`nDONE. Nothing was flashed or erased on your phone." -ForegroundColor Green
Write-Host "Zip file: $zipPath"
Write-Host "Zip sha256: $zipHash"
Write-Host "Send this zip file in the chat. Keep it private - do not post it publicly."
Read-Host "Press Enter to close"
