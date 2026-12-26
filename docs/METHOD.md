# Method — iOS RAM boot on OnePlus 15, from zero

This is the full method used to reach the v160 state. It is a
research procedure, not an installer. Apple system files and
phone firmware are bring-your-own: obtain them legally yourself.
Nothing Apple- or vendor-owned is published in this repository.

## 0. Prerequisites

- OnePlus 15, hardware PLK110, bootloader unlocked.
- A PC with fastboot/adb and a USB cable.
- Your own firmware extract of the phone (for panel/touch/GPU
  values) and your own iOS 27.2 system image inputs.
- Toolchains for UEFI (EDK2/Project-Aloha), the HackiOS loader
  and the Darwin kernel.

## 1. Verify your unit

Extract your firmware with the `windows-extract/` helpers and
confirm: SoC SM8850/canoe, panel BOE AD296 1272x2772, touch
Synaptics S3910, GPU Adreno 840 chipid 0x44050a01, framebuffer
0xfc800000, GIC distributor 0x17000000 / redistributor
0x17080000. Do not assume another unit matches; check first.

## 2. UEFI image

Build Project-Aloha `oneplus-plk110` (KaanapaliPkg) with:

- DisplayDxe + DisplayCaller enabled (the stock config leaves
  the panel dark).
- ClockDxe and UFSDxe/OplusStorageDxe APRIORI dispatch skipped
  (they hang or gate the display on this board).
- AcpiTableDxe dispatched before UsbConfigDxe so the USB config
  chain dispatches; an allow-all Security arch protocol and a
  stub Clock protocol installed late (KingMark6) so
  UsbInitDxe/UsbfnDwc3Dxe enumerate.
- The HackiOS loader embedded as a FREEFORM RAW section and
  launched synchronously at APRIORI end (`uefi/KingMarkDxe/`).
- A 64 MB XNU payload reservation at 0xF0000000.

Success marker: xnuloader fastboot enumerates on the PC.

## 3. Loader board profile

The loader selects its board by GOP framebuffer base; this UEFI
launch path provides no GOP, so the loader falls back to the
splash framebuffer 0xfc800000 and selects the `infiniti`
profile (`configs/board.dts`, `configs/soc.dtsi`). Prime cores
need explicit MPIDRs (0x10000/0x10100); bootargs are the
337-byte set in `configs/bootargs.txt` (`cpus=8 bootcpu=7`).

Success markers: `platform infiniti`, kernel entry, scheduler,
IOKit, processor init, launchd.

## 4. Kernel and drivers

Build the Darwin kernel with `patches/kernel/` plus:

- Synaptics S3910 TCM SPI touch driver (`drivers/touch/`):
  supplies, GENI, output-enable and eGPIO gates, identify
  parsing and the 17-byte config verify.
- Adreno gen8 GPU driver with gen80200 firmware (bring your
  own) and Turnip + metal2vulkan for Metal.
- Display: follow the panel scan (120 Hz), publish a 60 Hz UI
  clock for the stable baseline. Publishing 120 Hz works but
  presentation stays capped near 60 fps; do not claim 120 Hz
  presentation without frame-time proof.
- Battery percentage/charging reporting, button mapping
  (action/power/volume/ring), FPS overlay.

## 5. Userspace gates

Prepare your own iOS 27.2 system image and apply the gates in
`patches/libhakios/` and `scripts/libhakios/`:

- Refuse `_exit`/`exit` paths that crash-loop SpringBoard.
- Hide the Metal device from SpringBoard (MPS metallib is
  stripped in the image; unhiding without it aborts), show it
  to backboardd, WidgetRenderer, iconservicesagent and
  Spotlight. Open the pipeline archive-miss gate so pipelines
  compile on a miss.
- Freeze widget extensions and known crash-looper daemons, but
  never freeze synchronous-wait daemons (accountsd, chronod,
  lsd) — that deadlocks SpringBoard on a black/logo screen.
- bsinit no-retry: a half-initialised defaults class must not
  be re-entered.

The v160 iconpool source and build script are in
`scripts/libhakios/inject_iconpool-v160.c` and
`scripts/libhakios/make-v160.py`. They rebuild the small image
from your own previous image, replacing only same-size gate
binaries, re-signed with ldid. Verify byte diffs: an inserted
byte shifts everything after it and silently kills the trim
thread — that exact defect cost several probe versions.

## 6. Boot and verify

1. `fastboot boot` the UEFI image (RAM only, never flash).
2. Wait for xnuloader fastboot, stage kernel + system image,
   `oem run`.
3. Capture the full log (20/20) while testing: unlock, Home
   swipe, Settings, Search. Check swapsShown, layers,
   refreshHz/panelHz, freeMB and crash counts in the log.
4. Claim only what the log/photo/video proves. One stable boot
   is one sample; per-boot variance is real on this port.
5. Recovery is always a power-button force restart.

## Known gates after v160

Order of work: GPU first (SpringBoard Metal needs the MPS
metallib staged memory-neutrally; widget data/timeline gate),
then Bluetooth (GENI SE18 UART, bring-your-own firmware,
controller power sequence), Wi-Fi (Peach/WCN7860), then
120 Hz presentation and 165 Hz if the panel mode switch lands,
sound (ADSP/ACDB/amp), camera last.
