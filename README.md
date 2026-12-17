# OnePlus 15 iOS RAM Boot

Experimental RAM-only porting work to boot iOS on the OnePlus 15
(hardware **PLK110**, codename **`infiniti`**, Snapdragon 8 Elite
Gen 5 **SM8850 / canoe**) via UEFI and the HackiOS loader — no
flashing, no wipe, Android stays untouched.

> **⚠️ Experimental — iOS does not boot yet.**
> On real hardware, UEFI now runs, DXE drivers dispatch, and the
> HackiOS loader starts, parses its payload and starts USB
> (probe v23, photo + log evidence: stage 6, cyan sub-stage 2),
> but the PC does not see the xnuloader fastboot device yet and a
> fault follows before host-connected. Probe v24 (connect every
> controller) regressed on device (stage 6, cyan row gone, no
> fastboot to t+165s); probe v25 (connect only USB handles) showed
> the event loop spinning >=128 NoEvents with no host-connected
> (cyan 2, magenta 8 cap, red exception line, no fastboot to
> t+80s); probe v26 (host-side USB drivers no longer
> dispatched) showed the same NoEvent spin (cyan 2, magenta 16 cap
> = >=32768 returns, no yellow event row, red exception line);
> probe v27 restored ClockDxe dispatch in its stock position and
> stopped there (cyan 8, black ~3.5 s, loader never launched, no
> fastboot to t+55s); probe v28 dispatched ClockDxe at the end
> of APRIORI and stopped at checkpoint 6 (black ~13.5 s, loader
> never launched, no fastboot to t+70s); probe v29 dispatched
> AcpiTableDxe before UsbConfigDxe (UsbConfigDxe's depex needs
> the ACPI SDT protocol, so UsbConfigDxe/UsbInitDxe likely never
> dispatched before) plus SecurityStubDxe, but regressed:
> white+7, cyan+1, yellow+2, then magenta+4 — LoadImage failed
> and the loader never ran (no fastboot to t+80s); probe v30
> skipped SecurityStubDxe again and recovered to the v26
> position (green+3, stage 6, cyan 2, magenta 16 cap, no
> fastboot to t+130s); probe v31 installed an allow-all
> Security arch protocol early (UsbfnDwc3Dxe's depex needs it;
> stock SecurityStubDxe breaks LoadImage via Security2
> deferral) and was identical to v26/v30 (green+3, stage 6,
> cyan 2, magenta 16 cap, no fastboot to t+120s); probe v32
> installed a stub no-op Clock protocol at KingMark5 and
> regressed (bottom band white 5, loader never launched, no
> fastboot to t+90s — SPIDxe/HSUartDxe/DisplayDxe also reference
> the Clock protocol and the stub can hang the first consumer).
> Probe **v33** installs the stub at KingMark6, dispatches
> UsbConfigDxe right after it and skips CPRDxe — and **USB
> enumeration worked**: cyan 3 (host connected), yellow 10
> (connected event), and `xnuloader` fastboot on the PC from
> t+35s (photo + probe-log evidence). Probe **v34** kept that
> image and stages a kernel-only payload to xnuloader
> (`oem run`, `cpus=1`, log capture): the kernel entered, then
> early-panicked ("Invalid kernel stack pointer"). Probe **v35**
> keeps the same image/kernel and changes only bootargs to
> `cpus=8 bootcpu=7`, result pending. Nothing in
> this repository is a finished iOS installer. Do not expect a Home
> Screen yet.

