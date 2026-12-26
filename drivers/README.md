# Drivers

Our own driver source for the OnePlus 15 (`infiniti`, PLK110,
SM8850/canoe) iOS RAM-boot port. Layout follows the per-device
UniXNU port style (`drivers/`, `configs/`, `patches/`, `scripts/`,
`docs/`, `board.toml`). Current proven state: **v160**
(2026-12-26) — Home Screen, touch, Settings and Spotlight Metal
proven; widgets white, Bluetooth/Wi-Fi/sound/camera not working.

| Path | What | Proven on device |
|---|---|---|
| `touch/synaptics.c` | Synaptics S3910 TCM touch driver (GENI SPI + bitbang fallback, TLMM eGPIO enable, AVDD/L4B_E0 supplies, report-config set/verify, DOWN/MOVE/UP posting) | Yes — v88 touch reports, v90 correct coordinates, Home Screen unlock on video 2026-12-22, still working at v160 |
| `../uefi/KingMarkDxe/` | UEFI DXE checkpoint / loader-launch driver | Yes — v33 USB enumeration, loader launch |

Everything else we changed in upstream trees is kept as patches
(only our changes, no upstream source copied in):

- `../patches/kernel/infiniti-kernel.patch` — XNU/HackiOS kernel
  changes: display framebuffer/vsync/relbuf gates, Adreno gen8 GPU
  wiring, backlight, cmdpanel, cputop, input queue, SpringBoard
  exit park, dyld-cache pager diagnostics, board wiring for
  `infiniti`.
- `../patches/loader/infiniti-loader-and-overlay.patch` — HackiOS
  loader changes (splash-framebuffer profile selection, explicit
  prime-core MPIDRs, USB/console diagnostics) and the board overlay
  that feeds the kernel build.
- `../patches/libhakios/inject-v65.patch` — libhakios userspace
  hooks (MCProfileConnection local answer, CA VSync gate).
- `../scripts/libhakios/` — small dev scripts that build the
  libhakios images, including the v160 iconpool source
  (`inject_iconpool-v160.c`) and build script (`make-v160.py`).
  Python is dev-only; nothing device-shipped uses Python.

GPU status at v160: Adreno 840 compositing in backboardd, Metal
device for WidgetRenderer, iconservicesagent and Spotlight
(proven in log + video). SpringBoard's Metal device stays hidden
(MPS metallib staging gate), widgets stay white.

Not proven yet: Bluetooth, Wi-Fi, sound, camera, sensors,
cellular, 120 Hz presentation, 165 Hz, full GPU. No firmware,
metallib, binaries, private packages or logs are published here —
bring your own system image (see README and `docs/METHOD.md`).
