# infiniti-darwin — iOS RAM boot on OnePlus 15

![Status](https://img.shields.io/badge/status-experimental-orange)
![iOS boot](https://img.shields.io/badge/iOS%2027.2-Home%20Screen%20v160-green)
![RAM only](https://img.shields.io/badge/RAM--only-no%20flash-blue)
![Device](https://img.shields.io/badge/device-OnePlus%2015%20PLK110-green)

Experimental RAM-only iOS 27.2 boot port for the OnePlus 15
(hardware **PLK110**, SM8850/canoe) via UEFI + the HackiOS loader.
Nothing is flashed, wiped or repartitioned: every probe runs with
`fastboot boot` and a power-button restart returns to Android.

**Order of work:** (1) iOS boot → (2) boot menu → (3) easy
installer for other OnePlus 15 owners. GPU first, Bluetooth
after, then 120 Hz (165 Hz if possible).

## Proven state at v160 (2026-12-26)

Evidence rule: progress is claimed only from build logs, device
logs, photos or video. Anything unproven is marked unknown.

| Area | State at v160 |
|---|---|
| Boot | UEFI → xnuloader fastboot → Darwin kernel on all 7 processors, root mount, launchd/backboardd/SpringBoard |
| Home Screen | Proven: unlock, Home, App Library, Control Center, notifications |
| Touch | Synaptics S3910 working, correct coordinates |
| Settings | Opens, About (iOS 27.2, iPhone 11 profile), no spinner on the v160 boot |
| Display | BOE AD296 1272×2772, panel scan 120 Hz, UI clock published 60 Hz, FPS overlay ~61 |
| GPU / Metal | Adreno 840 via Turnip + metal2vulkan; backboardd compositing/dock blur, WidgetRenderer, iconservicesagent and **Spotlight** get a Metal device (v160 log-proven) |
| Search | Spotlight blur, Siri Suggestions, keyboard |
| Battery | Percentage and charging shown |
| Buttons | Action button → Home, power menu, ring toggle |

v160 device proof: capture 20/20, swapsShown 15306, layers 0x1,
refreshHz 60, panelHz 120, freeMB 158, no Spotlight/SpringBoard
crash. Full history in [`STATUS.md`](STATUS.md) and
[`CHANGELOG.md`](CHANGELOG.md).

## Not working / not proven yet

- **Widgets are white** — widget extensions stay frozen; releasing
  them caused crash-loop churn in earlier probes.
- **SpringBoard has no Metal device yet** (hidden); full GPU/UI
  acceleration is not proven. Unhiding needs the MPS metallib
  staged memory-neutrally, which does not fit yet.
- **120 Hz presentation**: publishing 120 Hz is proven (v156),
  but presentation stayed capped at ~60 fps. 165 Hz not done;
  no DSI panel mode switch in the kernel yet.
- **Bluetooth**: Settings page does not open. Firmware is
  bring-your-own and never published here.
- **Wi-Fi**: does not turn on (Peach/WCN7860 driver port pending).
- **Sound**: no audio route; volume panel does not appear.
- **Camera**: no Camera app in the image; no sensor/ISP driver.
- **Per-boot variance**: the same configuration can boot stable
  once and stall on another boot. Memory headroom is small
  (resident system image in RAM); this is the main gate.
- Safari is blank; Settings scroll ghosting remains.
- Profile is `iPhone12,1` (About shows iPhone 11). The target
  `iPhone19,7` identity is not available, so no fake identity
  is used. All fixes land on iOS 27.2 first, then 27.3.

## Device compatibility

| Item | Value |
|---|---|
| Device | OnePlus 15, hardware **PLK110** (China), CPH2747 global software convert used for testing |
| Codename | `infiniti`, device `OP611FL1`, fastboot product `canoe` |
| SoC | Snapdragon 8 Elite Gen 5, **SM8850 (canoe)** |
| Display | BOE AD296 panel, 1272×2772 |
| Touch | Synaptics S3910 (SPI) |
| GPU | Adreno 840, chipid `0x44050a01` |
| Bootloader | Must be unlocked; verified `orange` on the test unit |

## Method, from zero (bring your own system files)

This repository publishes only our own code and documentation.
Apple system files, phone firmware, private packages, binaries
and logs are **never** published here — you must supply your own
legally obtained copies. See [`docs/METHOD.md`](docs/METHOD.md)
for the full step-by-step method. In short:

1. Unlock the bootloader and extract your own firmware
   (`windows-extract/` helpers) to verify panel, touch, GPU and
   memory map values for your unit.
2. Build the UEFI image for `oneplus-plk110` (Project-Aloha
   KaanapaliPkg) with the dispatch fixes in `uefi/KingMarkDxe/`
   and the board files in `configs/`.
3. Build the HackiOS loader with the infiniti board profile
   (`patches/loader/`), embedded in the UEFI image.
4. Build the Darwin kernel with `patches/kernel/` and the
   Synaptics touch driver in `drivers/touch/`.
5. Prepare your own iOS 27.2 system image (bring-your-own),
   apply the userspace gates (`patches/libhakios/`,
   `scripts/libhakios/`), and stage it over xnuloader fastboot.
6. Boot RAM-only with `fastboot boot`, capture the log, and
   verify against the markers in `STATUS.md` before claiming
   any progress.

## Repository layout

- `configs/` — board.dts, soc.dtsi, 337-byte bootargs
- `drivers/touch/` — Synaptics S3910 touch driver source
- `patches/` — our kernel, loader/overlay and libhakios changes
  as patches only
- `scripts/libhakios/` — userspace gate build scripts, including
  the v160 iconpool source and build script
- `uefi/KingMarkDxe/` — UEFI dispatch/checkpoint drivers
- `docs/` — method and driver notes
- `STATUS.md` — full evidence-based probe history to v160
- `CHANGELOG.md` — per-version summary

Fork-friendly: fork, replace the bring-your-own inputs with your
own, and update the board files for your unit. No licence has
been chosen for our own code yet; that decision is pending, so
treat the code as all-rights-reserved until a licence file lands.
Upstream projects keep their own licences.

## Safety

- RAM-only: no flash, no wipe, no repartitioning in any probe.
- Boot-test packages are private and are not published here.
- Recovery from any probe is a power-button force restart.
- This is an experimental research boot, not a daily phone.
