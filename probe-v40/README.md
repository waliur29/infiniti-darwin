# OnePlus 15 RAM boot probe v40 — PRIVATE

## v40 next step: explicit prime-core MPIDRs, boot on prime core

- v39 result (probe-log + log.txt + photo): **platform infiniti
  proven** (`display 1272 x 2772 at fc800000`), kernel entered on
  core 0, PL011 panic gone — VM bootstrap, scheduler, IOKit,
  cpu 1 online — then panic cpu 0
  `[recount_track_cpu_kind]: element modified after free`.
  Photo markers unchanged (green+3, stage 6, cyan 4, magenta 16,
  yellow 3). No userspace/launchd/Home Screen.
- Cause: `cpus=6` takes only the small cores (small-cores=0x3f).
  Peridot proved this exact panic when the kernel gets only the
  small kind, and that `cpus=8 bootcpu=7` (big core) clears it.
  The prime cores cpu@10000/10100 were unreachable: the loader's
  core-shift mapping computed invalid MPIDRs 0x600/0x700
  (v35 PSCI error 2).
- v40 loader fix: explicit core MPIDRs in the board config
  (`core-mpidrs = <0x0 0x100 ... 0x500 0x10000 0x10100>`),
  generic loader support for the list; rebuilt loader.efi
  embedded in a rebuilt UEFI image (header v3). Same kernel,
  bootargs `cpus=8 bootcpu=7`. The script still stops before
  `oem run` unless platform is infiniti. Whether the prime
  core starts and the kernel passes the panic is unknown;
  result pending.
- RAM-only, compatibility check first, nothing flashed/wiped.

## v39 next step: loader GOP fallback fix

- v38 result (loader-log.txt + probe-log): xnuloader at t+35s,
  script stopped before `oem run` as designed. The loader log
  has **no `display ... at ...` line at all** and says
  `platform qemu-virt`. So the GOP protocol itself is missing
  when the loader starts — this UEFI launches it synchronously
  from APRIORI, before BDS connects controllers — it is not a
  framebuffer-base mismatch. The splash framebuffer is proven
  on screen at 0xfc800000, 1272x2772 (DTB cont_splash_region,
  stripe markers since v5).
- v39 loader fix: when no GOP is found, the loader uses that
  splash framebuffer, logs `display: no GOP; using splash
  framebuffer` + `display 1272 x 2772 at fc800000`, and selects
  the board whose fb-base matches (infiniti) instead of
  qemu-virt. The kernel also gets the real video base in
  boot_args (previously 0). Rebuilt loader.efi embedded in a
  rebuilt UEFI image (header v3); embed verified by hash.
- Same kernel, same bootargs `cpus=6 bootcpu=0`. The script
  still stops before `oem run` unless platform is infiniti.
  Whether the kernel then boots past the PL011 panic is
  unknown; result pending.
- RAM-only, compatibility check first, nothing flashed/wiped.

## v38 next step: platform diagnostic (short)

- v37 result: xnuloader at t+35s, payload staged, `oem run`
  OKAY, kernel entered on core 0 (`cpus=6 bootcpu=0`), then
  the same early panic as v34 ("Invalid kernel stack
  pointer", ESR 0x96000010). Photo markers unchanged
  (green+3, stage 6, cyan 4, magenta 16, yellow 3). No
  userspace.
- Root cause found in the log: the fault is the kernel's
  PL011 UART init writing UARTCR (+0x30, values
  0x300/0x70/0x301) at phys 0x09000000 — the QEMU-virt
  platform's UART (x1=0x9000000 in the panic registers,
  `serial=3` in the cmdline). The loader picks its board
  profile by matching the GOP framebuffer base against the
  board fb-base (infiniti: 0xfc800000); it apparently did
  not match on this phone, so the loader fell back to the
  qemu-virt profile (wrong GIC/UART/io window). Our
  board-config defect.
- v38: same proven v33 image, same kernel, same bootargs.
  The script reads the loader log after xnuloader appears,
  copies the `display ... at ...` and `platform ...` lines
  into probe-log.txt, and stops before `oem run` unless
  the platform is infiniti. Short run (~1 minute). That
  gives the real GOP framebuffer base to fix the profile.
- RAM-only, compatibility check first, nothing
  flashed/wiped.


## v37 next step: bootargs only

- v36 result: xnuloader at t+35s, payload staged, `oem run`
  OKAY, but core 5 never started — "PSCI error 2", same as
  core 7 in v35. Photo markers unchanged (green+3, stage 6,
  cyan 4, magenta 16, yellow 3). Kernel never ran.
- So the loader's PSCI secondary-core start fails generally
  on this firmware, not only for prime-core MPIDR mapping.
- Only change: bootargs `cpus=6 bootcpu=0` — kernel runs on
  the already-running core 0 (no loader PSCI start needed),
  with cpus=6 topology instead of v34's cpus=1.
- Same proven v33 image and same kernel binary. RAM-only,
  compatibility check first, nothing flashed/wiped.

## v35 result (proven — core 7 never started, PSCI error)
- Photo crop-checked: green+3, loader stage 6, cyan sub-stage
  4, magenta 16 (cap), yellow 3 — same markers as v34.
- probe-log: hash OK, canoe, unlocked yes, Booting OKAY;
  xnuloader at t+35s, payload staged, `oem run` OKAY; log
  capture identical (1119 bytes) all 20 times.
- log.txt: kernel loaded, then "core 7 did not start: PSCI
  error 2" (firmware answered -2). The kernel never ran;
  no userspace. Regressed versus v34 (kernel entry + panic),
  but diagnostic: DTB prime cores are cpu@10000/10100, so
  core 7's MPIDR is 0x10100, while the loader's core-shift=8
  mapping computes 0x700 — an invalid MPIDR, hence PSCI
  INVALID_PARAMETERS. Our board-config defect.

