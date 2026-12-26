# Driver notes — infiniti (OnePlus 15, PLK110, SM8850/canoe)

Evidence rule: a driver is "proven" only from device logs, photos
or video. Everything else is unknown. All boots are RAM-only
(`fastboot boot`); nothing is flashed, wiped or repartitioned.
Current proven state: **v160** (2026-12-26).

## Touch — Synaptics S3910 (`drivers/touch/synaptics.c`)

- SPI (GENI serial engine, bitbang fallback), irq/reset GPIOs,
  I/O supply `L4B_E0` at 1800 mV, analog supply AVDD switched over
  SPMI (pmh0110 gpio9).
- Key gates found on device, in order: board feature + driver
  dispatch missing (v76-full), supply rail name `L4B_E0` not
  `ldob4` (v79/v80), AVDD switch (v81–v83), bitbang CLK/MOSI
  output enable (v85), TLMM eGPIO enable bit12 — pins were
  remote-owned at cfg `0x801` (v87, controller answered
  `S3910VA0A0`), identify code `0x01`/`0x10` acceptance (v88,
  touch reports with scrambled coordinates), report-config
  SET + read-back verify over the first 17 bytes only, stale
  128-byte tail ignored (v89/v90, correct coordinates).
- Proven: reports 1705, undecodable 0, posted 1200 (v90 log);
  unlock to Home Screen with working touch (owner video
  2026-12-22), still working at v160.

## Display — framebuffer / vsync (kernel patch)

- Panel BOE AD296 1272×2772, framebuffer `0xfc800000`, panel INTF
  MDSS+`0x18f000`, command-mode TE autorefresh ~120 Hz (v51/v54).
- Notification type 9 is ReqDCPReset, not vsync (v55); vsync is
  type 5 with frame-duration payload (v59); relbuf needs the
  `SupportRelbufInfoCb` property and a non-zero callout
  (v57/v58); Darwin 27 CoreAnimation needs the libhakios VBL-bit
  hook (v56).
- Proven: frame commit from v65, steady lock screen v76-full,
  Home Screen v90, FPS ~61 at v160 on a 60 Hz published UI clock
  over a 120 Hz panel scan. Publishing 120 Hz works (v156) but
  presentation stays capped near 60 fps; 165 Hz needs a DSI panel
  mode switch that does not exist yet.

## GPU — Adreno 840 + Turnip/metal2vulkan

- Kernel gen8 GPU driver with gen80200 firmware (bring your own);
  Metal via Turnip + metal2vulkan (HakiosMetal).
- Metal device shown to: backboardd (compositing, dock blur),
  WidgetRenderer, iconservicesagent (colored icons), Spotlight
  (proven v160: `metal_m2v` default-on + Adreno 840 device line,
  Search blur/Siri Suggestions/keyboard on video).
- Pipeline archive-miss gate open (v151): pipelines compile on an
  archive miss instead of being refused.
- **Not proven / not done:** SpringBoard's Metal device stays
  hidden — unhiding needs the MPSImage metallib staged, with no
  memory-neutral staging path yet; widgets stay white (extensions
  frozen, data/timeline gate unsolved); Settings scroll ghosting
  remains. Full GPU is **not** claimed.

## Battery / buttons

- Battery percentage and charging state reported (v100, still
  shown at v160); FPS overlay max 61/61 (v110).
- Action-button single press goes Home; power menu on
  Power+Volume Up/Down; ring toggle no longer brings a spinner.
  Volume panel does not appear on Volume Up/Down alone (no audio
  route yet).

## Userspace gates (libhakios patch)

- SpringBoard blocked in `MCProfileConnection` synchronous XPC
  wait — answered locally (v65, logo cleared).
- `flashlight_check` no-op instead of an AVFlashlight swizzle
  (every swizzle version regressed; v76-full steady, exception 0).
- SpringBoard clean-exit park in kernel (v79) for blink boots.
- bsinit no-retry (half-initialised defaults class must not be
  re-entered); widget extensions and crash-looper daemons frozen.
- **Never freeze synchronous-wait daemons** (accountsd, chronod,
  lsd) — proven deadlock (black/logo screen, main queue dead).

## Loader / UEFI

- Splash-framebuffer profile selection when no GOP exists at
  APRIORI launch (v39, `platform infiniti` proven).
- Explicit prime-core MPIDRs `0x10000`/`0x10100`, `cpus=8
  bootcpu=7` (v40, all processors running).
- Stub Clock protocol at KingMark6 + UsbConfigDxe dispatch for
  USB enumeration (v33, xnuloader fastboot on PC).
- Bootargs are exactly 337 bytes (`configs/bootargs.txt`);
  longer bootargs panicked on device (v73).

## Not proven (v160)

Bluetooth (page does not open), Wi-Fi (does not turn on), sound
(no output route), camera (no app/driver), sensors, cellular,
120 Hz presentation, 165 Hz, full GPU / SpringBoard Metal,
colored widgets, `iPhone19,7` identity, boot menu, installer.
Per-boot variance (spinner/logo/black screen on some boots) is
real under RAM-boot memory pressure.
