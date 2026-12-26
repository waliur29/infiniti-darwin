# infiniti-darwin — iOS RAM boot on OnePlus 15

![Status](https://img.shields.io/badge/status-experimental-orange)
![iOS boot](https://img.shields.io/badge/iOS%2027.2-Home%20Screen%20v160-green)
![RAM only](https://img.shields.io/badge/RAM--only-no%20flash-blue)
![Device](https://img.shields.io/badge/device-OnePlus%2015%20PLK110-green)

Experimental RAM-only porting work to boot **iOS 27.2** on the
OnePlus 15 (hardware **PLK110**, codename **`infiniti`**, Snapdragon 8
Elite Gen 5 **SM8850 / canoe**) via UEFI and the HackiOS loader.

> **RAM-only, always.** Every probe uses `fastboot boot`. Nothing is
> flashed, wiped or repartitioned; Android and user data are
> untouched. Recovery is a power-button force restart.

> **Experimental research port, not a daily driver.** The Home Screen
> is proven (v160, owner video + log, 2026-12-26), but widgets are
> white, SpringBoard has no Metal device yet, and Bluetooth, Wi-Fi,
> sound and camera do not work. Per-boot variance is real: the same
> configuration can boot stable once and hit a spinner/logo on the
> next boot because memory headroom in RAM boot is very small.

**Order of work:** (1) iOS boot → (2) GPU completion → (3) Bluetooth →
(4) Wi-Fi → (5) 120 Hz presentation / 165 Hz if possible → (6) sound →
(7) camera → (8) boot menu / installer. A boot menu or permanent
install, if it ever happens, is a separate explicitly approved step.

## Current proven state — v160 (2026-12-26)

Evidence rule: progress is claimed only from build logs, device logs,
photos or video. Anything unproven is marked unknown. Full history is
in [`STATUS.md`](STATUS.md); probe-by-probe summary in
[`CHANGELOG.md`](CHANGELOG.md); full method in
[`docs/METHOD.md`](docs/METHOD.md).

Proven on device at v160 (owner video + log, capture 20/20):

- ✅ UEFI → HackiOS loader → xnuloader USB fastboot enumeration.
- ✅ Darwin kernel on all 8 cores (`cpus=8 bootcpu=7`, explicit
  prime-core MPIDRs), root mount, `bsd_init`, launchd / backboardd /
  SpringBoard running.
- ✅ Lock screen → unlock → **Home Screen**, working touch with
  correct coordinates (Synaptics S3910), colored icons, Home swipe
  at FPS ~61.
- ✅ Settings opens with **no spinner**, colored row icons, scrolling
  works (some scroll ghosting); About shows iOS 27.2.
- ✅ Control Center, notifications, dock blur, battery percentage and
  charging state, FPS overlay (max 61/61).
- ✅ Search / Spotlight with blur, Siri Suggestions and keyboard.
- ✅ **Spotlight Metal proven**: log shows `metal_m2v` default-on and
  the Adreno 840 device line in the Spotlight process, no
  Spotlight/SpringBoard crash in that boot.
- ✅ GPU compositing in backboardd (dock blur), WidgetRenderer and
  iconservicesagent have a Metal device; the pipeline archive-miss
  gate is open so pipelines compile on a miss.
- ✅ Buttons: action-button single press goes Home, power menu opens
  with Power+Volume Up/Down, ring toggle no longer brings a spinner.
- ✅ v160 log numbers: `swapsShown 15306`, `layers 0x1`,
  `refreshHz 60`, `panelHz 120`, `freeMB 158` at capture end.

## What does not work yet (v160)

- ❌ **Widgets are white.** Widget extensions stay frozen; exempting
  Weather/Calendar extensions caused crash-loop churn and spinner
  regressions, and the widget data/timeline/surface-notify gate is
  not solved. (One Shortcuts widget showed "No Shortcuts".)
- ❌ **No full GPU.** SpringBoard's Metal device stays hidden:
  unhiding it needs the MPSImage metallib staged, and there is no
  memory-neutral way to stage it yet at the current free-memory
  level. Home UI compositing is therefore not fully GPU-accelerated.
- ❌ **Bluetooth** — Settings page does not open. The controller
  bring-up (GENI SE18 UART, power sequence, firmware download) is
  not proven; firmware is bring-your-own.
- ❌ **Wi-Fi** — does not turn on. Peach/WCN7860 driver port is
  pending; firmware is bring-your-own.
- ❌ **Sound** — no audio output route (ADSP/ACDB/amp not ported);
  volume panel does not appear on Volume Up/Down alone, although
  the volume slider in Settings > Sounds & Haptics moves.
- ❌ **Camera** — no Camera app in the image, no sensor/ISP driver.
- ❌ **120 Hz presentation** — publishing a 120 Hz UI clock works
  (v156: `refreshHz 120`, vsync delivered at 120 Hz), but
  presentation stays capped near 60 fps (60.2 fps measured), likely
  an iPhone 11-profile / ProMotion gate; the exact property is
  unproven. The stable baseline publishes 60 Hz on a 120 Hz panel
  scan. **165 Hz** needs a DSI panel mode switch that does not
  exist in the kernel yet.
- ❌ Sensors, cellular, Face ID / fingerprint (expected to stay
  impossible), boot menu, permanent install, one-click installer.
- ❌ `iPhone19,7` (iPhone 18 Pro Max) identity — no DeviceTree/IPSW
  identity for it is available here, so no fake identity is used.
  The current profile is `iPhone12,1`; About shows iPhone 11.
- ⚠️ **Per-boot variance:** memory headroom is tiny (freeMB in the
  tens-to-low-hundreds), so crash-looper churn can kill a different
  process each boot (spinner, logo stuck, black screen, Settings
  crash have all been seen on near-identical configs). One stable
  boot is one sample, not proof of stability.

## Device compatibility

| Item | Value |
|---|---|
| Device | OnePlus 15, hardware **PLK110** (China); CPH2747 global software convert used for testing |
| Codename | `infiniti`, device `OP611FL1`, fastboot product `canoe` |
| SoC | Snapdragon 8 Elite Gen 5, **SM8850 (canoe)**, soc_id 660 |
| Display | BOE AD296 panel, 1272×2772, panel scan 120 Hz, framebuffer `0xfc800000` |
| Touch | Synaptics S3910 (SPI, GENI serial engine) |
| GPU | Adreno 840, chipid `0x44050a01`, gen80200 firmware (bring your own) |
| GIC | GICv3, distributor `0x17000000`, redistributor `0x17080000` |
| Bootloader | **Must be unlocked** |
| Host PC | Windows with fastboot (platform-tools) for probe packages; Linux for builds |

Other models/variants are **not** supported. Do not assume another
unit matches — verify panel/touch/GPU from your own firmware extract
first (see `windows-extract/` and `docs/METHOD.md` step 1).

## How it boots (architecture)

1. **UEFI** — Project-Aloha `oneplus-plk110` (SM8850/KaanapaliPkg)
   built with our changes: DisplayDxe + DisplayCaller enabled,
   hanging drivers' APRIORI dispatch skipped (ClockDxe, UFSDxe,
   OplusStorageDxe, DDRInfo, Ocdt, OplusS4Reset), AcpiTableDxe
   before UsbConfigDxe, an allow-all Security arch protocol and a
   stub Clock protocol installed late (KingMark6) so the USB config
   chain dispatches and enumerates, a 64 MB XNU payload reservation
   at `0xF0000000`, and the HackiOS loader embedded as a FREEFORM RAW
   section, launched synchronously at APRIORI end
   (`uefi/KingMarkDxe/`).
2. **Loader** — HackiOS `loader.efi` built for the `infiniti` board
   (`configs/board.dts`, `configs/soc.dtsi`). This UEFI launch path
   provides no GOP, so the loader falls back to the splash
   framebuffer `0xfc800000` and selects the `infiniti` profile
   (without this it fell back to qemu-virt and the kernel panicked
   in PL011 UART init). Prime cores use explicit MPIDRs
   `0x10000`/`0x10100`. The loader exposes **xnuloader** fastboot
   over USB.
3. **Kernel** — Darwin/XNU with the infiniti board support
   (`patches/kernel/`): display framebuffer/vsync/relbuf gates,
   Adreno gen8 GPU + Turnip/metal2vulkan for Metal, Synaptics S3910
   touch driver (`drivers/touch/synaptics.c`), battery reporting,
   button mapping, FPS overlay.
4. **Userspace gates** — libhakios hooks and small-image gate
   binaries (`patches/libhakios/`, `scripts/libhakios/`):
   MCProfileConnection answered locally (SpringBoard otherwise
   deadlocks in a synchronous XPC wait), `flashlight_check` no-op,
   `_exit`/`exit` refusal, CA VSync VBL-bit hook, Metal device
   hidden from SpringBoard but shown to backboardd / WidgetRenderer
   / iconservicesagent / Spotlight, pipeline archive-miss gate open,
   widget extensions and crash-looper daemons frozen, bsinit
   no-retry. **Never freeze synchronous-wait daemons**
   (accountsd, chronod, lsd) — that deadlocks SpringBoard.
5. **Bootargs** are exactly **337 bytes** (`configs/bootargs.txt`,
   `cpus=8 bootcpu=7`); longer bootargs panicked on device (v73).
   Do not lengthen them casually.

## Full method — starting from zero

This repository contains only code, scripts and docs. It does **not**
contain the iOS system image, kernel binary, loader binary, UEFI
boot image, metallib or any firmware — those are proprietary/private
and are never published here. Build or lawfully obtain every binary
yourself, from your own device or the upstream projects.

The complete step-by-step method (verify your unit → build UEFI →
loader board profile → kernel/drivers → userspace gates → boot and
verify) is in [`docs/METHOD.md`](docs/METHOD.md). In short:

```sh
git clone https://github.com/waliur29/infiniti-darwin.git
cd infiniti-darwin
```

Then follow `docs/METHOD.md`. Key success markers, in order:
xnuloader fastboot enumerates on the PC → `platform infiniti` in the
loader log → kernel entry, scheduler, IOKit, launchd → Apple logo →
lock screen → unlock → Home Screen. Capture the full log (20/20)
while testing and claim only what log/photo/video proves.

### Probe package flow (when a package is shared with a tester)

1. Extract into a **fresh folder** — never mix files from an older
   folder. A small hash-verified patch is applied into the current
   folder exactly as its instructions say; the apply step verifies
   hashes and refuses on mismatch.
2. Phone in fastboot mode, USB connected, keep it connected.
3. Run `1-probe.cmd`: it verifies SHA-256 hashes, checks product
   (`canoe`) and unlocked state, and only then RAM-boots. On any
   mismatch it stops and sends nothing.
4. Record the screen; during the 20/20 log capture, test unlock,
   Home swipe, Settings and Search. Send `patch-log.txt`,
   `probe-log.txt`, `loader-log.txt` and `log.txt` with the result.
   There is no auto reboot.
5. Stuck anywhere? Hold **Power** to force-restart back to Android.
   Do not rerun a failed probe before saving logs and photo/video.

## Repository layout

```text
README.md            This file
STATUS.md            Evidence-based progress log (proven vs unknown)
CHANGELOG.md         Probe-by-probe summary (current: v160)
CONTRIBUTING.md      Contribution + evidence rules
REFS.md              Hardware / reference notes
docs/METHOD.md       Full method from zero to the v160 state
docs/drivers.md      Per-driver gates, evidence and unknowns
drivers/             Our driver source (touch/synaptics.c) + index
configs/             board.dts, soc.dtsi, bootargs.txt (337 bytes)
patches/             Our changes to upstream trees, as patches only:
                     kernel/, loader/, libhakios/
scripts/libhakios/   Dev scripts for the libhakios images
                     (incl. inject_iconpool-v160.c, make-v160.py)
uefi/KingMarkDxe/    Our DXE checkpoint / loader-launch driver source
board.toml           Board definition (hardware vs software identity)
infiniti-ramboot-probe/board/   Board DTS files (same as configs/)
windows-extract/     Firmware extract scripts (run on your own device)
.github/             Issue & PR templates, CI checks
```

## Fork, update and develop

Forking is welcome — if this succeeds, the goal is that anyone can
use it easily **and** fork it to update/develop it themselves.

```sh
git remote add upstream https://github.com/waliur29/infiniti-darwin.git
git fetch upstream
git merge upstream/main   # or: git rebase upstream/main
```

- Keep device/board config separate from generic launcher code.
- Claim progress only from build logs, device logs, photos or
  video; mark unproven behaviour as unknown. One stable boot is one
  sample — per-boot variance is real.
- Update `STATUS.md` and `CHANGELOG.md` with every probe result.
- Verify byte diffs on binary gate patches: an inserted byte shifts
  everything after it and can silently kill a thread — that exact
  defect cost several probe versions. Same-size in-place edits only,
  re-signed, hash-verified.
- Never commit firmware, IPSW/system images, metallib, private
  packages, binaries, tokens, credentials, personal files or probe
  logs.
- Device-shipped code does not use Python; Python is only for small
  dev/build scripts.
- See [`CONTRIBUTING.md`](CONTRIBUTING.md) for the full rules.

## Troubleshooting

| Symptom | Likely meaning / next step |
|---|---|
| Script stops before sending | Compatibility check failed (wrong product / locked bootloader) or hash mismatch — fix that first; nothing was sent |
| Black screen, no stripes | BootShim/UEFI did not paint; save `probe-log.txt`, force-restart with Power, do not rerun blindly |
| Stripes stop, blocks stop increasing | Boot hung at that checkpoint — photograph, send log + photo |
| `platform qemu-virt` in loader log | Board profile not selected; kernel would panic in PL011 init — the script stops before `oem run` |
| PC shows `xnuloader` fastboot | USB enumeration works — payload staging is next |
| Stuck Apple logo | Userspace ran but no frame presented, or a synchronous-wait daemon was frozen; send logs + photo |
| Blinking Apple logo | SpringBoard restart loop; send logs + video |
| Lock screen, then spinner | Frame commit proven; SpringBoard/daemon churn under memory pressure — let capture finish, send logs |
| Home Screen, widgets white | Expected at v160; widget extension/data gate unsolved |
| Settings scroll ghosting | Expected at v160; SpringBoard has no Metal device yet |
| Anything stuck | Hold Power to force-restart; Android returns, nothing was flashed |

## What is NOT in this repository

No personal firmware, no IPSW/system image, no metallib, no private
boot-test packages, no loader/FD/boot binaries, no tokens or
credentials, no probe logs, no personal files. Proprietary files
needed for a full build must come from your own device or another
lawful source, or be extracted/built by script (see
`windows-extract/`; extract output stays private).

## Credits / upstream

- **Project-Aloha** (`mu_aloha_platforms`) — UEFI platform base,
  `oneplus-plk110` target. Its components keep their own
  licenses/attribution; see upstream `LICENSE`.
- **HackiOS** — loader/kernel path used after UEFI. Separate
  upstream project; its binaries are not redistributed here.
- **UniXNU** — reference only; not the main path.
- **ios-hyper** (Xiaomi 17 Pro Max, same SM8850/Adreno 840) —
  reference for the GPU/Turnip/Metal path.

## License

Upstream components keep their own licenses (above). The license
for this repository's own code/docs is **still pending the owner's
decision** — until then, all rights are reserved by the owner.
Forking on GitHub for personal development is welcome; please do not
redistribute private packages or proprietary files.
