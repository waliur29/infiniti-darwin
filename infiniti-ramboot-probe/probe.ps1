# OnePlus 15 (infiniti) RAM boot probe - PRIVATE. Nothing flashed/wiped.
$ErrorActionPreference="Continue"; $here=Split-Path -Parent $MyInvocation.MyCommand.Path
# hash verify
Get-Content (Join-Path $here "SHA256SUMS.txt") | ForEach-Object { if($_ -match '^([0-9a-f]{64})\s+(.+)$'){ $f=Join-Path $here $Matches[2].Trim(); if(-not (Test-Path $f)){Write-Host "STOP missing $($Matches[2])"; exit 1}; $h=(Get-FileHash $f -Algorithm SHA256).Hash.ToLower(); if($h -ne $Matches[1]){Write-Host "STOP hash mismatch $($Matches[2])"; exit 1} } }
Write-Host "hash OK"
$img=Join-Path $here "probe-loader.img"
if(-not (Test-Path $img)){ Write-Host "STOP: probe-loader.img নেই - canoe UEFI/loader image এখনো তৈরি হয়নি, ফোনে কিছু পাঠানো হয়নি।"; Read-Host "Enter"; exit 1 }
$fb="C:\platform-tools\fastboot.exe"; if(-not (Test-Path $fb)){$fb="fastboot"}
$devs=& $fb devices; Write-Host $devs
$prod=& $fb getvar product 2>&1 | Out-String; Write-Host $prod
if($prod -notmatch "infiniti|OP611|PLK110|CPH2747"){ Write-Host "STOP: OnePlus 15 নয়"; exit 1 }
Write-Host "fastboot boot (RAM only)"; & $fb boot $img
Write-Host "Screen দেখুন, ছবি+log পাঠান। Power ধরে রাখলে Android ফিরবে।"