![Status](https://img.shields.io/badge/status-experimental-orange)
![iOS boot](https://img.shields.io/badge/iOS%20boot-not%20yet-red)
![RAM only](https://img.shields.io/badge/RAM--only-no%20flash-blue)
![Device](https://img.shields.io/badge/device-OnePlus%2015%20PLK110-green)

**Order of work:** (1) iOS boot → (2) boot menu → (3) easy
installer for other OnePlus 15 owners.


## Device compatibility

| Item | Value |
|---|---|
| Device | OnePlus 15, hardware **PLK110** (China), software CPH2747 global convert also used for testing |
| Codename | `infiniti`, device `OP611FL1`, fastboot product `canoe` |
| SoC | Snapdragon 8 Elite Gen 5, **SM8850 (canoe)**, soc_id 660 |
| Display | BOE AD296 panel, 1272×2772 |
| Touch | Synaptics S3910 (SPI) |
| GPU | Adreno 840 |
| Bootloader | **Must be unlocked** |
| Host PC | Windows with `C:\platform-tools\fastboot.exe` (or fastboot in PATH) for current probe packages |

Other models/variants are **not** supported. The launcher script
checks fastboot product and unlocked state first and sends nothing
if they do not match.

## What works so far (proven on hardware)

Evidence rule: progress is claimed only from build logs, device
logs, photos or video. Full history with probe-by-probe evidence is
in [`STATUS.md`](STATUS.md); summary in
[`CHANGELOG.md`](CHANGELOG.md).

- ✅ Firmware/board identification: SM8850/canoe, `infiniti`,
  panel/touch/GPU/GIC layout verified from the device's own extract.
- ✅ UEFI build: Project-Aloha `oneplus-plk110` target
  (SM8850/KaanapaliPkg, RELEASE, NoSb) builds; boot image header v3.
- ✅ BootShim → UEFI FD entry → PrePi → early DXE on the phone
  (probe v9–v10, stripe markers + logs).
- ✅ DXE dispatch progress checkpoint-by-checkpoint (v11–v18):
  core/GIC/timer, SPMI/PMIC, storage/variable groups pass after
  skipping drivers that hang in this RAM-boot context
  (ClockDxe, UFSDxe, OplusStorageDxe, DDRInfo, Ocdt, OplusS4Reset).
- ✅ HackiOS `loader.efi` embedded in the UEFI firmware volume and
  launched synchronously from DXE (v20–v21).
- ✅ Loader entry, GOP/platform detection and watchdog stage
  reached on device (v21: green band + 3, loader stage 3).
- ✅ Payload parse and USB start reached on device (v22: loader
  stage 6 after the 64 MB XNU Payload reservation fix), followed
  by a fault; the PC never saw a fastboot device (log to t+115s).
- 🔧 v23 fix built: `UsbInitDxe` was in the firmware volume but
  never dispatched (not in APRIORI), so the USB PHY/controller was
  never initialised. v23 dispatches it and adds USB sub-stage
  markers. **On-device result pending.**

## What is still missing

- ❌ USB enumeration on the PC (xnuloader fastboot) confirmation —
  waiting on the v23 device result.
- ❌ XNU kernel boot, iOS userspace, SpringBoard/Home Screen.
- ❌ iPhone 18 Pro Max (`iPhone19,7`) identity — no DeviceTree/IPSW
  identity for it is available here, so no fake identity is used.
  Current known profile work is based on `iPhone12,1`.
- ❌ GPU (Adreno 840), touch, Wi-Fi, audio and other iOS drivers.
- ❌ Boot menu (Android / iOS / Fastboot / Recovery) — planned
  after iOS boots; if it ever needs flashing, that will be a
  separate, explicitly approved step.
- ❌ One-click public installer — planned after boot works, so
  other OnePlus 15 owners can use it easily.

## Safety: RAM-only, no flash

- Every probe uses `fastboot boot` (RAM only). **No partition is
  flashed, wiped or repartitioned.** Android and user data are not
  touched by these packages.
- **Return to Android:** hold **Power** to force-restart. The RAM
  image is gone after reboot.
- If a probe fails or hangs, do **not** rerun it before saving the
  screen photo/video and `probe-log.txt` — that evidence is how the
  next fix is found.
- Private boot-test packages contain device firmware and are
  **never published**. Only scripts/docs/source in this repo are
  public.

## Easy use (current probe flow)

There is no public release yet. When a probe package is shared with
a tester, the flow is:

1. Extract the package zip into a **fresh folder** — never mix files
   from an older folder (old scripts/bootargs invalidate runs).
2. Put the phone in fastboot mode and connect USB.
3. Run `1-probe.cmd`. It verifies SHA256 hashes, checks product
   (`canoe`) and bootloader unlocked state, and only then RAM-boots.
   If anything mismatches, it stops and sends nothing.
4. Wait the full poll (240 s), record the screen (photo/video), and
   send `probe-log.txt` with the result.
5. Stuck screen? Hold Power to force-restart back to Android.

The future public installer will keep this shape: compatibility
check first, one click, clear warnings, and an obvious way back to
Android.

## Screen markers (how to read a probe)

Colour stripes accumulate as boot stages pass. The two marker rows
that matter most in recent probes:

**Bottom band (loader launch):**

| Marker | Meaning |
|---|---|
| cyan + 1 white block | Searching firmware volume for loader |
| yellow + 2 | Loader found / LoadImage |
| green + 3 | StartImage — loader entered |
| magenta + 4 | Loader returned after green + 3 |
| magenta + 5 | Loader not found in firmware volume |
| magenta + 6 | LoadImage failed: EFI_SECURITY_VIOLATION |
| magenta + 7 | LoadImage failed: EFI_ACCESS_DENIED |
| magenta + 8 | LoadImage failed: other error |

**Middle diagnostic rows (v32, black strips in the stripes):**
blue blocks = EFI_USBFN_IO handle count, yellow blocks = Qcom USB
device protocol handle count, white 1/0 = Qcom USB config
protocol present, green 1/0 = Clock protocol present (cap 16).
**Orange blocks (v33+):** sub-checkpoints between KingMark5 and
KingMark6 (1 SPI/HSUart/PmicGlink, 2 UsbPwrCtrl/OplusSecurity/
UsbfnDwc3, 3 AcpiTable/Buttons/Display/SimpleFb done).

**Top white blocks (inside the loader):**

| Blocks | Stage |
|---|---|
| 1 | Loader entry |
| 2 | GOP / platform detected |
| 3 | Watchdog armed |
| 4 | Payload parsed |
| 5 | USB start attempted |
| 6 | USB started (xnuloader fastboot should appear on PC) |
| 7 | USB unavailable, loader holding |
| 8 | Kernel payload launch |
| red top row | Exception / fault |

## Repository layout

```text
README.md            This file
STATUS.md            Evidence-based progress log (proven vs unknown)
CHANGELOG.md         Probe-by-probe summary
CONTRIBUTING.md      Contribution + evidence rules
REFS.md              Hardware / reference notes
.github/             Issue & PR templates, CI checks
probe-v36/           Current probe launcher script + README/changelog
                     (scripts only; older probe folders are removed
                     at every update — history is in STATUS/CHANGELOG)
uefi/KingMarkDxe/    Our DXE checkpoint / loader-launch driver source
infiniti-ramboot-probe/board/   Board DTS files
windows-extract/     Firmware extract scripts (run on your own device)
```

Private packages, firmware extracts, binaries and logs are kept out
of this repository on purpose (see below).

## Build (UEFI probe image)

Upstream: Project-Aloha `mu_aloha_platforms`, target
`oneplus-plk110` (SM8850/KaanapaliPkg, RELEASE, NoSb), submodules
pinned by that tree. Our changes on top: KingMark/KingSub checkpoint
drivers in the APRIORI list, dispatch of the hanging drivers listed
above skipped, HackiOS `loader.efi` embedded as a FREEFORM RAW
section (the binary itself is not in this repo), 64 MB XNU Payload
memory reservation.

```sh
# in a mu_aloha_platforms checkout with submodules initialized
PATH=<venv>/bin:/usr/lib/llvm-23/bin:$PATH \
CLANG_BIN=/usr/lib/llvm-23/bin/ \
<venv>/bin/python build_uefi.py -d oneplus-plk110
# output: Build/KaanapaliPkg/oneplus-plk110.img (boot header v3)
```

Board/device config is kept separate (`board/`, `uefi/`) so other
variants can be added without touching the launcher. Device-shipped
code does not use Python; Python is only for small dev/build scripts.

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
  video; mark unproven behaviour as unknown.
- Update `STATUS.md` and `CHANGELOG.md` with every probe result.
- Clean up the repository at **every** update: remove duplicate,
  stale or superseded files (old probe doc folders, temporary or
  unused files, build artifacts) in the same push, keeping only
  the current probe docs, needed source, build scripts, CI,
  templates and board config. Never delete needed source/docs on
  suspicion, and keep README/STATUS links working.
- Never commit firmware, IPSW/system images, private packages,
  binaries, tokens, credentials, personal files or probe logs.
- See [`CONTRIBUTING.md`](CONTRIBUTING.md) for the full rules.

## Troubleshooting

| Symptom | Likely meaning / next step |
|---|---|
| Script stops before sending | Compatibility check failed (wrong product or locked bootloader) or hash mismatch — fix that first; nothing was sent to the phone |
| Black screen, no stripes | BootShim/UEFI did not paint; save `probe-log.txt`, force-restart with Power, do not rerun blindly |
| Stripes stop, white blocks stop increasing | Boot hung at that checkpoint — count the blocks, photograph the screen, send log + photo |
| Green band + 3, top blocks = 3 | Loader reached watchdog; payload parse not confirmed (this was v21) |
| Red line through stage row | Loader exception/fault (v23 marker; stage blocks stay visible) |
| Cyan blocks below stage row | USB sub-stages: 1 loop, 2 handle_event, 3 connected, 4 command |
| PC shows a fastboot device after stage 6 | xnuloader USB is alive — that is the next milestone |
| Phone stuck on stripes | Hold Power to force-restart; Android returns, nothing was flashed |

## What is NOT in this repository

No personal firmware, no IPSW/system image, no private boot-test
packages, no loader/FD/boot binaries, no tokens or credentials, no
probe logs, no personal files. Proprietary files needed for a full
build must come from your own device or another lawful source, or be
extracted/built by script (see `windows-extract/`; extract output
stays private). A future public release will follow the same rule:
code and scripts public, proprietary files supplied by each user
from their own device.

## Credits / upstream

- **Project-Aloha** (`mu_aloha_platforms`) — UEFI platform base,
  `oneplus-plk110` target. Its components keep their own
  licenses/attribution; see upstream `LICENSE`.
- **HackiOS** — loader/kernel path used after UEFI. Separate
  upstream project; its binary is not redistributed here.
- **UniXNU** (incl. the fairlady/SM8850 reference) — reference only;
  not the main path and not proven on this hardware.

## License

Upstream components keep their own licenses (above). The license
for this repository's own code/docs is **still pending the owner's
decision** — until then, all rights are reserved by the owner.
Forking on GitHub for personal development is welcome; please do not
redistribute private packages or proprietary files.

## Repository description & topics (for GitHub settings)

- Description: `Experimental RAM-only iOS boot port for OnePlus 15 (PLK110, SM8850/canoe) via UEFI + HackiOS loader — no flash, no wipe. iOS not booting yet.`
- Topics: `oneplus-15`, `ios`, `ram-boot`, `uefi`, `hackios`,
  `xnu`, `snapdragon`, `sm8850`, `canoe`, `infiniti`, `fastboot`,
  `experimental`