## v36 next step: bootargs only
- Same proven v33 UEFI/loader image and same kernel binary
  (hashes unchanged). No source build in this step.
- Only change: bootargs `cpus=6 bootcpu=5` — core 5's MPIDR
  0x500 is valid under the loader mapping, and the kernel
  stays off the prime cluster it cannot address yet.
  Whether the v34 stack-pointer panic clears on core 5 is
  unknown; result pending. A loader/board fix for the prime
  cores (explicit MPIDR list) is still needed later.

## v34 result (proven — kernel entry, early panic)
- Photo crop-checked: green+3, loader stage 6, cyan sub-stage
  **4** (first command), magenta 16 (cap), yellow **3**
  (transfer event).
- probe-log: hash OK, canoe, unlocked yes, Booting OKAY;
  xnuloader at t+35s, kernel payload staged, `oem run` OKAY.
- log.txt: XNULOADER loaded the kernel and jumped; kernel
  returned with early panic **"Invalid kernel stack pointer"**
  (ESR 0x96000010). Message buffer reached processor 0 init.
  Userspace/launchd/Home Screen did not appear.
- Board check: soc.dtsi GIC values match the phone DTB exactly
  (dist 0x17000000, redist 0x17080000, size 0x200000, stride
  0x40000), so the peridot redistributor-size defect is NOT
  present here. DTB CPUs: cpu@0..500 (6 cores) + cpu@10000/
  10100 (2 prime cores, second cluster).

## v35 next step: bootargs only
- Same proven v33 UEFI/loader image and same kernel binary as
  v34 (hashes unchanged). No source build in this step.
- Only change: bootargs `cpus=8 bootcpu=7` instead of `cpus=1`
  (the proven peridot/sunfish path: kernel on the big core,
  loader keeps its own core). Whether this clears the panic on
  SM8850 is unknown; result pending.

## v33 result (proven — enumeration breakthrough)
- Photo (01:53, crop-checked): full stripes, early-DXE 5 white
  blocks, bottom band green+3 (StartImage), loader stage 6 (USB
  started), cyan USB sub-stage **3** (host connected), magenta
  small blocks 15, yellow small blocks **10** (connected event),
  red exception line(s). Middle diagnostic rows: yellow 1 (Qcom
  USB device handle), white 1 (USB config protocol present),
  green 1 (Clock protocol present); no blue EFI_USBFN_IO blocks
  visible.
- probe-log: hash OK, product `canoe`, unlocked yes,
  `Booting OKAY`; **xnuloader fastboot appeared on the PC at
  t+35s and stayed to at least t+110s** (log ends there).
- Versus v31 (cyan 2, NoEvent only, no fastboot): the stub Clock
  protocol at KingMark6 + UsbConfigDxe dispatched right after it
  let the USB config chain enumerate.

## v34 next step: kernel payload
- Same proven v33 UEFI/loader image (img sha256
  `c172019d4dc85df7b33f42030e69c8a9c5b13244cfdc60eea359aa342c27ef05`,
  header v3). No UEFI rebuild in this step.
- Script: compatibility check (product `canoe`, unlocked),
  `fastboot boot` (RAM only), wait up to 120 s for `xnuloader`,
  `getvar product/result`, save `loader-log.txt`, stage a
  kernel-only XNUP payload (kernel 20,612,320 bytes + cmdline
  `cpus=1 launchd_unsecure_cache=1 epoch=...` + usb=1; no
  ramdisk/system image yet), `oem run`, then capture
  `oem log` / `get_staged log.txt` every 15 s for 5 minutes.
  Any failed step stops before `oem run`.
- This only proves whether the Darwin kernel starts on SM8850.
  Userspace/Home Screen are later steps; result unknown.

## Marker meanings
- Bottom band: white+7/+8 connecting USB handles, cyan+1
  searching, yellow+2 LoadImage, green+3 StartImage, magenta+4
  loader returned, magenta+5 loader not found, magenta+6/+7/+8
  LoadImage errors.
- Orange blocks: sub-checkpoints between KingMark5 and
  KingMark6 (1 SPI/HSUart/PmicGlink, 2 UsbPwrCtrl/OplusSecurity/
  UsbfnDwc3, 3 AcpiTable/Buttons/Display/SimpleFb).
- Middle diagnostic rows: blue = EFI_USBFN_IO handles, yellow =
  Qcom USB device handles, white 1/0 = USB config protocol
  present, green 1/0 = Clock protocol present.
- Top white blocks: 1 entry, 2 GOP/platform, 3 watchdog,
  4 payload parsed, 5 USB start attempted, 6 USB started,
  7 USB unavailable, 8 kernel payload. Red line = exception.
- Cyan blocks: 1 loop, 2 handle_event returned, **3 host
  connected**, 4 first command.
- Magenta small blocks: 1 USB protocol found, 2 start_ex OK,
  then 1+log2 of handle_event returns (cap 16).
- Yellow small blocks: last USB event (10 connected,
  11 disconnected; none = NoEvent only).

## Compatibility
- OnePlus 15 only (PLK110 / product `canoe`), bootloader
  unlocked. RAM-only: no flash, no wipe, no repartition.

## Run
1. Extract into a **new, separate folder**; do not mix old files.
2. Phone in fastboot mode, USB connected, run `1-probe.cmd`.
3. Keep USB connected the whole run (about 7 minutes: xnuloader
   wait + kernel log capture). Photo/video the screen.
4. Send `probe-log.txt`, `loader-log.txt`, `log.txt` and the
   screen photo/video.
5. If stuck, hold Power to force-restart back to Android. Do
   not rerun after a failure.