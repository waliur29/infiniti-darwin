# Drivers

Our own driver source for the OnePlus 15 (`infiniti`, PLK110,
SM8850/canoe) iOS RAM-boot port. Layout follows the per-device
UniXNU port style (`drivers/`, `configs/`, `patches/`, `scripts/`,
`docs/`, `board.toml`).

| Path | What | Proven on device |
|---|---|---|
| `touch/synaptics.c` | Synaptics S3910 TCM touch driver (GENI SPI + bitbang fallback, TLMM eGPIO enable, AVDD/L4B_E0 supplies, report-config set/verify, DOWN/MOVE/UP posting) | Yes — v88 touch reports, v90 correct coordinates, Home Screen unlock on video 2026-12-22 |
| `../uefi/KingMarkDxe/` | UEFI DXE checkpoint / loader-launch driver | Yes — v33 USB enumeration, loader launch |

Everything else we changed in upstream trees is kept as patches
(only our changes, no upstream source copied in):

- `../patches/kernel/infiniti-kernel.patch` — XNU/HackiOS kernel
  changes: display framebuffer/vsync/relbuf gates, backlight,
  cmdpanel, cputop, input queue, SpringBoard exit park, dyld-cache
  pager diagnostics, board wiring for `infiniti`.
- `../patches/loader/infiniti-loader-and-overlay.patch` — HackiOS
  loader changes (splash-framebuffer profile selection, explicit
  prime-core MPIDRs, USB/console diagnostics) and the board overlay
  that feeds the kernel build.
- `../patches/libhakios/inject-v65.patch` — libhakios userspace
  hooks (MCProfileConnection local answer, CA VSync gate).
- `../scripts/libhakios/` — small dev scripts that build the
  libhakios images (Python is dev-only; nothing device-shipped
  uses Python).

Not proven yet: GPU (Adreno 840), Wi-Fi, audio, sensors, camera,
physical buttons. No firmware, binaries, private packages or logs
are published here — bring your own system image (see README
"Full method").
