# OnePlus 15 iOS RAM boot — status

Evidence rule: progress is claimed only from build logs, device
logs, photos or video. Anything unproven is marked unknown.
All probes are RAM-only (`fastboot boot`); nothing has been
flashed, wiped or repartitioned.

## Firmware verification (2026-12-17)
- Extract: `oneplus15-firmware-20261217-0903.rar`, 18 MB, SHA256 matched.
- model=CPH2747 (global software), device=OP611FL1,
  build CPH2747_17.0.1.201(EX01), Android 17.
- Hardware is PLK110 (China) per the owner, converted to global software.
- SoC: soc_id 660, machine CANOE, Snapdragon family, revision 2.0 —
  SM8850 Snapdragon 8 Elite Gen 5 (canoe).
- DTB model: "Qualcomm Technologies, Inc. Canoe MTP,infiniti", board-id 8.
- verifiedbootstate=orange → bootloader unlocked (proven).
- Display panel (bootargs): AD296_P_3_A0020_dsc_cmd, BOE, 1272×2772.
- Touch: Synaptics S3910 (synaptics-s3910:boe), SPI.
- GPU: Adreno 840 v2, chipid 0x44050a01, gen80200/gen80000/gen80900
  firmware + zap present.
- GICv3: distributor 0x17000000, redistributor 0x17080000, size 2 MB,
  stride 256 KB.
- firmware.tar: 194 files; ADSP/CDSP/GPU/WLAN firmware present.
- Firmware stays private; never uploaded publicly.

## Board package and first probe (2026-12-17)
- `infiniti` board package created (panel AD296, GIC as above,
  Adreno 840, UFS 1d84000, touch S3910 spi@1a80000 irq 158 reset 159);
  board check passed, loader.efi built.
- First consolidated private probe zip sha256
  `ecea7b5866caf48ba96e9379308f3bbec480848c3ba7afe812d21f1a6fb39aa4`.
- Blocker then: no canoe UEFI image / fb-base yet, so no
  probe-loader.img; the script verified hashes and stopped by
  itself, sending nothing to the phone.

## UEFI target, framebuffer, profile (2026-12-17)
- Project-Aloha `mu_aloha_platforms` has a `oneplus-plk110` target
  (SM8850/KaanapaliPkg, 1272×2772, PLK110).
- FD base 0xFF300000, size 0x400000, boot header v3.
- Framebuffer candidate from the extracted DTB `cont_splash_region`:
  0xFC800000, size 0x2B00000. Later proven on screen by stripe markers.
- iPhone19,7 (iPhone 18 Pro Max) DeviceTree/IPSW identity is not
  available here (only iPhone12,1 is known), so no fake identity is
  used in any package.

## UEFI build complete (2026-12-17)
- With the owner's explicit approval, the flagged submodule code was
  used for the build.
- Project-Aloha oneplus-plk110 KaanapaliPkg RELEASE (NoSb) build
  succeeded (exit 0, 6m38s); SM8850_EFI.fd 4.0 MB,
  oneplus-plk110.img 2.2 MB, boot header v3.
- Package zip sha256
  `5d0afe7d870bade5dbd0bb7e178b0ef80e1883df94e21f49bd9ab69c3e3ffd24`,
  SHA256SUMS verified after extraction.

## Probe v2 result + v3 (2026-12-17)
- v2 on device: hash OK, product canoe, unlocked yes, Booting OKAY,
  but black screen.
- Cause: the PLK110 config had DisplayDxe + DisplayCallerDxe
  commented out (only SimpleFbDxe), so the panel never turned on.
- v3 enabled DisplayDxe + DisplayCaller; rebuild OK, img 2322432 bytes.
- Package `infiniti-ramboot-probe-v3-PRIVATE.zip` sha256
  `6a0cea0d086726f79b934679dadf08b8ba08a8b4949a92be2780ccd982267c62`.

## Probe v3 result + v4 diagnostic (2026-12-17)
- v3 on device: hash OK, canoe, unlocked, Booting OKAY, still black.
- FB address matches DTB cont_splash_region 0xFC800000/0x2B00000.
- v4: DisplayCaller removed; new KingDiagDxe paints colour stripes
  directly to the FB with white stage blocks on top (1 DXE,
  2 display protocol, 3 power on, 4 off+on, 5 GOP), repaints every
  5 s, warm-resets at ~45 s if DXE is reached. Script polls
  fastboot/adb for 70 s.
- Package v4 zip sha256
  `5b69948f459d47ccc5b4c2b38e14fbf422ed500608e39e1e340ed9e1e196e82a`.

## Probe v4 result + v5 stage diagnostic (2026-12-17)
- v4 on device: hash OK, canoe, unlocked, Booting OKAY, black
  screen, no fastboot/adb in 70 s (auto-reboot not proven).
- v5 markers: BootShim=red, PrePi=green, DXE handoff=blue,
  early DXE=stripes+5 blocks; watchdog ~90 s; script polls 130 s.
- img sha256
  `61fc6153827bde28c9fd54744fc67758a6e3f2d4030818701c840d5876834f48`,
  header v3. Package v5 zip sha256
  `f55dde9bc7c57096964176cf4578e58e242009b870afd19e144b52dd3c205217`.

## Probe v5 result + v6 cumulative stripes (2026-12-17)
- v5 on device: red screen (photo evidence — BootShim ran, FB
  address correct), then black, no reboot. Hang at PrePi/DXE
  handoff, exact stage unknown.
- v6: cumulative 1 MB stripe chunks — 0 red BootShim, 1 orange FD
  entry, 2 yellow MMU-off, 3 white stack, 4 green PrePi, 5 cyan
  cache, 6 magenta MMU-on, 7 blue DXE handoff, 8 purple exception
  vector; watchdog bark 30 / bite 40 s; script polls 75 s.
- img sha256
  `b113b62e508a0918b394b956e19ef9e07747f4bd0c6476361b631a30759d2393`.
  Package v6 zip sha256
  `b54a19d2ea848f802f88caa44e1e6edd8d58cbac3d7512bd96e260cc0e553098`.

## Probe v6 result + v7 BootShim bisect (2026-12-17)
- v6 on device: only the red chunk 0 stripe (photo), then black;
  log hash OK, canoe, unlocked, Booting OKAY, no reboot/adb in 55 s.
- Diagnosis: BootShim start proven; FD entry (orange chunk 1) never
  appeared — hang inside BootShim (watchdog/copy/cache/jump), exact
  place unknown. Watchdog bite reboot also did not happen.
- v7 markers inside BootShim: chunk 1 orange=watchdog done,
  2 yellow=copy done, 3 white=cache done, 4 magenta=jump; FD entry
  moved to chunk 5 green, later stages 6–12.
- img sha256
  `d5982866581d45a7000905428800794106a0e407d5fd15a48fa2c9fc37aae4fb`.
  Package v7 zip sha256
  `f6e50bd04e1be191980720e4d5ae6c34d92d985409bcfd74bcd738b166bea3ef`.

## Probe v7 result + v8 MMU-off jump (2026-12-17)
- v7 on device: 5 stripes (red, orange, yellow, white, magenta),
  then black; log OK, no reboot/adb in 75 s. BootShim
  watchdog/copy/cache/jump proven; FD entry (green) never appeared.
- Checks: FD first instruction 0x1401dc00 = b +0x77000, PrePi entry
  code present at FD+0x77000, FD base 0xFF300000 right after the
  splash region, inside DRAM bank 0xE25A0000–0xFF800000. Suspected
  execute-never FD region / MMU state; exact cause then unknown.
- v8: FD copy readback verify before the jump (chunk 5 green=OK,
  purple=mismatch hang), then MMU/cache off + TLB invalidate at the
  current EL before jumping; PrePi stripes shifted +1.
- img sha256
  `6c786fb0baf571b61f41898aadbbffc5c0c478e6d18f52f38c327de33c4121ac`.
  Package v8 zip sha256
  `ff1618be848e197ecbe4d7d5a7335bc823113e9087228ac0ef732753244aa334`.

## Probe v8 result + v9 literal-pool fix (2026-12-17)
- v8 on device: 6 stripes (red, orange, yellow, white, magenta,
  green), then black; FD copy verify OK, FD entry cyan never came.
- Root cause found: BootShim's literal pool landed after the
  `_Payload` label, so `adr _Payload` pointed at the pool and the FD
  copy was shifted by the pool size (64 bytes in v8); the FD entry
  executed literal data. Same bug in v5–v8 (delta 8/16/48/64 bytes);
  v3/v4 had delta 0. Copy-verify compared against itself, so it
  never caught this. Our code defect.
- v9: `.ltorg` flushes the pool before `_Payload` (adr offset ==
  shim size 1168, verified), plus an identity L1 page table
  (0xFF700000, 1 GB blocks, FD executable, low 2 GB device XN)
  instead of MMU-off.
- img sha256
  `9477992da4926bbcbd50b3e23845674b6663aa8b9c67654d64928ff412531643`.
  Package v9 zip sha256
  `0779c7e1ed2760298c392426a5ef3e18570fa801c4c3e0ae58cbdaeccdf4fcad`.

## Probe v9 result + v10 to DXE (2026-12-17)
- v9 on device: 9 stripes, then reboot, black screen. Log OK.
- Diagnosis: FD entry, PrePi MMU-off, stack and PrePi C proven.
  Chunk 10 (cache step done) never appeared — hang/slowness in
  CEntryPoint platform init / cache ops, exact place unknown.
  Reboot was probably the 40 s watchdog bite.
- v10: watchdog bark 110 / bite 120 s, PrePi paint delay cut,
  chunk 10 orange = platform init done, KingDiag diagnostic reboot
  removed so DXE dispatch can continue to DisplayDxe/BDS.
- img sha256
  `b43273474d7acd0a3b3c9c0cda0a6cce898ed32b6663d33a7e01ed463f6596c0`.
  Package v10 zip sha256
  `913a0d8562ba20e3318f0d4bf45d249bdf369b60eaa698a56b30c78fdfbf2fad`.

## Probe v10 result + v11 DXE checkpoints (2026-12-17)
- v10 on device: stripes grew to full screen + 5 white blocks on
  top, then black screen, stopped. Early DXE proven; hang in a later
  DXE driver or display/BDS turned the screen black — unknown.
- v11: 7 KingMark checkpoint markers in APRIORI (1 core CPU/GIC/
  timer, 2 clock, 3 SPMI/PMIC, 4 storage/variable, 5 BDS installed,
  6 DisplayDxe+SimpleFb repaint, 7 dispatch end repaint + 1 s timer
  band); white blocks in the bottom black band = checkpoint.
- img sha256
  `f33a25d7b971a4972cd32315ad1245e69e820e854bef3a52828fc5e3d97db2de`.
  Package v11 zip sha256
  `d86eec517e7d21c4138c223fcdf58be25c6b55447f0080feabf5696509c4ca08`.

## Probe v11 result + v12 sub-checkpoints (2026-12-17)
- v11 video: full stripes + 5 white blocks on top, only 1 white
  block in the bottom band (checkpoint 1 done), black at ~22 s.
  Log OK, no reboot/adb in 105 s.
- Diagnosis: hang in the Qcom group between checkpoints 1–2
  (RamPartition/Smem/DALSYS/HWIO/ChipInfo/PlatformInfo/HALIOMMU/
  ULog/IPCC/CmdDb/PwrUtils/Npa/Rpmh/Mailbox/QcomScmi/Calibration/
  Vcs/Clock), exact driver unknown.
- v12: 8 KingSub markers in that group (cyan blocks: 1 ram/smem,
  2 dalsys/hwio, 3 chip/platform, 4 iommu/ulog/ipcc, 5 cmddb/
  pwrutils, 6 npa/rpmh, 7 mailbox/scmi, 8 calibration/vcs; then
  checkpoint 2 = clock).
- img sha256
  `aba88fef658c70883930824f5b357009da460769e6a460710cbb9636b0186c51`.
  Package v12 zip sha256
  `d44d2db24074044b4cbb16cea0d109bc9131431473c849b02fb31bf8b7b47953`.

## Probe v12 result + v13 ClockDxe skip (2026-12-17)
- v12 video: 8 cyan blocks + 1 white block at the end, black at
  ~28 s. Log OK, no reboot/adb in 75 s.
- Diagnosis: Calibration/Vcs done (cyan 8); checkpoint 2 (clock
  done) never appeared — hang in ClockDxe or ClockDxe turned off
  the display clock; which one is unknown.
- v13: ClockDxe APRIORI dispatch skipped (ABL left clocks running;
  binary depex is TRUE so other drivers still run).
- img sha256
  `cd92b3ff4d059f4e5e3dc0c6749140f7e660e860576d16d1c19b9e69d19ef606`.
  Package v13 zip sha256
  `3ae17e69c4dcae7b3325a85c7fd3c45f519c42a458e57275f1879a50e589904f`.

## Probe v13 result + v14 storage sub-checkpoints (2026-12-17)
- v13 video: full stripes, 3 white blocks at the bottom, black at
  ~24 s. Log OK, no reboot/adb in 50 s.
- Diagnosis: checkpoint 3 (SPMI/PMIC done) proven — the ClockDxe
  skip worked. Checkpoint 4 (storage/variable) never appeared —
  hang in DiskIo/Partition/Sdcc/UFS/OplusStorage/Fat/Tz/RNG/
  Variable group, exact driver unknown.
- v14: 5 KingSubB magenta markers in that group (1 disk/partition/
  fs, 2 Sdcc, 3 UFS, 4 OplusStorage/Fat, 5 Tz/RNG; then white 4 =
  variable).
- img sha256
  `5d98de62a743c3a33ae7266f80ba32fd9ac431f6cc1877c740eaaa2deea85d52`.
  Package v14 zip sha256
  `7063a0192f5ad7df0ab79e15978650967e474a4a679355b8f3cecc1e356eb99f`.

## Probe v14 result + v15 UFSDxe skip (2026-12-17)
- v14 video: magenta 2, cyan 8, white 3 at the end, black at ~25 s.
- Diagnosis: Sdcc done (magenta 2); magenta 3 never appeared —
  hang in UFSDxe or UFSDxe turned off the display; unknown which.
- v15: UFSDxe APRIORI dispatch skipped (UFS not needed for RAM boot yet).
- img sha256
  `d2fc0548d1bc08108ec2e2143fc91e3adb181ff5d9f535a4f248391ea4c0ea67`.
  Package v15 zip sha256
  `659603540893faf87da7329995686f1049ebef026ca45b4d4f9fa1b1ef80173b`.

## Probe v15 result + v16 OplusStorageDxe skip (2026-12-17)
- v15 video: magenta 3, cyan 8, white 3, black at ~24 s; log OK,
  no reboot/adb in 65 s.
- Diagnosis: magenta 3 passed (UFSDxe skip worked); magenta 4 never
  appeared — hang in OplusStorageDxe or Fat, exact one unknown.
  OplusStorage probably waits on the disabled UFS.
- v16: OplusStorageDxe APRIORI dispatch skipped, Fat kept.
- img sha256
  `41dea8f496b5b2260672676b46b3d7b9be786126530f78691888781558fa1a08`.
  Package v16 zip sha256
  `2ede5bc3b1819df545adae84f69760020d39d67e65723c84164d3afb0fd03326`.

## Probe v16 result + v17 sub-checkpoints C (2026-12-17)
- v16 video: full stripes + 4 white blocks at the bottom, black at
  ~27 s; log OK, no reboot/adb in 60 s.
- Diagnosis: checkpoint 4 (storage/variable done) proven —
  OplusStorageDxe skip worked. Checkpoint 5 (BDS) never appeared —
  hang in the group between checkpoints 4–5, exact driver unknown.
- v17: 5 KingSubC yellow markers in that group (1 DDR/Ocdt/S4Reset,
  2 Phoenix/TLMMEx, 3 FvUtils/PIL/SPSS/GLink, 4 Watchdog/RTC/Print/
  DevicePath/Capsule, 5 Hii/Font; then white 5 = BDS).
- img sha256
  `7925dc485c1d26a42437459961eddbea871bdd4aa5aeddf17404a97b93d8444c`.
  Package v17 zip sha256
  `c27a04a640aa95e8d77b1addaeb41bf46c65b6035c734a62d1082597b1c5a746`.

## Probe v17 result + v18 DDRInfo/Ocdt/S4Reset skip (2026-12-17)
- v17 video frames: full stripes, 5 white blocks on top (early DXE),
  4 white blocks at the bottom (checkpoint 4), no yellow marker at
  all, black at ~38 s; log OK, no reboot/adb in 65 s.
- Diagnosis: hang in one of DDRInfo/Ocdt/OplusS4Reset right after
  checkpoint 4; exact one unknown.
- v18: APRIORI dispatch of those three drivers skipped.
- img sha256
  `860b2ffe7849dfe92699c3d24e5c2d100d802dff23fcefa25e1f908f43b2e5fa`.
  Package v18 zip sha256
  `d342831b3e23916c12b8a05932465e8da32c01db46c0cf6780b40d3f621e9935`.

## Probe v18 result + v19 loader embed (2026-12-17)
- v18 photo: full stripes, 7 white blocks at the bottom, stuck.
  Log OK, no reboot/adb in 125 s.
- Initial diagnosis: white 7 = DXE dispatch end, stuck in BDS with
  no boot entry (corrected later, see v20).
- v19: HackiOS loader.efi embedded in the FV as FREEFORM RAW;
  KingMark7 launches it on ReadyToBoot with a 15 s fallback timer;
  band cyan=launching, green=loader started, magenta=failed.
- img sha256
  `662f99673543fa722a21f42dae4d7a591dd883ed05540eb01cd8b1490486c4a7`.
  Package v19 zip sha256
  `bc6c2e776cb3559b933a3a5ecb350e5f444a17404ffbfe549ac64370fe8606a7`.

## Probe v19 result + v20 synchronous launch (2026-12-17)
- v19 video: full stripes at ~13.2 s, 5 white blocks left, 7 white
  blocks in the right band; unchanged until 39.6 s; no cyan/green/
  magenta band, no loader screen. Log OK, no fastboot/adb to t+110s.
- Corrected diagnosis: white 7 = end of the APRIORI list, not the
  end of all DXE dispatch. KingMark7 registered a ReadyToBoot event
  + 15 s fallback timer (registration failure was silent), but if a
  later non-APRIORI driver hangs or BDS never signals ReadyToBoot,
  neither is serviced — exact cause unknown. v19's 1 s repaint timer
  could also erase the result band (package defect).
- v20: synchronous LaunchLoader from the Mark7 entry, repaint timer
  removed, loader read via FV ReadSection(RAW); band cyan=FV search,
  yellow=loader found/LoadImage, green=StartImage, magenta=failed/
  loader returned. Launcher compatibility check stops if the
  bootloader is locked.
- img sha256
  `20145ada4f5b26a627f5e6897b8f8618503d7ab79b94685d9d86171bf2f07c46`.
  Package v20 zip sha256
  `30fd3111505f3f0f317d9e93d2e37f7dbf098849d44924a047c44c97b024c697`.
- Repo: fork-friendly README/CONTRIBUTING/templates/CI checks and
  easy-use documentation added. Own-code license decision pending.

## Probe v20 result + v21 loader platform fix (2026-12-17)
- v20 video frames: stripes; cyan band ~4.7–10.3 s; magenta ~10.5 s;
  full stripe repaint ~11 s (5 white top, 2 white bottom); green
  band ~12–18.3 s; black from ~18.4 s. No loader text. No yellow in
  sampled frames (brief yellow unknown). The cyan→magenta→repaint→
  green→black sequence explanation is unknown.
- v20 log: hash OK, canoe, unlocked, Booting OKAY; no fastboot/adb
  to t+95s.
- Root cause in code: the loader source board.dts had no
  `loader { fb-base }`, so the infiniti platform was missing from
  loader.efi (platforms.h had only peridot/qemu). Board detection by
  GOP framebuffer failed; the watchdog was never armed either.
- v21: `loader { fb-base = <0xfc800000>; }` in the source board,
  loader rebuilt (infiniti platform verified, loader sha256
  `c56749b694ac739d692dd85fad8600ae80302680ba4e9e0c64a86e9097dfd54d`);
  launch bands held 3 s with white stage blocks (cyan+1, yellow+2,
  green+3, magenta+4/+5); loader-internal top white blocks = last
  stage (1 entry, 2 GOP/platform, 3 watchdog, 4 payload, 5 USB
  start, 6 USB started, 7 USB unavailable, 8 kernel); console
  clear disabled.
- img sha256
  `7fd0eed384d33bfdd8f72d1bca44c81884a932efc06226c5eae2cf38e8e731e1`.
  Package v21 zip sha256
  `bd10d06d0a195e430caae3d5aa4a1c0dbd5a451a65ddd9a8e63b1b406121af8d`.
- GitHub push attempt: 403 Resource not accessible by integration;
  remote main head unchanged
  `2bfc0699d065ae4585ec2b5d24629ad20bf4b819`. No new commit.

## Probe v21 result + v22 payload reservation fix (2026-12-17)
- v21 photo (20:50): green band + 3 at the bottom (StartImage),
  early-DXE 5 white blocks and loader stage 3 (exception hook +
  watchdog) on top; stage 4 never appeared. Log OK, no fastboot/adb
  to t+60s.
- Diagnosis: after stage 3, parse_payload reads PAYLOAD_BASE
  0xF0000000, but PlatformMemoryMapLib had no such region (gap
  0xD7C00000–0xFC800000) — fault. The reference redwood memory map
  has `XNU Payload 0xF0000000 0x04000000 Reserv WRITE_BACK_XN`.
  Our package defect.
- v22: that 64 MB reservation added; loader exception paints the
  top row red (stage 9). Loader sha256
  `30906d47c34df2ab9ad9a5b1fef24fb8aa8defe6ad1a22ac016fc9791398dd63`,
  build exit 0, 137 images verified, img sha256
  `17b27b3de5c7e670b2af73ae2b45bb3228154ee58c736a4beaeca807c94048a1`,
  header v3.
- Package v22 zip sha256
  `99df33877bd145015dbb57ace3e10ffb104972b4552d82a2a10895b2784f7eb3`,
  SHA256SUMS verified after extraction, compatibility check present,
  240 s poll. Whether stage 4/5/6 and xnuloader fastboot appear is
  unknown; no flash/wipe.
- GitHub: the 20 safe English code/docs files were later pushed
  with a fine-grained PAT (description/topics set, read-back
  verified); the account was renamed to `waliur29`, so the repo is
  now `waliur29/oneplus15-ios` (renamed to
  `waliur29/infiniti-darwin` on 2026-12-18).

## Probe v22 result + v23 UsbInitDxe dispatch fix (2026-12-17)
- v22 video (32.7 s, frame-checked): bottom band cyan+1 (~0-3 s),
  yellow+2 (~4-5 s), green+3 (~6-32 s). At ~9 s the loader stage
  row shows 6 white blocks (USB started) plus a thin red exception
  line; unchanged to the end. Log: hash OK, canoe, unlocked yes,
  Booting OKAY; no fastboot/adb on the PC to at least t+115s.
- Diagnosis: payload reservation fix worked (stages 4/5/6 reached),
  but UsbInitDxe was in the FV yet not in the APRIORI dispatch
  list, so it never ran and the USB PHY/controller was never
  initialised: start_ex returned success, no enumeration, fault in
  the USB event loop. Our package defect. Exact faulting call
  (flush_log vs handle_event) is unknown.
- v23: UsbInitDxe dispatched after UsbDeviceDxe (oneplus-salami
  reference order); fault marker is a red line that keeps stage
  blocks visible; log-partition flush skipped in diagnostic
  builds; cyan USB sub-stage blocks (1 loop, 2 handle_event,
  3 connected, 4 command). Loader sha256
  `6754ff8afa2b220954765f21bd63e7feff8a1b8f17c1b141304d7b3142da624f`,
  UEFI build exit 0, 137 images verified, img sha256
  `8de5e89700b0e49ebd25579cd0b45a66b5e789a60aa27fbfa7193d67f5191122`,
  header v3.
- Package v23 zip sha256
  `74d58012a50277ab67cdd0f1994643896ba5b1ab81e5e3a191141d79aa4bec0a`,
  SHA256SUMS verified after extraction, compatibility check
  present, 240 s poll. Whether xnuloader fastboot appears on the
  PC is unknown; no flash/wipe.

## Probe v23 result + v24 connect-controllers fix (2026-12-17)
- v23 photo (23:42, crop-checked): green band+3 (StartImage),
  early-DXE row 5 white blocks, loader stage row 6 white blocks
  (USB started), cyan USB sub-stage 2 blocks (loop entered,
  handle_event returned once), red exception line(s). Cyan 3
  (host connected) never appeared.
- v23 probe-log: hash OK, product canoe, unlocked yes, Booting
  OKAY; no fastboot/adb on the PC to at least t+60s (log ends).
- Diagnosis (code + markers, not yet proven on device):
  UsbfnDwc3Dxe is a driver-binding driver; it starts only on
  ConnectController, which BDS normally performs. KingMark7
  launches the loader synchronously at the end of APRIORI, before
  BDS connects anything, so the DWC3 function driver likely never
  started and handle_event faulted before host-connected. Exact
  faulting call unknown; ClockDxe still skipped (display
  observability) remains a possible factor.
- v24: KingMark7 connects every controller handle before launching
  (white band+7 = connecting); UsbMassStorageDxe + UsbMsdDxe
  dispatched in APRIORI (oneplus-salami order); loader stalls 1 ms
  between USB polls; magenta row = log2 of handle_event returns.
  Loader sha256
  `e857711bb9d40a1787839876b839e295aa7feb357be1968905f43cf911e49795`,
  UEFI build exit 0, 137 images verified, img sha256
  `5e8f3319423cd887ff31a7b6a3ccbab1feda6d346551a5fee1df9ae7e9041c7a`,
  header v3.
- Package v24 zip sha256
  `4b9c346ff1b96d308e1f56d7c7aa754817eed7d0a9ba941cff4d041fa43cb17b`,
  SHA256SUMS verified after extraction, compatibility check
  present, 240 s poll. Whether xnuloader fastboot appears on the
  PC is unknown; no flash/wipe.

## Probe v24 result + v25 USB-only connect fix (2026-12-18)
- v24 photo (23:56, crop-checked): green band+3, early-DXE 5 white
  blocks, loader stage 6, **no cyan USB sub-stage blocks** (v23 had
  cyan 2), no magenta row, red exception line. Log: hash OK, canoe,
  unlocked yes, Booting OKAY; no fastboot/adb to t+165s.
- Diagnosis: v24 regressed. Connecting every controller (and
  dispatching host-side UsbMassStorage/UsbMsd) likely started
  drivers that claim the DWC3 or fault asynchronously right after
  start_ex; exact faulting call unknown. Our package defect.
- Owner explicitly consented (2026-12-18 00:03 Asia/Dhaka) to keep
  building v25 from the same mu_aloha source tree.
- v25: KingMark7 connects only EFI_USBFN_IO / Qcom USB device
  protocol handles; UsbMassStorage/UsbMsd APRIORI dispatch removed;
  loader paints cyan 1 before stage 6, magenta 1=USB protocol
  found, 2=start_ex OK, then log2 handle_event returns. Loader
  sha256 `600afbb415c35e8e64402567232bbfa1052f432dae43cee0178922babee7b891`,
  UEFI build success, 137 images verified, img sha256
  `ac6172d45f5d0d0b8e1e6d49b38feedfc46d752bf956bda885de787657b8017c`,
  header v3.
- Package v25 zip sha256
  `286f596489cfa10b009dad941b15faccf8bfb7e6b7ef67bbd174817e11d5c04e`,
  SHA256SUMS verified after extraction, compatibility check
  present, 240 s poll. Whether xnuloader fastboot appears on the
  PC is unknown; no flash/wipe.

## Probe v25 result + v26 host-USB dispatch removal (2026-12-18)
- v25 photo (00:12, crop-checked): green band+3, early-DXE 5 white
  blocks, loader stage 6, cyan USB sub-stage 2, magenta row 8 (the
  cap: handle_event returned at least 128 times), red exception
  line. Cyan 3 (host connected) never appeared. Log: hash OK,
  canoe, unlocked yes, Booting OKAY; no fastboot/adb to t+80s.
- Compared with v23 (cyan 2, fault) and v24 (cyan row gone,
  regressed): v25 advanced observability — the USB event loop spins
  returning NoEvent, the host never connects, and a fault follows.
  Exact faulting call unknown. Our package defect.
- v26: host-side XhciPciEmulationDxe/XhciDxe/UsbBusDxe/
  UsbMassStorageDxe APRIORI dispatch removed (dual-role DWC3 may be
  claimed by the host stack); KingMark7 connects USB handles
  non-recursively; loader yellow row = last real USB event
  (10 connected, 11 disconnected, none = NoEvent only), Qcom USB
  init event re-signalled every ~5 s while unconnected, magenta
  count row small blocks capped at 16, diagnostic exception handler
  no longer flushes the log partition. Loader sha256
  `d137436ad12b90556e81e62fe3bcc6673a31c9622b0169f861709f1ffa5acc90`,
  UEFI build success, img sha256
  `3ef634674fdecdd9aae7290bbef737efe56d7ed0e643d01195c99266d806beaa`,
  header v3.
- Package v26 zip sha256
  `48fecefc3069df15e838bb2f0e12d3d9dee2977f72bd9c51d537bc6ac4c5f93e`,
  SHA256SUMS verified after extraction, compatibility check
  present, 240 s poll. Whether xnuloader fastboot appears on the
  PC is unknown; no flash/wipe.

## Probe v26 result + v27 ClockDxe dispatch restored (2026-12-18)
- v26 photos (00:21, crop-checked, two photos): green band+3,
  early-DXE 5 white blocks, loader stage 6, cyan USB sub-stage 2,
  magenta small blocks 14 then 16 (the cap: handle_event returned
  at least 32768 times), no yellow event row (NoEvent only), red
  exception line. Cyan 3 (host connected) never appeared.
  Log: hash OK, canoe, unlocked yes, Booting OKAY; no
  fastboot/adb for the full 240 s poll.
- Same place as v25: removing host-side USB dispatch changed
  nothing. Code trace: loader start_ex returns OK and the loop
  spins, but no enumeration; KingMark7 launches synchronously at
  APRIORI end, so non-APRIORI drivers (incl. ClockDxe, in the FV
  only) never dispatch. ClockDxe has been skipped since v13
  (v12 black screen ~28 s, checkpoint 2 unseen; hang vs display
  clock gating never separated), so no clock protocol exists when
  the USB drivers / start_ex run and the DWC3/PHY likely never
  gets clocks/power. The oneplus-salami reference dispatches
  (patched) ClockDxe in the stock position; no patched ClockDxe
  exists for PLK110. Exact faulting call still unknown.
- v27: ClockDxe APRIORI dispatch restored in the stock position;
  loader unchanged (sha256
  `d137436ad12b90556e81e62fe3bcc6673a31c9622b0169f861709f1ffa5acc90`);
  UEFI build success, 137 images verified, img sha256
  `22ae8a43cce681557a72aaba8398badd6e1026cdde2b3a71e7f357986689da5f`,
  header v3. Screen may go black if display clocks are gated;
  the script's 240 s PC poll is the evidence (xnuloader fastboot
  appearing = enumeration works; watchdog reboot = ClockDxe hang).
- Package v27 zip sha256
  `1f4cc7d1ba0414f8f239181cc6ddde9d20bf6f23c279324576f25bbc999589da`,
  SHA256SUMS verified after extraction, compatibility check
  present, 240 s poll. Whether xnuloader fastboot appears on the
  PC is unknown; no flash/wipe.

## Probe v27 result + v28 late ClockDxe dispatch (2026-12-18)
- v27 video (7.5 s, frame-checked): full stripes, early-DXE 5 white
  blocks, cyan sub-stage 8 (Calibration/Vcs done), bottom white 1
  (checkpoint 1), black from ~3.5 s to the end. Checkpoint 2
  (clock done) never appeared; the loader never launched.
- v27 probe-log: hash OK, product canoe, unlocked yes,
  Booting OKAY; no fastboot/adb on the PC to t+55s (log ends
  there, poll incomplete). xnuloader fastboot did not appear.
- Diagnosis: stock-position ClockDxe hangs or gates display
  clocks before anything else runs (same stop as v12); which one
  is unknown, but the loader never starts either way, so no USB
  enumeration. Our package defect.
- v28: ClockDxe APRIORI dispatch moved to the very end, right
  before KingMark7 (after SPMI/PMIC, DisplayDxe, UsbInitDxe).
  Loader unchanged (sha256
  `d137436ad12b90556e81e62fe3bcc6673a31c9622b0169f861709f1ffa5acc90`);
  UEFI build Success, img sha256 `ea526d7d4030828f1d094c4eca8524e4dbe94003f1aff0b67fcc47b0d4d2210b`, header v3.
  Screen may go black after the full marker rows; the 240 s PC
  poll is the evidence. If ClockDxe still hangs, last visible
  markers are the white checkpoint rows, not the v27 cyan-8 stop.

## Probe v28 result + v29 AcpiTable/SecurityStub dispatch (2026-12-18)
- v28 video (17.7 s, frame-checked): full stripes, early-DXE 5
  white blocks, cyan sub-stage 8 at ~6 s, bottom black band +
  white 6 (KingMark6 checkpoint) from ~7 s, screen black from
  ~13.5 s to the end. KingMark7 white+7 and loader launch bands
  never appeared; the loader never launched.
- v28 probe-log: hash OK, product `canoe`, unlocked yes,
  `Booting OKAY`; no fastboot/adb on the PC to t+70s (log ends
  there, poll incomplete). xnuloader fastboot did not appear.
- Comparison: further than v27 (checkpoint 6 vs white 1, black
  ~13.5 s vs ~3.5 s) but regressed versus v26 (green+3, loader
  stage 6, cyan 2, magenta 16 cap, full 240 s poll). The only
  APRIORI change from v26 was late ClockDxe dispatch, so stock
  ClockDxe hangs or gates the display in both positions; which
  one is unknown. Our package defect.
- Depex trace: `UsbConfigDxe` depex = ChipInfo + CmdDb + SMEM +
  PlatformInfo + ACPI SDT protocol (`eb97088e`); `AcpiTableDxe`
  installs ACPI SDT but was only in the FV, never dispatched
  (KingMark7 launches at APRIORI end). `UsbInitDxe` depex = Qcom
  USB config protocol (installed by UsbConfigDxe). So both likely
  never dispatched in v23-v28, explaining stage 6 + NoEvent spin
  with no enumeration. `UsbfnDwc3Dxe` depex also includes the
  Security arch protocol; `SecurityStubDxe` was commented out
  (oneplus-salami dispatches it).
- v29: ClockDxe dispatch skipped again; `AcpiTableDxe` APRIORI
  dispatch added right before `UsbConfigDxe`; `SecurityStubDxe`
  dispatch restored (salami order). Loader unchanged (sha256
  `d137436ad12b90556e81e62fe3bcc6673a31c9622b0169f861709f1ffa5acc90`);
  UEFI build Success, img sha256
  `a5104843bbee56f7da1fcb250b842ecc28f5313656e5bd1d53138aa923f8d148`,
  header v3. FV APRIORI order verified: SecurityStub < AcpiTable
  < UsbConfig < UsbInit < KingMark7; ClockDxe not in APRIORI.
- Package v29 zip sha256
  `e94315f2d128105570c99816e884f29dff69a77d65e3a3449097f8ef6e4194a5`,
  SHA256SUMS verified after extraction, compatibility check
  present, 240 s poll. Whether xnuloader fastboot appears on the
  PC is unknown; no flash/wipe.

## Probe v29 result + v30 SecurityStub skip (2026-12-18)
- v29 video (32.6 s, frame-checked): full stripes, early-DXE 5
  white blocks, bottom band white+7 (connecting USB handles)
  ~13 s, cyan+1 ~16 s, yellow+2 ~19 s, then magenta+4 from ~22 s
  to the end. Green+3 (StartImage) never appeared; each band
  stalls 3 s in KingMark7, so green would have been sampled:
  LoadImage failed and the loader never ran. No loader stage row,
  no cyan 3 host-connected.
- v29 probe-log: hash OK, product `canoe`, unlocked yes,
  `Booting OKAY`; no fastboot/adb on the PC to t+80s (log ends
  there, poll incomplete). xnuloader fastboot did not appear.
- Comparison: regressed versus v26 (green+3, loader stage 6,
  cyan 2, magenta 16 cap, full 240 s poll). The only APRIORI
  changes from v26 were SecurityStubDxe dispatch restored and
  AcpiTableDxe dispatch added before UsbConfigDxe. Which one
  breaks LoadImage is unknown; the exact EFI_STATUS was not
  recorded (magenta+4 covered both LoadImage failure and loader
  return). Our package defect.
- v30: SecurityStubDxe dispatch skipped again (LoadImage worked
  without it in v13-v26); AcpiTableDxe dispatch kept before
  UsbConfigDxe so the UsbConfig/UsbInit depex chain still
  dispatches. KingMark7 now encodes LoadImage errors:
  magenta+6 = EFI_SECURITY_VIOLATION, magenta+7 =
  EFI_ACCESS_DENIED, magenta+8 = other; magenta+4 = loader
  returned after green+3. Loader unchanged (sha256
  `d137436ad12b90556e81e62fe3bcc6673a31c9622b0169f861709f1ffa5acc90`);
  UEFI build Success, img sha256
  `be0d1454f1d700e8a3529624bc8046aeaeb3097ec17b91255297bc36fe86293e`,
  header v3. APRIORI order verified in source: AcpiTable <
  UsbConfig < UsbInit < KingMark7; SecurityStubDxe and ClockDxe
  not dispatched.
- Repository cleanup (owner instruction, every update): old
  probe-v20..probe-v29 doc folders and the stale
  infiniti-ramboot-probe launcher scripts removed from GitHub;
  only the current probe-v30 docs are kept. History stays in
  STATUS.md/CHANGELOG.md.
- Package v30 zip sha256
  `6267279a5978a5ee6937de88e1d5e72a8b50a9eba02a2e3b584c97bf5c137e63`,
  SHA256SUMS verified after extraction, compatibility check
  present, 240 s poll. Whether xnuloader fastboot appears on the
  PC is unknown; no flash/wipe.

## Probe v30 result + v31 allow-all Security arch protocol (2026-12-18)
- v30 video (37.0 s, frame-checked) + clear photo: full stripes,
  early-DXE 5 white blocks, bottom band green+3 (StartImage),
  loader stage 6 (USB started), cyan USB sub-stage 2, magenta
  small blocks 16 (cap: handle_event returned at least 32768
  times), red exception line(s), no yellow event row (NoEvent
  only). Cyan 3 (host connected) never appeared.
- v30 probe-log: hash OK, product `canoe`, unlocked yes,
  `Booting OKAY`; no fastboot/adb on the PC to t+130s (log ends
  there, poll incomplete). xnuloader fastboot did not appear.
- Comparison: recovered from v29 (LoadImage failed) back to the
  v26 position; AcpiTableDxe dispatch neither broke LoadImage
  nor fixed enumeration. Same place as v26.
- Depex trace: `UsbfnDwc3Dxe` depex includes the Security arch
  protocol (`a46423e3-4617-49f1-b9ff-d1bfa9115839`); no dispatched
  driver installed it in v13-v30, so the DWC3 function driver
  likely never dispatched. Stock `SecurityStubDxe` (v29) broke
  LoadImage because its Security2 `Defer3rdPartyImageLoad`
  defers an image loaded from a NULL device path (how KingMark7
  loads the loader). Exact remaining depex blockers unknown.
- v31: KingDiagDxe (third in APRIORI) installs an allow-all
  Security arch protocol (no Security2); KingMark7 paints
  white+8 instead of white+7 while connecting USB handles if
  the protocol is present. Loader unchanged (sha256
  `d137436ad12b90556e81e62fe3bcc6673a31c9622b0169f861709f1ffa5acc90`);
  UEFI build Success, 137 images verified, img sha256
  `7b274b35ae35b3e7270c0cf9dc0a6b7b70fb68f7564d1011ab255c6be5e886eb`, header v3.
- Package v31 zip sha256 `b0495777418fedd40e95600dc85605abc07a7ea244556ca921fb1e58aee3f213`, SHA256SUMS verified after
  extraction, compatibility check present, 240 s poll. Whether
  xnuloader fastboot appears on the PC is unknown; no flash/wipe.

## Probe v31 result + v32 stub Clock protocol (2026-12-18)
- v31 photo (01:29, crop-checked): full stripes, early-DXE 5 white
  blocks, bottom band green+3 (StartImage), loader stage 6 (USB
  started), cyan USB sub-stage 2, magenta small blocks 16 (cap:
  handle_event returned at least 32768 times), red exception
  line(s), no yellow event row (NoEvent only). Cyan 3 (host
  connected) never appeared. The transient white+7/white+8 band is
  overwritten by green+3, so this photo alone does not prove the
  Security arch protocol marker was seen.
- v31 probe-log: hash OK, product `canoe`, unlocked yes,
  `Booting OKAY`; no fastboot/adb on the PC to t+120s (log ends
  there, poll incomplete). xnuloader fastboot did not appear.
- Comparison: identical to v26/v30. Same place; the allow-all
  Security arch protocol neither regressed nor fixed enumeration,
  so that depex was not (the only) blocker.
- Binary/depex trace: `UsbfnDwc3Dxe` depex = 15 protocols (arch
  protocols + PlatformInfo + SMEM + Security); `UsbDeviceDxe`
  depex = SMEM only; `UsbInitDxe` depex = Qcom USB config protocol
  (`e722b03f`) only; `UsbConfigDxe` depex = ChipInfo + CmdDb +
  SMEM + PlatformInfo + ACPI SDT. `UsbConfigDxe.efi` references
  the Clock protocol GUID (`241afae6`) and `e722b03f`;
  `UsbfnDwc3Dxe.efi` and `UsbInitDxe.efi` also reference
  `e722b03f`. Stock ClockDxe hangs or gates the display in both
  APRIORI positions tried (v27/v28) and no patched ClockDxe exists
  for PLK110, so nothing dispatched installs the Clock protocol.
  If UsbConfigDxe's entry fails without it, `e722b03f` never
  appears and UsbInitDxe never dispatches — consistent with
  stage 6 + NoEvent spin in v23-v31. Not yet proven on device.
- v32: KingMark5 (after BdsDxe, before UsbPwrCtrlDxe/
  UsbfnDwc3Dxe/UsbConfigDxe) installs a stub Clock protocol
  (Revision + 63 no-op slots, all EFI_SUCCESS; out-parameters
  untouched). ABL fastboot had USB enumerated before this image
  booted, so DWC3 clocks/power are likely still on. KingMark7
  paints persistent diagnostic rows in the middle stripes before
  connecting: blue = EFI_USBFN_IO handle count, yellow = Qcom USB
  device protocol handle count, white 1/0 = `e722b03f` present,
  green 1/0 = Clock protocol present (cap 16). Loader unchanged
  (sha256
  `d137436ad12b90556e81e62fe3bcc6673a31c9622b0169f861709f1ffa5acc90`).
- v32 build Success, 137 images verified, img sha256
  `63692ed288dac209bdbb763b4f1422241a4f68ebefa420f03f396c98b5f6e1c8`, header v3.
- Package v32 zip sha256
  `5b87c30cef8f74160b268d47f124cb24a1a971e5845a8f28215102d932056e99`,
  SHA256SUMS verified after extraction, compatibility check
  present, 240 s poll. Whether xnuloader fastboot appears on the
  PC is unknown; no flash/wipe.

## Probe v32 result + v33 stub moved to KingMark6 (2026-12-18)
- v32 video (11.2 s, frame-checked): full stripes, early-DXE 5
  white blocks; bottom band white 2 at ~7.5 s, then white 5
  (KingMark5 checkpoint) from ~8.5 s, unchanged to the end of
  the video. KingMark6/7, the middle diagnostic rows and the
  loader launch bands never appeared; the loader never ran.
  (No black screen is visible inside the video itself.)
- v32 probe-log: hash OK, product `canoe`, unlocked yes,
  `Booting OKAY`; no fastboot/adb on the PC to t+90s (log ends
  there, poll incomplete). xnuloader fastboot did not appear.
- Comparison: regressed versus v31 (green+3, loader stage 6,
  cyan 2, magenta 16 cap, no fastboot to t+120s). The only v32
  change was the stub no-op Clock protocol installed at
  KingMark5, before SPIDxe/HSUartDxe/PmicGlink/UsbPwrCtrl/
  OplusSecurity/UsbfnDwc3/AcpiTable/UsbConfig/Buttons/
  DisplayDxe. Binary check: SPIDxe, HSUartDxe and DisplayDxe
  also reference the Clock protocol GUID (`241afae6`) and
  previously took the LocateProtocol-failed path; a stub
  returning EFI_SUCCESS with untouched out-parameters can hang
  the first consumer. Exact hanging driver unknown. Our
  package defect.
- v33: stub Clock protocol installs at KingMark6 (after
  DisplayDxe/SimpleFbDxe); UsbConfigDxe dispatch moves to right
  after KingMark6 so only the USB config chain sees the stub;
  CPRDxe dispatch skipped (its binary also references the Clock
  protocol, not needed for RAM boot); new orange KingSubD
  sub-checkpoints between KingMark5 and KingMark6 (1 SPI/HSUart/
  PmicGlink, 2 UsbPwrCtrl/OplusSecurity/UsbfnDwc3, 3 AcpiTable/
  Buttons/Display/SimpleFb). Loader unchanged (sha256
  `d137436ad12b90556e81e62fe3bcc6673a31c9622b0169f861709f1ffa5acc90`);
  UEFI build Success, 140 images verified, img sha256
  `c172019d4dc85df7b33f42030e69c8a9c5b13244cfdc60eea359aa342c27ef05`,
  header v3.
- Package v33 zip sha256
  `4e067f4a66962470cda9cbe455fdd3c42039a406bb76a486c48c3b122f77aeef`,
  SHA256SUMS verified after extraction, compatibility check
  present, 240 s poll. Whether xnuloader fastboot appears on the
  PC is unknown; no flash/wipe.

## Probe v33 result + v34 kernel payload (2026-12-18)
- v33 photo (01:53, crop-checked): full stripes, early-DXE 5 white
  blocks, bottom band green+3 (StartImage), loader stage 6 (USB
  started), cyan USB sub-stage **3** (host connected), magenta
  small blocks 15, yellow small blocks **10** (connected event),
  red exception line(s). Middle diagnostic rows: yellow 1 (Qcom
  USB device handle), white 1 (USB config protocol present),
  green 1 (Clock protocol present); no blue EFI_USBFN_IO blocks
  visible.
- v33 probe-log: hash OK, product `canoe`, unlocked yes,
  `Booting OKAY`; **xnuloader fastboot appeared on the PC at
  t+35s and stayed to at least t+110s** (log ends there, poll
  incomplete). USB enumeration is proven on device.
- Comparison: breakthrough versus v31 (cyan 2, magenta 16 cap,
  NoEvent only, no fastboot to t+120s). Moving the stub Clock
  protocol to KingMark6 and dispatching UsbConfigDxe right after
  it let the USB config chain dispatch and enumerate.
- v34: same proven v33 UEFI/loader image; script now waits for
  xnuloader (120 s), reads getvar product/result, saves the
  loader log, stages a kernel-only XNUP payload (Darwin kernel
  20,612,320 bytes, sha256
  `ac5211cc8a091bbb3e54a917a75cb71a819fd44252b4f27650af124957504db7`,
  cmdline `cpus=1 launchd_unsecure_cache=1 epoch=...`, usb=1;
  no ramdisk/system image yet), runs `oem run`, and captures
  `oem log`/`get_staged log.txt` every 15 s for 5 minutes.
  Any failed step stops before `oem run`. RAM-only.
- Whether the kernel starts on SM8850, what the log/screen show,
  and whether userspace follows are unknown; no flash/wipe.

## Probe v34 result + v35 bootargs (2026-12-18)
- v34 photo crop-checked: green+3, loader stage 6, cyan
  sub-stage 4 (first command), magenta 16 (cap), yellow 3
  (transfer event).
- v34 probe-log: hash OK, canoe, unlocked yes, Booting OKAY;
  xnuloader at t+35s, kernel payload staged, `oem run` OKAY.
- v34 log.txt: XNULOADER loaded the kernel and jumped; kernel
  returned with early panic "Invalid kernel stack pointer"
  (ESR 0x96000010, FAR 0xfffffff1ff400030). Message buffer
  reached processor 0 init. No userspace/launchd/Home Screen.
  Log capture identical (2351 bytes) all 20 times.
- Board check without any source build: soc.dtsi GIC values
  match the phone DTB exactly (dist 0x17000000, redist
  0x17080000, size 0x200000, stride 0x40000), so the peridot
  redistributor-size defect is not present. DTB CPUs:
  cpu@0..500 (6 cores) + cpu@10000/10100 (2 prime cores).
  v34 cmdline was `cpus=1` with no bootcpu; loader listed
  core 0 only.
- v35: same proven v33 image and same kernel binary; only
  bootargs change to `cpus=8 bootcpu=7` (proven peridot/
  sunfish path). Package zip sha256
  `bdb1483b6542ff576804732a7f8d36c530aed5e2c612303e723868330075391a`,
  SHA256SUMS verified after extraction, compatibility check,
  RAM-only. Whether the panic clears is unknown; no flash/wipe.

## Probe v35 result + v36 bootargs (2026-12-18)
- v35 photo crop-checked: green+3, loader stage 6, cyan
  sub-stage 4, magenta 16 (cap), yellow 3 — same markers
  as v34.
- v35 probe-log: hash OK, canoe, unlocked yes, Booting
  OKAY; xnuloader at t+35s, payload staged, `oem run`
  OKAY; log capture identical (1119 bytes) all 20 times.
- v35 log.txt: kernel loaded, cmdline `cpus=8 bootcpu=7`,
  then "core 7 did not start: PSCI error 2" (firmware
  answered -2). The kernel never ran; no userspace.
- Comparison: regressed versus v34 (kernel entry + early
  panic), but diagnostic. Cause: DTB prime cores are
  cpu@10000/10100, so core 7's MPIDR is 0x10100, while
  soc.dtsi `core-shift = <8>` makes the loader compute
  0x700 — invalid MPIDR, PSCI INVALID_PARAMETERS. Our
  board-config defect. Fixing the prime-core mapping
  needs a loader/board rebuild (explicit MPIDR list);
  kernel source build remains blocked, so v36 stays at
  bootargs level.
- v36: same proven v33 image and same kernel binary; only
  bootargs change to `cpus=6 bootcpu=5` (core 5 MPIDR
  0x500 is valid under the loader mapping). Whether the
  v34 stack-pointer panic clears on core 5 is unknown;
  no flash/wipe.

## Probe v36 result + v37 bootargs (2026-12-18)
- v36 photo crop-checked: green+3, loader stage 6, cyan
  sub-stage 4, magenta 16 (cap), yellow 3 — same markers
  as v34/v35.
- v36 probe-log: hash OK, canoe, unlocked yes, Booting
  OKAY; xnuloader at t+35s, payload staged, `oem run`
  OKAY; log capture identical (1119 bytes) all 20 times.
- v36 log.txt: kernel loaded, cmdline `cpus=6 bootcpu=5`,
  then "core 5 did not start: PSCI error 2". The kernel
  never ran; no userspace.
- Comparison: same place as v35 (kernel never started),
  regressed versus v34 (kernel entry + early panic). New
  evidence: secondary-core PSCI start fails for core 5 as
  well as core 7, so it is not only the prime-core MPIDR
  mapping — the loader's PSCI CPU_ON path fails generally
  on this firmware (exact cause unknown).
- v37: same proven v33 image and same kernel binary; only
  bootargs change to `cpus=6 bootcpu=0` (kernel on the
  already-running core 0, avoiding loader PSCI secondary
  start, with cpus=6 topology instead of v34's cpus=1).
  Package zip sha256
  `60d82046d3295e6277b56ea57af178be742408e15f01300122663bd22f6800a9`,
  SHA256SUMS verified after extraction, compatibility
  check, RAM-only. Whether the kernel enters and clears
  the v34 panic is unknown; no flash/wipe.

## Probe v37 result + v38 platform diagnostic (2026-12-18)
- v37 photo: green+3, loader stage 6, cyan sub-stage 4,
  magenta 16 (cap), yellow 3 — same markers as v34-v36.
- v37 probe-log: hash OK, canoe, unlocked yes, Booting
  OKAY; xnuloader at t+35s, payload staged, `oem run`
  OKAY; log capture identical (2361 bytes) all 20 times.
- v37 log.txt: kernel loaded and entered on core 0
  (cmdline `cpus=6 bootcpu=0`, loader listed core 0 only),
  then early panic "Invalid kernel stack pointer"
  (ESR 0x96000010, FAR base+0x30), same as v34. No
  userspace/launchd/Home Screen.
- Comparison: recovered from v35/v36 (kernel never
  started) back to the v34 position (kernel entry + early
  panic). bootcpu=0 works; the panic is not a core-choice
  problem.
- Root cause found by disassembling the faulting PC in
  the shipped kernel: it is the PL011 UART init
  (UARTCR +0x30 writes 0x300, UARTLCR_H +0x2c = 0x70,
  UARTCR = 0x301; neighbouring functions are PL011
  transmit-ready/data). Panic x1=0x09000000 is the
  qemu-virt profile's PL011 phys address, and the
  cmdline carried `serial=3` (only added when the
  selected profile has a UART; infiniti has none). The
  loader selects its board profile by matching the GOP
  framebuffer base against board fb-base (infiniti
  0xfc800000); apparently no match on this phone, so it
  fell back to qemu-virt (io 0x08000000, GIC
  0x08000000/0x080a0000, UART 0x09000000) — wrong
  GIC/UART/io window for SM8850. Our board-config
  defect. The real GOP framebuffer base is unknown
  (loader-log.txt was not sent with v37).
- v38: same proven v33 image, same kernel, same
  bootargs; short diagnostic script that reads the
  loader log after xnuloader appears, copies the
  `display ... at ...` and `platform ...` lines into
  probe-log.txt, and stops before `oem run` unless the
  platform is infiniti (then it continues like v37).
  Package zip sha256
  `8dc654f73c92f5028f8822643ed1752d4ec881ed83d04f7a4dc6c6ac32b53ead`,
  SHA256SUMS verified after extraction, img header v3,
  compatibility check, RAM-only. Whether the GOP base
  differs from 0xfc800000 is unknown until the log
  arrives; no flash/wipe.

## Probe v38 result + v39 loader GOP fallback fix (2026-12-18)
- v38 probe-log: hash OK, product `canoe`, unlocked yes,
  `Booting OKAY`; xnuloader at t+35s, script stopped before
  `oem run` as designed (platform not infiniti).
- v38 loader-log.txt: banner, `platform qemu-virt`, no payload,
  USB started — and **no `display ... at ...` line at all**.
  In loader.c that line prints only when a GOP protocol with a
  mode/info/fb_base is found, so the GOP protocol itself is
  missing at loader start: this UEFI launches the loader
  synchronously from APRIORI (KingMark7), before BDS connects
  controllers. It is not a framebuffer-base mismatch; the
  splash framebuffer 0xfc800000, 1272x2772 is proven on screen
  (DTB cont_splash_region, stripe markers since v5).
- Comparison: v38 diagnostic did its job (kernel not run, no
  wasted panic run) and pinpointed the cause. Our packaging
  defect: profile selection depended on a GOP that this launch
  path never provides.
- v39: loader rebuilt (KING_DIAG build, reproducible — unmodified
  rebuild matched the v38 loader hash exactly before the edit).
  When no GOP is found, the loader now uses the splash
  framebuffer, logs `display: no GOP; using splash framebuffer`
  and `display 1272 x 2772 at fc800000`, and selects the board
  whose fb-base matches (infiniti) instead of qemu-virt; the
  kernel also gets the real video base in boot_args (was 0).
  New loader.efi sha256
  `7022b59105899e17551334465725fc56c9975fe2716fe695bddb53cbe9962488`,
  embedded as KingLoader.efi in a rebuilt oneplus-plk110 UEFI
  image (build exit 0, header v3, img sha256
  `7298b8d3ebf8c3d4b68e9c4865d82acdee1ef9777f3df4927fcb9d4f137a15b3`;
  embedded RAW section hash matches the new loader exactly).
  Same kernel, same bootargs `cpus=6 bootcpu=0`. Script still
  stops before `oem run` unless platform is infiniti.
- Package `infiniti-ramboot-probe-v39-PRIVATE.zip` sha256
  `2b477013c123bd0cc678600cb326217393ac737bb2179a443fd56079701bc0c5`,
  9.4 MB, SHA256SUMS verified after extraction, compatibility
  check (product/unlocked), RAM-only. Whether platform becomes
  infiniti on device and the kernel boots past the PL011 panic
  is unknown; no flash/wipe.

## Probe v39 result + v40 explicit prime-core MPIDRs (2026-12-18)
- v39 photo: green+3, loader stage 6, cyan sub-stage 4, magenta 16
  (cap), yellow 3 — same markers as v34-v38.
- v39 probe-log: hash OK, product `canoe`, unlocked yes, `Booting
  OKAY`; xnuloader at t+35s; loader lines `display: no GOP; using
  splash framebuffer`, `display 1272 x 2772 at fc800000`,
  `platform infiniti` — **infiniti profile proven on device**.
  Payload staged, `oem run` OKAY; log capture identical
  (34675 bytes) all 20 times. loader-log.txt itself was not sent.
- v39 log.txt: cores listed `0 100 200 300 400 500`, cmdline
  `cpus=6 bootcpu=0`, kernel entered, screen init at FC800000
  1272x2772, GICv3 distributor/redistributor mapped, VM bootstrap,
  scheduler, IOKit, processor 0-5 init, cpu 1 online via PSCI —
  **PL011 panic cleared**. Then panic cpu 0
  `[recount_track_cpu_kind]: element modified after free`;
  DebuggerXCallEnter failed for cpu 2-5 (not started yet).
  No userspace/launchd/Home Screen.
- Comparison: big advance over v34/v37 (early PL011 panic before
  scheduler). Cause: `cpus=6` takes only the small cores
  (small-cores=0x3f); peridot proved this exact panic when the
  kernel gets only the small kind (`cpus=1` E-core) and that
  `cpus=8 bootcpu=7` (big core) clears it. Here the big cores are
  the prime pair cpu@10000/10100, unreachable while the loader's
  core-shift mapping computed invalid MPIDRs 0x600/0x700
  (v35 PSCI error 2).
- v40: loader rebuilt with explicit core MPIDRs. Generic change:
  platform struct gains `core_mpidr[8]`, boards.py emits it from
  soc.dtsi `core-mpidrs`, run.c maps core number <-> MPIDR through
  it (bootcpu parse, cpu list, small-core check). infiniti lists
  `0x0 0x100 0x200 0x300 0x400 0x500 0x10000 0x10100` (DTB
  cpu@ nodes). Unmodified rebuild first matched the v39 loader
  hash exactly (reproducible); new loader.efi sha256
  `7acdf12c149ec58974774bb5fe60e6eaf676341078c11951b56b39a1d6dace0d`
  (106496 bytes), embedded as KingLoader.efi in a rebuilt
  oneplus-plk110 UEFI image (build success, header v3, img
  sha256 `418d1c14eeb9e9e1d2a35daa92053ae11e363fadcbb4dd66ad82bc99190eeced`).
  Same kernel, bootargs `cpus=8 bootcpu=7`. Script still stops
  before `oem run` unless platform is infiniti.
- Package `infiniti-ramboot-probe-v40-PRIVATE.zip`, RAM-only,
  compatibility check (product/unlocked). Whether the prime core
  starts and the kernel passes recount_track_cpu_kind toward
  userspace is unknown; no flash/wipe.

## Probe v40 result + v41 ramdisk root (2026-12-18)
- v40 photo: green+3, loader stage 6, cyan sub-stage 4, magenta 16
  (cap), yellow 3 — same markers as v34-v39.
- v40 probe-log: hash OK, canoe, unlocked yes, Booting OKAY;
  xnuloader t+35s, platform infiniti, payload staged, oem run OKAY;
  log capture 1725 bytes then 57178 bytes, identical after.
- v40 log.txt: cores `10100 10000 500 400 300 200 100`, kernel on
  prime core 10100, PSCI CPU_ON for cpu 1-6, "all 7 processors are
  running", scheduler/IOKit — **recount_track_cpu_kind panic
  cleared**. Then panic `Failed to mount root device
  @IOKitBSDInit.cpp:956`: no ramdisk/root image was staged.
  No userspace/launchd/Home Screen.
- Comparison: big advance over v39 (recount panic). Remaining
  blocker is simply the missing root filesystem.
- v41: same proven v40 image/kernel/bootargs; script stages
  dsuboot.apfs resident via `oem ramdisk` (root md0, CRC check)
  and adds hakios-small.apfs as payload ramdisk (md1), mirroring
  the proven peridot RAM-boot route minus the 4.6 GB system image.
  dsuboot/hakios images are the existing peridot-built ones (stage0
  is generic; per-device firmware inside is peridot's — whether
  stage0/launchd starts on SM8850 is unknown). Script still stops
  before oem run unless platform is infiniti; any failed stage
  stops before oem run. RAM-only, compatibility check.

## Probe v41 result + v42 system-image resident route (2026-12-18)
- v41 probe-log: hash OK, canoe, unlocked yes, Booting OKAY;
  xnuloader t+35s, platform infiniti, dsuboot resident (CRC),
  payload 40.8 MB staged, `oem run` OKAY; log capture identical
  (46524 bytes) all 20 times, xnuloader present throughout.
  No photo/loader-log sent.
- v41 log.txt: cores `10100 10000 500 400 300 200 100`, all
  7 processors running, scheduler/IOKit, md0/md1 added,
  BSD root md0 mounted (APFS volume "hakios", 255 files),
  `bsd_init` done, `load_init_program` attempted
  launchd.development then /sbin/launchd — but stage0dsu
  cannot mount `/dev/ufs_dsu` on /flash (No such file or
  directory), launchd exited, kernel shut down (syncing
  disks, CPU halted) ~5.25s after launchd attempt.
  **Root-mount panic cleared; no userspace/Home Screen.**
- Cause: v41 staged dsuboot (stage0 for the darwin-partition
  route) as root without any system volume. The proven
  peridot RAM-boot route is resident system image (root md0)
  + hakios-small payload ramdisk (md1); system /sbin/launchd
  is stage0, mounts md1 at /hakios and runs /hakios/sbin/init.
- v42: same proven v40/v41 image/kernel/bootargs; script
  stages the fixed system image (4639444992 bytes, sha256
  `5d58a5b8a1e65fa4d79f894f015f63b97a423ad88f2a36c165d2f6de3b55f917`,
  chunk-concat hash verified) resident in 9x512MiB chunks via
  `oem ramdisk` + `append` with CRC check, payload kernel +
  hakios-small (md1). Compatibility check (product/unlocked),
  platform-infiniti guard before `oem run`, any failed stage
  stops before `oem run`. New: after log capture the script
  auto-runs `fastboot reboot bootloader` if xnuloader is
  present and logs output/exit/devices. RAM-only, no
  flash/wipe. Whether stage0/init/launchd starts on SM8850
  with this system image is unknown; resident-area size on
  this phone is also unproven for a 4.64 GB image.
- Package `infiniti-ramboot-probe-v42-PRIVATE.zip`
  (4543567967 bytes) sha256
  `f5ba15b857a185be1692a673f9abc557b7e8b98d6f96ec187421541ce84801b0`;
  SHA256SUMS generated for all package files, img header v3,
  zip listing verified (24 entries).

## Probe v42 result + v43 display/diagnostic bootargs (2026-12-18)
- v42 photo: **Apple logo** on the OnePlus 15 screen, stuck there.
- v42 probe-log: hash OK, canoe, unlocked yes, Booting OKAY;
  xnuloader t+35s, platform infiniti, 9 system chunks staged,
  CRC OK, payload staged, `oem run` OKAY; log capture grew
  131163 -> 635512 bytes over 20 captures, xnuloader present
  throughout. Auto-reboot: `reboot bootloader` output OKAY,
  exit 0, devices after = [] — but the phone stayed on the
  Apple logo (owner report + photo). The command was ACKed
  and xnuloader disappeared, yet no reset to bootloader
  happened while kernel/userspace was running; exact loader
  reason unknown. Owner cancelled auto reboot.
- v42 log.txt: all 7 processors running, init process 1,
  launchd/backboardd/SpringBoard ran, backboardd created
  828x1792 BGRA surfaces, MiniIOMobileFramebuffer opened;
  **no swap/present/flip/vsync lines** (frame not presented,
  same class as peridot fix10), passd crash-looped
  (13 crashes, signal 5, FinanceKit/CoreData), no panic,
  no Home Screen/lock screen UI.
- Comparison: big advance over v41 (kernel halted, no
  userspace) — userspace and SpringBoard proven, logo proven.
- v43: same proven image/kernel/system chunks/hakios-small;
  bootargs add peridot fix11 display/diagnostic set
  (backlight=2 bl_backend=soft bl_level=1000 bl_trace=1
  metal=0 gpu=0 gl=0 caenv double-buffering/backdrop/filter
  swaplog=1 waitstack=1 waitstack=sb bigstack=1
  sb_layers=45; identity/ufs peridot args not carried over),
  log capture extended to 40x15s (10 minutes), **no auto
  reboot** (owner instruction). Compatibility check
  (product/unlocked), platform-infiniti guard, RAM-only.
  Whether a frame is presented / lock screen appears is
  unknown; no flash/wipe.
- Package `infiniti-ramboot-probe-v43-PRIVATE.zip` (4684771191 bytes) sha256 `2ed7bf1b01901f4fc4c215b245712d172ffb5ead2ddfc194aee3cf3714afbed7`; SHA256SUMS for all package files, zip listing verified (20 entries).

- v43 small patch: owner asked not to re-download the
  4.68 GB package when only script/bootargs changed.
  `infiniti-ramboot-probe-v43-patch-PRIVATE.zip` (8928 bytes)
  sha256 `50b413561d40a465e5829abb872307cb81a76cf74304245b0a2a8b3896e14e83`
  contains only `0-apply-patch.cmd`, `apply-patch.ps1`,
  Bengali instructions and `patch/{bootargs.txt,probe.ps1,
  SHA256SUMS.txt}` (byte-identical to the full v43 files).
  Extracted inside the v42 folder, the apply script
  hash-verifies every pre-existing file the test depends on
  (1-probe.cmd, board files, hakios-small, kernel,
  loader.efi, probe-loader.img, system-0..8.chunk) plus
  that bootargs/probe/SHA256SUMS are the v42 or v43
  versions, refuses to replace anything on any mismatch,
  then replaces only those three files, renames stale v42
  README/CHANGELOG to `.v42-old`, and re-verifies the full
  v43 SHA256SUMS. Verified locally: all 17 unchanged-file
  hashes match the v42 folder, patch files match v43,
  zip listing/extract checked (6 files). It cannot run
  without the complete v42 folder. No auto reboot.

## Probe v43 result + v44 ca_vbl patch (2026-12-18)
- v43 photo: Apple logo again, visibly dimmer than v42
  (owner report).
- v43 probe-log: hash OK, canoe, unlocked yes, Booting
  OKAY; xnuloader t+35s, platform infiniti, 9 chunks + CRC
  OK, payload staged, `oem run` OKAY. Log capture reached
  28/40 (744256 bytes) in the sent probe-log and has no
  completion line, so the script did not finish its
  10-minute capture before the logs were sent (owner
  counted 27 captures; the file shows 28 capture lines).
  No script error is recorded; xnuloader was present at
  every capture.
- v43 log.txt: launchd/backboardd/SpringBoard ran;
  swaplog armed in backboardd and SpringBoard (wrapper
  addresses logged) but **no swap/present/flip/vsync
  calls followed**; sb_layers dump was scheduled at
  45 s/90 s on the main queue but no dump lines appear;
  SpringBoard main thread was sampled busy in every
  waitstack summary (same stack), backboardd surface
  828x1792. Soft backlight took effect
  (`backlight: board unknown, backend soft, level 1000`)
  but auto brightness settled at 0.5 (slider shown 500),
  matching the dimmer logo. No panic, no Home Screen.
- Comparison: same place as v42 (Apple logo, frame not
  presented); diagnostics now prove swap is never called
  and the layers dump never fires.
- v44 small patch (owner request, no 4.68 GB re-download):
  bootargs add `ca_vbl=1` and
  `caenv=CA_LOG_TRIPLE_BUFFERING=1` (CA frame clock, the
  peridot fix8/fix9 args v43 omitted) and drop
  `backlight=2 bl_backend=soft bl_level=1000` so panel
  brightness returns to the v42 level; diagnostics kept.
  Log capture shortened to 20x15s (5 minutes) with an
  explicit `20/20 captures complete` line. Apply script
  hash-verifies every pre-existing file including the
  9 system chunks and refuses on any mismatch; no auto
  reboot. Package
  `infiniti-ramboot-probe-v44-patch-PRIVATE.zip`
  (8178 bytes) sha256
  `cdb005a684436aa4f8bc811ccf878e29286e99bbc18ec22499c1c867e4aa17b6`.
  Whether ca_vbl makes CA present a frame is unknown;
  no flash/wipe.

## Probe v44 result + v45 combined patch (2026-12-18)
- v44 on device: bright Apple logo stuck (owner report);
  probe-log capture complete 20/20 (log 400754 bytes).
  Note: the sent probe-log also contains interleaved
  v43 capture lines 35-40/40, i.e. the old v43 script
  window was still writing while v44 ran.
- v44 log.txt: cmdline carries `ca_vbl=1` and hakios
  confirms it took effect; swaplog armed in backboardd
  and SpringBoard but **no swap/present/flip/vsync calls
  followed**; sb_layers dump scheduled, never fired;
  SpringBoard main thread same stack in every waitstack
  summary (mach_msg idle per peridot symbolication),
  backboardd surface 828x1792; kernel backlight
  `backend none`, CoreBrightness left alone in both
  backboardd and SpringBoard; passd/bluetoothd
  crash-loop; no panic, no Home Screen/lock screen.
- Comparison: same place as v42/v43 (Apple logo, frame
  not presented); brightness back to v42 level.
- v45 small patch (owner request, no big re-download):
  bootargs combine `ca_vbl=1` with soft backlight
  (`backlight=2 bl_backend=soft bl_level=1000`) — never
  tested together before; diagnostics kept, 20x15s
  capture, no auto reboot. Apply script hash-verifies
  every pre-existing file including the 9 system chunks
  and refuses on any mismatch. Package
  `infiniti-ramboot-probe-v45-patch-PRIVATE.zip`
  (8237 bytes) sha256
  `0a3ad5974dd2b8116ae23882da8a237b840693453d8fda1a13cfda4102cfbf74`.
  Whether the combination makes CA present a frame is
  unknown; no flash/wipe.

## Probe v45 result + v46 489-job image patch (2026-12-18)
- v45 on device: dim Apple logo stuck (owner report);
  probe-log capture complete 20/20 (log 545608 bytes).
  Note: probe-log header description line still said v44
  (stale script text, our defect; cmdline proves v45 ran).
- v45 log.txt: cmdline carries ca_vbl=1 + soft backlight;
  swaplog armed in backboardd/SpringBoard, no
  swap/present/flip/vsync calls, sb_layers never fired.
  **Regression:** SpringBoard SIGBUS crash-looped —
  16 crashes, same pc, signal 10 x176 across daemons.
  v42/v43/v44 logs have zero SpringBoard crashes, so the
  ca_vbl + soft-backlight combination (only change from
  v44) triggered it; exact mechanism unknown. This is
  the peridot fix5 pattern (512-job image, SpringBoard
  16 SIGBUS crashes) that fix6/fix7 cured by removing
  23 more jobs (489 total).
- Comparison: regressed versus v44 (bright logo, stable
  SpringBoard, no present).
- v46 small patch (owner request, no big re-download):
  soft-backlight args removed (bright v44 bootargs set,
  ca_vbl kept) and hakios-small.apfs replaced with the
  489-job fix10 image (sha256
  `d38d8c5b910c3df9c193873f109a69b37dfb28fd685a0bf0303a0b0fef8d2207`;
  swaplog/bigstack kept, sb_layers diagnostic not in
  this image). Apply script hash-verifies every
  pre-existing file including the 9 system chunks and
  refuses on any mismatch; no auto reboot. Package
  `infiniti-ramboot-probe-v46-patch-PRIVATE.zip`
  (6258721 bytes) sha256
  `79f565f3cef9ce4e62902a0fefb87b8ec9daa96539346df6343c19baef1cb4cd`.
  Whether SpringBoard stays alive and a frame is
  presented is unknown; no flash/wipe.

## Frame-present root-cause review (2026-12-18, no v47 patch)
- v42-v46 all stop at the Apple logo: same place on screen,
  v45 regressed (SpringBoard SIGBUS loop), v46 result pending
  log. No v47 patch was made: no real change was identified,
  and rotating bootargs again would waste a run.
- Proven from v42-v45 logs: launchd/backboardd/SpringBoard run,
  backboardd creates two 828x1792 surfaces (iPhone12,1 profile
  size, scaled by the driver to the 1272x2772 panel), swaplog
  is armed in both processes, yet no swap/present call is ever
  made; vsync notification type 5 is never requested (only
  types 7 and 9); the sb_layers dump scheduled at 45/90 s
  never fires; SpringBoard/backboardd main threads sit in the
  same mach_msg idle stacks. The frame commit is never issued
  upstream of the display driver, so panel size, backlight and
  ca_vbl combinations cannot fix it (all were tested).
- Both hakios-small images were tested: 512-job fix11 (v42-v44
  stable, no frame) and 489-job fix10 (v46, pending log), so
  the 23 removed jobs are not the blocker on this device.
- Kernel log: "board: not one of the 4 this kernel knows" for
  infiniti, so no phone device (display-scan/vsync source,
  GPU, touch) is driven; peridot is a known board and shows
  the same logo, so this is a contributing gap, not the sole
  cause. metal=0/gpu=0: no Metal/GPU path exists yet.
- Next real work, in order: symbolicate the SpringBoard main
  stack from the v44 log to name what it waits for; rebuild
  the inject diagnostic so the layers dump does not depend on
  the blocked main queue; add infiniti to the kernel board
  table with display-scan so a real vsync source exists.
  Only then is a v47 test justified.

## Probe v46 result (2026-12-18, log verified)
- v46 on device: white Apple logo stuck (owner report);
  probe-log capture complete 20/20, log 519461 bytes,
  xnuloader present throughout, platform infiniti.
- **SpringBoard crash loop cured:** zero signal 10 in the
  whole log (v45 had signal 10 x176, SpringBoard 16
  crashes). Only widget SIGKILL/SIGTERM from runningboardd.
  The 489-job fix10 image + bright bootargs restored the
  stable v44 state.
- Frame still not presented: backboardd created the same
  two 828x1792 surfaces, no swap/present/flip/vsync call
  followed, no Home Screen/lock screen. Same place on
  screen as v42-v44; v45 regression undone, no advance.
- Kernel still reports "board: not one of the 4 this
  kernel knows" for infiniti. The generated board table
  (xnu bsd/dev/board/board_table.h, from board.dts/
  soc.dtsi via tools/boards.py) has peridot, qemu-virt,
  redmi-note-10-je and sunfish only; sunfish alone has
  HAKIOS_HAS_DISPLAY_SCAN with MDSS intf/pingpong/
  scanout_pipe/ctl0 addresses. Adding infiniti needs its
  SM8850 MDSS display addresses from the DTB plus a kernel
  rebuild — not yet done, so no v47 patch: no real change
  to test. Next: extract MDSS addresses, add the infiniti
  board row with display-scan, rebuild kernel, then v47.

## Probe v47 kernel rebuild + panel autorefresh (2026-12-18)
- MDSS addresses from the phone DTB: MDSS base 0x9800000
  (qcom,mdss_mdp@9800000), DSI ctrl0 0x9ac0000, intf
  0x998f000 (mdp_intf_base = base + sde-intf-off[1]
  0x18f000), pingpong 0x9909000 (base + sde-pp-off[0]
  0x109000, entries 0x8000 apart), scanout pipe
  0x98c0000 (sspp-off[0]), ctl0 0x9820000 (ctl-off[0]).
  dispcc 0x9ba2000 (qcom,canoe-dispcc). Clock offsets
  (gcc-disp-ahb, dispcc gdscr/ahb) are not in the DTB and
  no canoe clock driver is public yet, so the
  display-scan feature is not listed; nothing invented.
- Code: infiniti soc.dtsi display { pingpong,
  pingpong-stride, scanout-pipe, ctl0 }; boards.py,
  board.h and cmdpanel.c take the pingpong stride from
  board data (default 0x800). boards.py check ok, gen
  writes the infiniti row.
- Kernel rebuilt (exit 0, 20612288 bytes, sha256
  76662aff99e8037534d53d464b8622d29778697184f744187f103bb12708bb3d;
  strings prove infiniti row + cmdpanel). Note: this
  tree has no sunfish package, so the new kernel knows
  infiniti/peridot/qemu-virt/redmi-note-10-je.
- v47 small patch (v46 folder, hash-verified apply, no
  auto reboot): new kernel + board/soc.dtsi + bootargs
  panel_autorefresh=1 (AD296 is a command-mode panel:
  frames are sent at tear-effect pulses only with
  autorefresh on). Package
  infiniti-ramboot-probe-v47-patch-PRIVATE.zip
  (7390563 bytes) sha256
  5d303bc534ef9344245b770806ba4e3e17cd34a49d40e18752a9ed6f0009ec02.
  Whether the logo clears / a frame is presented is
  unknown; no flash/wipe.

## Probe v47 result + v48 crash bisect (2026-12-18)
- v47: logo stuck, capture 20/20, kernel recognises
  infiniti board (no features listed), cmdpanel did
  nothing (panel not left in command mode), SpringBoard
  SIGBUS loop returned (16 crashes, signal 10 x94;
  v46 zero), frame not presented. Regression.
- v48 small patch: panel_autorefresh removed, rebuilt
  kernel kept, to bisect the crash cause.

## Probe v48 result (2026-12-18, log verified, no v49 patch)
- Capture 20/20 complete, log 518047 bytes, platform
  infiniti, xnuloader present throughout.
- **Crash cured:** zero signal 10 in the whole log
  (v47: signal 10 x94, SpringBoard 16 crashes; v46 zero).
  Removing panel_autorefresh alone cured it, so
  panel_autorefresh=1 caused the v47 crash loop; the
  rebuilt infiniti kernel is cleared.
- Frame still not presented: backboardd created the same
  two 828x1792 surfaces, swaplog armed, no
  swap/present/flip/vsync call followed, no Home
  Screen/lock screen. Same place on screen as v46;
  v47 regression undone, no advance.
- No v49 patch: no real change is ready to test.
  display-scan needs the canoe clock offsets
  (gcc-disp-ahb-cbcr, dispcc-mdss-gdscr,
  dispcc-mdss-ahb-cbcr); a public search found no
  canoe gcc/dispcc clock driver yet, and the offsets
  are not in the DTB, so nothing is invented. Next
  real paths: obtain those offsets from a vendor
  kernel source, or rebuild the inject diagnostic so
  the layers dump does not depend on the blocked
  SpringBoard main queue.

## Probe v49 display-scan clock offsets (2026-12-18)
- SM8850 is upstream Kaanapali: its gcc/dispcc clock drivers
  are public in mainline Linux. Offsets read from
  gcc-kaanapali.c / dispcc-kaanapali.c: GCC_DISP_AHB_CLK
  always-on CBCR 0x27004, disp_cc_mdss_core_gdsc gdscr
  0x9000, disp_cc_mdss_ahb_clk 0x80c4 (pclk0 0x8004,
  mdp 0x8010 for display_probe). Nothing invented.
- infiniti soc.dtsi clocks filled in; board features =
  "display-scan"; boards.py check ok, generated table has
  HAKIOS_HAS_DISPLAY_SCAN with the offsets. dispcc MMIO
  mappings enlarged 0x4000/0x5000 -> 0x10000 (gdscr/ahb
  offsets reach 0x9000; dispcc reg size is 0x20000).
- Kernel rebuilt exit 0 (19576280 bytes, sha256
  f330768c021540be781321604edfd03178453d1538783d2e861d908ee61efc57;
  strings prove infiniti + display-scan).
- v49 small patch into the v48 folder (hash-verified apply,
  no auto reboot): new kernel + board/soc.dtsi + bootargs
  fb_scan=1 display_clocks=1. Package
  infiniti-ramboot-probe-v49-patch-PRIVATE.zip (7389885
  bytes) sha256
  192f89c6d0947651815241aef0397246df04dca2785534fc0bbfef2370d6aa1b.
  Whether fb_scan finds the panel scan / a frame is
  presented is unknown; no flash/wipe.

## Probe v49 result + v50 display-scan logging (2026-12-18)
- v49 on device: Apple logo stuck (owner report); probe-log
  capture complete 20/20, log 519433 bytes, platform
  infiniti, xnuloader present throughout.
- v49 log.txt: cmdline carries `fb_scan=1 display_clocks=1`;
  kernel reports `board: infiniti ...: display-scan` and
  `adreno: gcc/dispcc/intf1 is at ...`, so
  hakios_display_scan_start() ran and reached the intf
  mapping. No `display-scan:`/`display-clocks:`/`panel scan:`
  line follows, so which step failed or succeeded is not in
  the log (silent returns). Code trace: the display_clocks
  probe sat inside hakios_adreno_init() after the
  HAKIOS_HAS_GPU_A660 gate, which infiniti does not list, so
  it never ran.
- Frame still not presented: backboardd created the same
  two 828x1792 surfaces, no swap/present call followed,
  zero signal 10, no Home Screen/lock screen. Same place
  on screen as v46/v48; no regression, no advance.
- v50 fix (kernel only; same bootargs/system chunks/
  hakios-small): hakios_display_scan_start() logs every
  step with values (gcc disp_ahb_cbcr, dispcc
  mdss_core_gdscr, dispcc mdss_ahb_cbcr, each failure
  named, and an OK line with timing_engine_en/hsync/
  vsync/lines/shown/frame/line/video); a later scan stop
  (ahb clock taken) is logged once; the display_clocks
  probe moved before the GPU gate so it runs on infiniti
  (read-only, DISPCC read only if the GCC clock is on).
  Kernel rebuilt with llvm-23 (TOOLCHAIN=llvm, exit 0,
  19576280 bytes, sha256
  a72832955766e342e0a1b43ef5945c23dcfa62bcbd275afda90ff1752e723b2e;
  strings prove the new display-scan/display-clocks lines
  plus infiniti/display-scan).
- v50 small patch into the v49 folder (hash-verified apply
  over every pre-existing file including the 9 system
  chunks, no auto reboot): new kernel + probe.ps1 v50
  text (stale v48 header fixed) + SHA256SUMS; bootargs
  and board/soc.dtsi byte-identical to v49. Package
  infiniti-ramboot-probe-v50-patch-PRIVATE.zip (7373873
  bytes) sha256
  dad0d4fc6d8659721eee91c50ffa97895b695604d7b5517e53024ee1240a063d.
  Whether display-scan reaches OK / counters move / a
  frame is presented is unknown; no flash/wipe.

## Probe v50 result — display-scan OK, timing engine off (2026-12-18)
- v50 on device: Apple logo stuck (owner report); probe-log
  capture complete 20/20, log 532445 bytes, platform
  infiniti, xnuloader present throughout, zero signal 10.
- display-scan lines now prove every step: gcc
  disp_ahb_cbcr 0x8000001, dispcc mdss_core_gdscr
  0xfa22f800, dispcc mdss_ahb_cbcr 0x8000001 (clocks on,
  GDSC powered), then `display-scan: OK timing_engine_en 0
  hsync_ctl 0 clocks_per_line 0 vsync_period 0
  lines_per_frame 0 v_start 0 v_end 0 shown_lines 0
  frame 59296 line 1 video 0`. display-clocks probe ran
  and agrees. So scan start succeeds; the panel interface
  timing engine is off and every timing register reads 0 —
  command-mode panel with no readout timing programmed, or
  intf offsets differ on SM8850 (unknown which).
- No `panel scan:` calibration line and no swap/present
  call followed; frame still not presented, no Home
  Screen/lock screen. Same place as v46/v48/v49.
- INTF offsets verified against mainline dpu_hw_intf.c
  (exact match); base differs: mainline intf_1 0x18e000,
  vendor DTB sde-intf-off 0x18e000/0x18f000/0x190000/
  0x191000, DSI ctrl0 mdp_intf_base 0x998f000 (0x18f000).
  Which INTF is the panel is unknown.
- v51 fix: read-only intf-probe diagnostic in
  hakios_display_scan_start() logs timing/hsync/vsync/
  config2/status/tear_autorefresh/frame/line for
  MDSS+0x18e000, 0x18f000, 0x190000, marker line before
  each block, counters read again after 100 ms. No
  register writes, same bootargs. Kernel rebuilt exit 0
  (19576336 bytes, sha256
  62ccc27d75a0ddc07b2cd8435c01a74b55ce84874343980157349644e8570650;
  strings prove intf-probe lines).
- v51 small patch into the v50 folder (hash-verified apply
  over every pre-existing file including the 9 system
  chunks, no auto reboot): new kernel + probe.ps1 v51
  text + SHA256SUMS; bootargs and board/soc.dtsi
  byte-identical to v50. Package
  infiniti-ramboot-probe-v51-patch-PRIVATE.zip (7393485
  bytes) sha256
  da1b2ca20e3b5dbb2257d0c35a001e38b1f4d96a39a21a969f255ed59aac5ac7.
  Whether any INTF shows programmed timing/moving
  counters, or a neighbour read hangs, is unknown; logo
  expected to stay (diagnostic only); no flash/wipe.

## Probe v51 result + v52 all-in-one patch (2026-12-18)
- v51 on device: Apple logo stuck, capture 20/20, zero
  signal 10, backboardd created two 828x1792 surfaces,
  no swap/present call.
- intf-probe proved the panel INTF is MDSS+0x18f000 (our
  board value): frame 164243 line 1 -> frame 164255
  line 512 after 100 ms (~120 Hz), tear_autorefresh
  0x80000001, config2 0x1111; 0x18e000 and 0x190000
  dead (frame 0). Command-mode TE autorefresh is
  scanning the framebuffer; timing registers 0 is
  expected for command mode. Display pipeline alive.
- Blocker is userspace: CA/backboardd never commit a
  frame. Vsync notification type 5 was never requested
  (only types 7 and 9) and type 9 was refused by our
  kernel (notification types capped at 8), so no
  refresh notification could ever be delivered.
- v52 all-in-one (owner instruction: verify everything
  in one test): kernel accepts notification types
  0-15 and drives type 9 as vsync alongside type 5
  (real-fix attempt); intf-probe logs all four INTF
  blocks incl. 0x191000; fb-state every 15 s (swap
  begin/end/wait, swaps shown, layers, vsync
  delivered, notify mask, refresh Hz, panel
  frame/line + delta, panel model period); wait-state
  every 20 s (backboardd/SpringBoard/launchd pid, CPU
  ms + delta, thread run/wait/unint counts, main
  thread state + wait_event, pid change = crash);
  swap counters + first swapEnd logs; notification
  registration/callback logging. Same bootargs, system
  chunks and hakios-small; hash-verified patch into
  the v51 folder, no auto reboot, RAM-only.
- Kernel image built and linked (Mach-O arm64,
  19576816 bytes, sha256
  5afb56258940135cded405887f05a3cb3de8df2dcde9034535200cb5fc898133;
  strings prove fb-state/wait-state/intf-probe lines).
  The post-link export check in this build environment
  exits 2 (kextsymboltool), after the kernel image is
  produced; noted honestly, image itself is complete.
- Package infiniti-ramboot-probe-v52-patch-PRIVATE.zip
  (7392039 bytes) sha256
  98afc394e2d6b1ed0eb845c6eae18e016edd5350649cdf48701eb733d057a353.
  Whether type-9 vsync makes CA present a frame, and
  what the main threads wait on, is unknown until the
  device run; no flash/wipe.

## Probe v52 result + v53 all-in-one patch (2026-12-18)
- v52 on device: Apple logo stuck (owner report); probe-log
  capture complete 20/20, log 510724 bytes, platform infiniti,
  xnuloader present throughout, zero signal 10, no panic,
  no Home Screen/lock screen. pkd/geod crash-loop present.
- **Type-9 vsync fix worked:** notification types 7+9 accepted
  (mask 0x280), type 9 callback set, vsyncDelivered
  765 -> 17866 (+900/15 s = 60 Hz), refreshHz 60. A refresh
  notification is now delivered; it was not the (only) blocker.
- Frame still not committed: swapBegin 2, swapEnd 2 (both at
  the start, backboardd's two 828x1792 surfaces), swapsShown 2,
  layersShown 0x1, then no swap ever again; swapWait
  1533 -> 35735 (+1800/15 s = 120/s). Same place on screen as
  v46/v48-v51; vsync delivery advanced, the frame did not.
- Panel: INTF MDSS+0x18f000 frame counter +1808/15 s
  (~120 Hz), tear_autorefresh 0x80000001, timing registers all
  0, display-scan OK, clocks/GDSC on. panelModelOk 0,
  periodUs 0: the scan model never set, and no `panel scan`
  line reached the log (calibration outcomes were printf,
  which the loader log does not carry), so which outcome
  happened is unknown from v52 alone. Code trace: calibration
  rejects readout >= 9/10 period as implausible; a continuous
  ~120 Hz TE-autorefresh readout takes nearly the whole
  period, so that rule alone can explain the model staying
  off, leaving vsync on a free-running 60 Hz timer,
  phase-unaligned with the panel.
- **Wait-state never ran (our package defect):** no wait-state
  line in the log. Code trace: hakios_cputop_start() was
  called only from HakiosGPUStart(), behind the GPU feature
  gate; infiniti has display-scan but no GPU feature (gpu=0),
  so the diagnostic never armed — the same defect class as
  display_clocks before v50. The v52 run is inconclusive
  about what backboardd/SpringBoard wait on.
- CoreData `database or disk is full` x282 in the log;
  whether it blocks the window server is unknown.
- v53 all-in-one (owner instruction: verify everything in one
  test; small hash-verified patch into the v52 folder, same
  bootargs/system chunks/hakios-small, no auto reboot,
  RAM-only): wait-state armed unconditionally from the
  framebuffer start (armed line in log; backboardd/
  SpringBoard/launchd/PosterBoard pid, CPU, thread run/wait/
  unint, main state + wait_event; pid change or not-running
  = crash, first look 5 s then every 20 s); panel scan
  calibration logs every outcome via IOLog with values
  (no counters / read failed / no readout / implausible with
  period+readout / OK) and accepts a continuous readout
  (readout ~= period, period 45-130 Hz) as the panel model —
  vsync then phase-aligned to the panel but delivered at the
  published 60 Hz (every other ~120 Hz readout), not 120 Hz
  against a 60 Hz CA profile and not a free-running timer;
  no band-wait scan target for a continuous panel (no dark
  gap to write in), so no new stall path. fb-state extended
  (last swap age/pid, selector call counts incl. display
  power selector + last ask/pid, not-implemented count,
  backlight backend/level/shown/display-power, free MB,
  callback mask + callback/port pid for types 7/9), split
  into short lines (hakios_tl keeps 192 bytes a line; the
  v52 fb-state line was cut there); first swaps logged in
  full via IOLog (set/cleared/surfaces/enabled/dest), and
  the show() first-swap report lines moved from printf to
  IOLog so they reach the log.
- Kernel rebuilt exit 0 (llvm-23, Mach-O arm64, 19577456
  bytes, sha256
  5a1eb368c1de6326caa87df8bf5eac125c1c3e6d485c00038ff04082d0625d01;
  strings prove wait-state armed/panel scan/fb-state/
  swap-present/power-selector lines). Package
  infiniti-ramboot-probe-v53-patch-PRIVATE.zip (7396108
  bytes) sha256
  c0798afb71b46ed9ca9318b58e3e8c67835d02c82d05746c37b89eb13abbeb94.
  Apply script hash-verifies every pre-existing file
  including the 9 system chunks and refuses on any mismatch.
- Screen expectation: most likely the Apple logo stays
  (userspace still has to commit a frame); if phase-aligned
  vsync was the missing piece, lock/Home Screen may appear.
  Unknown until the device run; no flash/wipe.

## Probe v53 result + v54 patch (2026-12-18)
- v53 on device: Apple logo stuck (owner report); probe-log
  capture complete 20/20, log 624492 bytes, platform infiniti,
  xnuloader present throughout, no panic, no Home Screen/lock
  screen. Same place on screen as v46/v48-v52; diagnostics
  advanced, the frame did not.
- **Wait-state ran (v52 defect cured):** backboardd[37] cpuMs
  1045 -> 15976, SpringBoard[32] 949 -> 8612, PosterBoard[100]
  121 -> 193 (then idle), pids stable (no crash/restart), all
  main threads in wait (mainState 0x1; mainWaitEvent 0 for
  backboardd/SpringBoard at the end). Both keep taking CPU
  (~1034 ms and ~412 ms per 20 s) without ever swapping again.
- **launchd lookup defect (diagnostic only):** wait-state says
  `launchd not-running (last pid 0)` every time, but launchd is
  running as pid 1 under the name `launchd.darwin`
  (`exec /sbin/launchd.darwin`, `launchd.darwin[1]` in the log);
  the exact-name match on `launchd` never matches it.
- Frame still not committed: swapBegin/swapEnd stay 2 (the two
  828x1792 surfaces at the start, swap-present detail logged),
  swapsShown 2, layers 0x1, swapWait 1533 -> 35735
  (+1800/15 s = 120/s), vsyncDelivered 765 -> 17866
  (+900/15 s = 60 Hz), notifyMask 0x280, power selector
  1540 -> 35742 with powerAsk 1 / dispPower 1, backlight
  backend none, level 600, shown 0 (no backlight backend on
  this board, so shown never applies; the logo is visible).
- **Panel scan calibration defect found (ours):** `panel scan:
  FAIL no readout seen in 100 ms (last frame 0 line 0)` while
  intf-probe/fb-state read a moving counter on the same
  MDSS+0x18f000 INTF (frame 23333 -> 23345 in 100 ms, then
  +1808/15 s ~120 Hz, tear_autorefresh 0x80000001), so
  modelOk/continuous/periodUs stayed 0 and vsync stayed on the
  free-running 60 Hz timer. Code trace: scanCalibrate() sets
  its 100 ms deadline BEFORE calling hakios_display_scan_start(),
  and that start now includes the intf-probe's 100 ms sleep, so
  the deadline has already expired when the calibration loop is
  reached -- the loop never runs and frame/line keep their
  initial 0. The continuous-readout acceptance added in v53 was
  therefore never actually tested. Fix for v54: set/reset the
  calibration deadline after hakios_display_scan_start()
  returns (and log the start elapsed time), keep the
  continuous model + phase-aligned 60 Hz vsync, fix the
  launchd.darwin wait-state match, and add VM page counts
  (active/inactive/wire/speculative) beside freeMB.
- freeMB 1040 -> 27: the drop happens between fb-state #1 and
  #2, then it stays flat (26-45 MB) for the remaining
  ~4.5 minutes -- userspace filling RAM after boot, not a
  continuing leak in this log; whether the low free count
  blocks anything is unknown.
- CoreData `database or disk is full` x73 (v52: x282), e.g.
  /var/mobile/Media/PhotoData/Photos.sqlite; signal 10 x10
  lines = 5 crashes (FitnessWidget, geod, amsaccountsd x2,
  MailWidgetExtension), none of them SpringBoard/backboardd.
  Whether either blocks the window server is unknown.
- v54 (owner consented to the kernel source edit/build;
  small hash-verified patch into the v53 folder, same
  bootargs/system chunks/hakios-small, no auto reboot,
  RAM-only): scanCalibrate() now sets its 100 ms deadline
  after hakios_display_scan_start() returns and logs the
  start elapsed time, so the continuous ~120 Hz readout
  model and phase-aligned 60 Hz vsync are finally tested;
  wait-state matches launchd.darwin (pid 1) as well as
  launchd; fb-state adds a vmPages line (free/active/
  inactive/wire/speculative page counts + page size) beside
  freeMB; all other diagnostics kept. Kernel rebuilt exit 0
  (llvm-23 via xnu-clang, Mach-O arm64, 19577456 bytes,
  sha256
  8a3e9ec77faf1f3074ee12a6c1f58f9a10cf222e7fce65ec4058a3767f74365e;
  strings prove the display-scan-start-elapsed, vmPages and
  launchd.darwin lines). Package
  infiniti-ramboot-probe-v54-patch-PRIVATE.zip (7396877
  bytes) sha256
  751721b9ae2dd2ef3df7bd5a0bf8a13b340f1a0cdf4e4fc70b4d78afd9b59506;
  apply script hash-verifies every pre-existing file
  including the 9 system chunks and refuses on any
  mismatch. Screen expectation: most likely the Apple logo
  stays (userspace still has to commit a frame); if
  phase-aligned vsync was the missing piece, lock/Home
  Screen may appear. Device result pending; no flash/wipe.

## Probe v54 result + v55 patch (2026-12-18)
- v54 on device: Apple logo stuck (owner report); probe-log
  capture complete 20/20, log 568632 bytes, platform infiniti,
  xnuloader present throughout, no panic, zero signal 10, no
  Home Screen/lock screen. Same place on screen as v46/v48-v53.
- **Panel scan calibration finally ran and passed:** display-scan
  start took 101204 us, readout seen, `panel scan: OK refresh
  every 8251 us (121 Hz), readout 6352 us, continuous 0: vsync
  phase-aligned to the panel`; fb-state modelOk 1, periodUs 8294,
  panel frame +1808/15 s (~120 Hz), refreshHz 60. The v53
  deadline defect is cured and phase-aligned vsync is proven --
  and the frame still was not committed, so it was not the
  (only) blocker.
- Frame still not committed: swapBegin/swapEnd stay 2 (the two
  828x1792 surfaces at the start), swapsShown 2, layers 0x1,
  lastSwapAgeMs 297500 at fb-state #20, swapWait 1535 -> 35895
  (+1808/15 s = panel rate), power selector 1543 -> 35903 with
  powerAsk 1, vsyncDelivered 766 -> 17946 (+900/15 s = 60 Hz),
  notifyMask 0x280, callbackMask 0x200, backlight backend none,
  level 600, shown 0, dispPower 1. freeMB 1060 -> 42 (flat after
  fb-state #2; vmPages free 67841 -> 2749, wire ~305k pages).
- Wait-state: backboardd[37] cpuMs 1025 -> 17668 (~1147 ms/20 s),
  SpringBoard[32] 945 -> 8098 (~385 ms/20 s), PosterBoard[99]
  124 -> 199 then idle (+0), launchd.darwin[1] now matched
  (cpuMs -> 143891, +10419 ms/20 s), pids stable, main threads
  waiting. CoreData `database or disk is full` x40; whether it
  blocks the window server is unknown.
- **Root cause found (our defect since v52): notification type 9
  is ReqDCPReset, not vsync.** Disassembly of the Darwin 27
  IOMobileFramebuffer.framework (NotifyCallbackFuncs table and
  the Enable*Notifications wrappers) numbers them: 0 HotPlug,
  1 Power, 3 FrameInfo, 4 CRC, 5 VSync, 6 NeedSwap,
  7 Relbufinfo, 8 ProxSensing, 9 ReqDCPReset, 10 APTQuanta,
  11 GenlockError. backboardd registered ports for types 7+9
  and a callback for type 9 only -- it never enabled VSync (5),
  NeedSwap (6) or FrameInfo (3). Since v52 the kernel drove
  type 9 as vsync at 60 Hz, so CoreAnimation received a display
  coprocessor reset request 60 times a second:
  waitstack shows req_dcp_reset_callback -> set_power_state
  running, which explains the power and swapWait selectors at
  120/s and powerAsk stuck at 1. The v52 "type-9 vsync fix"
  was wrong; before v52 type 9 was refused and the frame still
  did not commit, so at least one more blocker exists.
- Selector answers that were also wrong (named from the
  framework's kern_* wrappers): 18 IsMainDisplay answered 0
  (not the main display), 29 GetDisplayArea answered 0x0,
  74 SupportedFrameInfo answered 0 tags (frame info disabled;
  the framework enumerates tag names through it and
  ChangeFrameInfo (73) then carries the tag mask), 27
  GetGammaTable answered zeros after 17 SetGammaTable, and
  15/22/25/33/50/55/57/68/84/88 fell to the not-implemented
  zeros. `-[CAWindowServer _detectDisplays]: found 0x18465272c,
  not 16.5's` remains: the 16.5 window-server hooks stay off on
  Darwin 27 and metal=0/gpu=0/gl=0 keep the software renderer;
  whether that blocks the commit is unknown.
- v55 (owner consented to the kernel source edit/build; small
  hash-verified patch into the v54 folder, same bootargs/system
  chunks/hakios-small, no auto reboot, RAM-only): type 9 is
  never sent; vsync is type 5 only and NeedSwap (6) rides the
  same refresh timer; Relbufinfo (7, five arguments: swap id +
  issued/presentation times) and FrameInfo (3, tag mask with
  bit 31 + swap id + one 64-bit value per requested tag) follow
  each swap; notification ports/callbacks are logged by name;
  IsMainDisplay answers 1; GetDisplayArea answers the display
  size; the gamma table is stored and returned;
  SupportedFrameInfo lists 7 timestamp tags (Issued_time,
  Presentation_time, Requested_presentation, Min_FrameTime,
  Max_FrameTime, Vbl_FrameTime, Last_Fence_or_Event_Time) and
  ChangeFrameInfo records the mask; the other v54 selectors are
  accepted explicitly; fb-state shows per-type delivered counts,
  callback/port pids for types 3/5/6/7/9 and the frame-info
  mask. Kernel rebuilt exit 0 (llvm-23 via xnu-clang, Mach-O
  arm64, 19594288 bytes, sha256
  ae26fad4246f819c10e68a3e3afe76ac799891517e4d9ae5e147bac0b8c7b9bc;
  strings prove the ReqDCPReset/needSwap/frame-info lines).
  Package infiniti-ramboot-probe-v55-patch-PRIVATE.zip
  (7397195 bytes) sha256
  0d77e397538f548d073291e61a5361ff9f3ce73289c2fad335b3e2d669cba973;
  apply script hash-verifies every pre-existing file including
  the 9 system chunks and refuses on any mismatch.
- Screen expectation: the Apple logo may well stay (CoreAnimation
  still has to enable vsync/need-swap and commit a frame, and
  the pre-v52 run without type-9 delivery also never swapped);
  if the DCP-reset spam, main-display or frame-info answers were
  the blocker, lock/Home Screen may appear. Either way the
  power/swapWait selector counts should collapse from 120/s,
  which is itself proof. Device result pending; no flash/wipe.

## Probe v55 result + v56 patch (2026-12-20)

- v55 on device: capture 20/20, log 546933 bytes,
  platform infiniti, no panic, zero signal 10,
  CoreData disk-full 0, Apple logo stuck, no
  lock/Home Screen.
- Proven fixed: the ReqDCPReset spam is cured --
  power selector 1 and swapWait 5, against v54
  ~35903/35895. FrameInfo was armed and delivered
  (frameInfo 2, fiMask 0x7e).
- Still blocked: swapBegin/swapEnd stayed 2,
  vsyncDelivered 0, needSwap 0, relbuf 0,
  notifyMask 0x288 (types 3/7/9 ports),
  callbackMask 0x208 (types 3/9). CoreAnimation
  never enabled VSync (5) or NeedSwap (6).
- Root cause found by disassembling the Darwin 27
  QuartzCore: `ca_vbl` / `CA_FORCE_TIMER` is dead in
  Darwin 27. The AccelServer constructor clears the
  VBL flag bit (`this+0x61f` bit 1) and no code path
  sets it, so CA always takes its own CADisplayTimer
  road and never calls EnableVSync. NeedSwap is not
  imported by QuartzCore at all, and the Relbuf (7)
  port has no callback wrapper, so kernel relbuf
  delivery could never reach CA.
- v56 (small hash-verified patch into the v55
  folder, same bootargs/system chunks, no auto
  reboot, RAM-only): libhakios gains a Darwin 27
  address-guarded hook, gated by `ca_vbl=1`, that
  sets the VBL bit in `add_vsync_source` and
  `set_vsync_enabled` so CA takes the real VSync
  road; the 489 jobs are unchanged (hakios-small
  sha256
  01e2a3f0ac1334e202940686191b13df720999f2f53d250383d7ae60d2120c13).
  Kernel: relbuf delivered via the stored port
  refCon with the real SWAP_ID, SupportedFrameInfo
  output-count bug fixed, setter outputs zeroed,
  VRR fixed at 60 Hz, selector/GetBlock diagnostics
  via IOLog (kernel 19594400 bytes, sha256
  c6f2bd071c6681e73815c0ed28b505e6a1b839bb0a73779bdc6f84da41a6428b).
  Package infiniti-ramboot-probe-v56-patch-PRIVATE.zip
  (13649217 bytes) sha256
  2278be0912e3cdfd1d4b5cfe90b91705bcd25814c3f50e8820fad9f0b899d497;
  the apply step hash-verifies the existing v55
  folder before replacing files.
- Screen expectation: the Apple logo may stay (the
  hook may not install, or a pending-update/display
  gate may still block the commit -- the log will
  say); if the VBL road was the blocker, lock/Home
  Screen may appear. Device result pending; no
  flash/wipe.

## Probe v57 patch (2026-12-20)

- v56 on device: capture 20/20, log 244193 bytes,
  platform infiniti, Apple logo stuck, no lock/Home
  Screen. The vsync27 hook installed and fired
  (flags 0x1->0x3), the VSync callback was set,
  swapBegin/swapEnd rose 2 -> 15, relbuf 15,
  frameInfo 15 -- but every backboardd crashed
  after its first swap (15 restarts, signal 11,
  pc 0) and vsyncDelivered stayed 0.
- Root cause (ours): Relbufinfo has a registered
  port but no callback and its port refCon is 0;
  v56 put that refCon in the async-reference
  callout slot, so backboardd called address 0.
  VSync has a callback but no port of its own
  (ports registered only for types 3/7/9), so
  vsync was never sent.
- v57 (small hash-verified patch into the v56
  folder, kernel only; same hakios-small,
  bootargs and system chunks, no auto reboot,
  RAM-only): the kernel never sends a
  notification with a zero callout (relbuf is
  suppressed and counted as relbufSuppressed in
  fb-state); VSync/NeedSwap are delivered on the
  shared registered notification port. Kernel
  19594504 bytes, sha256
  fbf23327f0f3720cae733977296ee19c4325853f07dd03c39716031fd3213d60.
  Package infiniti-ramboot-probe-v57-patch-PRIVATE.zip
  (13642856 bytes, sha256
  e66253de5a288db547b5e6f02090fb25192e6bd30618b82d4a760f4646f2a598).
- Screen expectation: the Apple logo may stay;
  if the backboardd crash and missing vsync were
  the blockers, lock/Home Screen may appear.
  Device result pending; no flash/wipe.

## Probe v57 result + v58 patch (2026-12-20)

- v57 on device: capture 20/20, Apple logo stuck, no
  lock/Home Screen. The backboardd crash is cured
  (zero signal 11/10), the vsync27 hook fired and
  vsyncDelivered reached 17937 (60 Hz) -- but
  swapBegin/swapEnd stayed 2, only 2 surfaces,
  relbufSuppressed 2, callbackMask 0x228 (no type-7
  Relbufinfo callback), notifyMask 0x288.
- Root cause 1 (ours): the kernel never published
  the SupportRelbufInfoCb property, so the
  framework's IOMobileFramebufferRelbufInfo API
  answered "unsupported", CoreAnimation never set
  the relbuf callback, and the double-buffer pool's
  2 buffers were never released.
- Root cause 2 (ours): the vsync payload was
  [now, now, counter]; the second value is the
  presentation time and must be now+period, or
  CoreAnimation's deadline gate holds the commit.
- v58 (small hash-verified patch into the v57
  folder, same bootargs/system chunks, no auto
  reboot, RAM-only): kernel publishes
  SupportRelbufInfoCb=1 (OSNumber, 32-bit) before
  registerService() (zero-callout suppression kept
  as a safety net; the 5-argument relbuf payload
  was already right); vsync presentation time is
  now+period from refreshHz; SwapWait writes
  mach_absolute_time() to out[0] (it wrote nothing
  before). libhakios vsync27 stub preserves
  x16/x17 (pushed before w17 becomes the stub
  selector, restored before the relocated
  instructions; verified by disassembly). The CA
  vsync-callback/schedule/commit entry-count
  diagnostic was left out: those Darwin 27 entry
  addresses are not proven, and guessing hook
  addresses risks a crash that would waste the run.
  Kernel rebuilt exit 0 (llvm-23 via xnu-clang,
  Mach-O arm64, 19594504 bytes, sha256
  4c356c0fae2e8c211150b76c2e33e0a7f991fb6672489e424df55508144549a1;
  strings prove SupportRelbufInfoCb). libhakios
  135120 bytes, sha256
  1fa14c875be2afe48ce268d2c11f8d4ecc8aab20a810a12f9114bab0ea0992e6;
  hakios-small 22216704 bytes, sha256
  4bee93a6dd3a7344d84a95f33434e9ce9daadfca61f042fa233680ad30021a48
  (489 jobs verified). Package
  infiniti-ramboot-probe-v58-patch-PRIVATE.zip
  (13643052 bytes, sha256
  90fb0b538b166839ff33f42de1d5e113ecac602d6be98cb01831bba022b99757);
  apply script hash-verifies every pre-existing
  file including the 9 system chunks and refuses
  on any mismatch.
- Screen expectation: the Apple logo may stay; if
  relbuf release and the presentation time were the
  blockers, lock/Home Screen may appear. The proof
  to read in fb-state: callbackMask gaining the
  type-7 bit (0x80), relbuf delivered instead of
  suppressed, swap rising past 2. Device result
  pending; no flash/wipe.

## Probe v58 result + v59 all-gates patch (2026-12-20)

- v58 on device: capture 20/20, Apple logo stuck, no lock/Home
  Screen. The relbuf callback is now set (callbackMask 0x2a8) and
  relbuf delivered 2, vsyncDelivered 17940, signal 11 zero -- but
  swapBegin/swapEnd stayed 2, backboardd surfaces 1+3 only,
  SpringBoard/PosterBoard no surfaces, PosterBoard idle.
- Symbolicated CA stack: vsync_callback (QuartzCore 0x1842de028)
  -> IOMFBDisplay::wait_for_relbuf_info (0x1842ddecc) in
  cond_timedwait most of each period, then render_for_time
  (0x184302004) / collect (0x1842e1c80). Disassembly: the deadline
  is presentation + duration compared against server+0x500; below
  it CoreAnimation takes the collect-only path.
- PROVEN BUG (ours): the vsync payload's third value must be the
  frame duration in absolute time; the kernel sent the vsync
  counter, so the duration was ~0 and the deadline gate held every
  commit. Difference vs v55-v58: v55 stopped the type-9 reset spam
  but vsync never delivered; v56 forced the VBL flag (swaps 15,
  backboardd crash on zero callout); v57 delivered vsync on the
  shared port (17937) with relbuf suppressed; v58 set the relbuf
  callback and presentation time. The duration was wrong in all.
- v59 (small hash-verified patch into the v58 folder, same system
  chunks, no auto reboot, RAM-only) fixes and instruments ALL
  frame-commit gates in one test:
  1. Kernel: vsync args[4..5] = period (duration), not counter;
     fb-state send/drop counters per notification type and
     per-pid swapBegin/swapEnd/surfaces; first-4 vsync/relbuf/
     frameInfo payloads logged (fb-payload). Kernel rebuilt exit 0
     (llvm-23 via xnu-clang, 19594616 bytes, sha256
     c76a2067a2bfe2abe9c7678df7a5bb7874f00718a7e01e07d83705adcf066db0).
  2. Bootargs: CA_FORCE_DOUBLE_BUFFERING removed (triple buffering
     bypasses the 2-buffer relbuf pool); ca_vbl=1, metal=0 gpu=0
     gl=0 and the rest unchanged.
  3. libhakios gate59 hooks, address-guarded like vsync27 with
     prologues verified in the local Darwin 27 cache (no guessed
     vtable offsets): wait_for_relbuf_info (display+0x75a0,
     presentation, now; first 8 + every 600), render_for_time and
     collect (counters, server+0x390, display+0x428 bit 12,
     server+0x500 deadline, +0x618, flags 0x61c-61f; summary every
     600 vsync), set_vsync_enabled caller LR. The dylib fits the
     hakios-small extent by stripping local symbols only (-Wl,-x;
     exports identical to v58 plus the new stub symbols), so the
     489-job image needed no rebuild: libhakios 128960 bytes,
     sha256 29f946e37d695ae5dd29d4e338447b9c6c68266f9cb3c08a61f6dd497413e026;
     hakios-small 22216704 bytes, sha256
     7dac6a8551f596153ce63d5beea061f5aaabb062e454dd48978d495261839c45
     (489 jobs verified). Uninstrumented gates: display
     power/backlight (kernel fb-state already reports powerAsk/
     backlight), GetBlock 0x41 contents (unknown, counted in
     fb-state), the Metal road (metal=0 gpu=0 gl=0 unchanged).
  Package infiniti-ramboot-probe-v59-patch-PRIVATE.zip (13650728
  bytes, sha256
  680852093a138c0f397d27c979c94d05e44e8de3ec057438218ed956a32ea3d6);
  apply script hash-verifies every pre-existing file including
  the 9 system chunks, accepts v58 or v59 replaceable files
  (idempotent), refuses on any mismatch.
- Screen expectation: the Apple logo may stay; if the
  duration/deadline gate was the blocker, lock/Home Screen may
  appear. Either way the log proves the blocking gate:
  fb-payload lines, fb-state send/drop and per-pid lines, and
  hakios: gate59 wait_relbuf/render_for_time/collect/summary.
  Device result pending; no flash/wipe.

## Probe v59 result + v60 stub-selector fix (2026-12-20)

- v59 on device: capture 20/20, stripe/logo stuck, no lock/Home
  Screen. REGRESSION vs v58: swapBegin/swapEnd 0 (was 2),
  vsyncDelivered 0 (was 17940), callbackMask 0x288 (type-5 VSync
  bit missing), power 0, graphics 0, gate59 render only 5,
  collect/wait 0, flags 00 00 00 01, add_vsync_source never
  called, fb-payload none, signal 11/10 zero, no panic.
- Root cause proven by dylib disassembly (ours): the gate59 stub
  kept its selector in w17 across `bl _vsync27_note`; w17 is
  caller-saved and gate59_fields clobbered it (ldrb w17,[x9,#0x61e],
  flags byte 0), so dispatch fell through to reloc0 and
  render_for_time's body never ran. Power/graphics/vsync-source/
  surface/swap never started. Kernel duration fix innocent
  (divergence before first vsync send; send/drop 0). Removing
  CA_FORCE_DOUBLE_BUFFERING unproven either way.
- v60 (small hash-verified patch into the v59 folder, same system
  chunks, RAM-only, no auto reboot): stub selector saved to
  [sp,#88] across the C call and reloaded before dispatch
  (verified in built dylib: str/ldr w17,[sp,#88] present);
  gate59 hooks kept; kernel duration fix kept;
  CA_FORCE_DOUBLE_BUFFERING=1 restored (v58 proven baseline).
  libhakios 128960 bytes sha256
  eb9e30f7a8e5ea3e71fb8baab900b1fe27530b6a65a353bb29d2f1f7b854153e;
  hakios-small 22216704 bytes sha256
  691e44663762063f9194aa0beba648092ddaca76797e87509b5ef1c3ff3678c4
  (489 jobs verified). Package
  infiniti-ramboot-probe-v60-patch-PRIVATE.zip (13650950 bytes,
  sha256 305170e2fcc55fde6eba409638d2744facdcc885908d2024916781bc2644fc61);
  apply script hash-verifies every pre-existing file including
  the 9 system chunks, accepts v59 or v60 replaceable files.
- Screen expectation: Apple logo may stay; proof of recovery is
  callbackMask 0x2a8, power 1, graphics 1, vsyncDelivered rising,
  gate59 wait/collect counts. If duration was the last blocker,
  swap past 2 and lock/Home Screen may appear. Device result
  pending; no flash/wipe.

## Probe v60 result + v61 schedule-gate patch (2026-12-21)

- v60 on device: capture 20/20, Apple logo stuck, swap 2, but
  vsyncDelivered only 8, then CoreAnimation cleared the type-5 VSync
  callback (callbackMask 0x2a8 -> 0x288). gate59: render 4, collect 7,
  wait 6, srv+0x618 countdown 3->0, srv+0x500=inf, flags 01 00 00 07.
  SpringBoard/PosterBoard created no surfaces; no crash/panic.
- Disassembly proves this is normal CA idle shutdown, not a kernel
  bug: with no pending deadline (srv+0x500=inf) each vsync decrements
  srv+0x618; at 1->0 CA disables vsync. v58 kept vsync at 17940 only
  because the wrong (~0) duration kept the deadline finite forever.
  The duration fix is correct; the blocker is upstream: nobody
  schedules new frames.
- v61 (small hash-verified patch into the v60 folder, same kernel and
  system chunks, RAM-only, no auto reboot): triple buffering restored
  (CA_FORCE_DOUBLE_BUFFERING removed, buffer-pool bypass, never yet
  tested without the v59 stub regression) plus gate61 libhakios hooks
  on CA schedule (0x184367a74, deadline/srv500/srv618/srv60/srv4a0/
  flags/LR) and disable (0x18449f880, LR), same stub structure with
  selector saved across the C call. libhakios 129136 bytes sha256
  288dbedcb8952bf41ca8e4b4bc2c3da4559ec4c7dda0069d14e57d5d231b41a5;
  hakios-small 22216704 bytes sha256
  4d5b88b877cbf4f12907df24e26251f9e8983022984f4072592ce3dcd569e608
  (489 jobs verified). Package
  infiniti-ramboot-probe-v61-patch-PRIVATE.zip (13650643 bytes,
  sha256 0bfb45ffda1345d2032e77189200cc2696da04a6288b68e8ce16e67c79aa328a).
- Screen expectation: Apple logo may stay; lock/Home Screen possible
  if the buffer pool was the blocker. Either way gate61 log lines
  prove whether schedule is ever called and where it stops.

## Probe v61 result + v62 upstream-gate patch (2026-12-21)

- v61 on device: capture 20/20, Apple logo stuck, swap 2, vsync 8 then
  CA idle-disable, gate61 schedule only 8 early calls, render 4 /
  collect 7, SpringBoard/PosterBoard created no surface, PosterBoard
  frozen, no crash/panic. Triple buffering changed nothing (relbuf
  delivered 2, suppressed 0): buffer pool was not the blocker.
  Upstream: nobody schedules new frames; SB window/context never
  appears. Candidates: display/backlight state (bl none, shown 0,
  _detectDisplays left alone on Darwin 27), /private/var disk-full
  (288 CoreData lines), keybag/pre-unlock, needSwap callback absent.
- v62 (small hash-verified patch into the v61 folder, same kernel and
  system chunks, RAM-only, no auto reboot): gate62 libhakios hooks -
  Darwin 27 _detectDisplays swizzle (log enter/exit + Metal device
  presence), periodic backboardd status (detect/schedule/render/
  collect/wait/disable counters + /private/var free MB), SpringBoard
  main-queue window/screen status; bootargs add CA_ALWAYS_RENDER=1
  and soft backlight (backlight=2 bl_backend=soft bl_level=1000
  bl_trace=1). libhakios 129184 bytes sha256
  3fe5d16621a529bdd2106832f68089becbdb79d60dedba05b0ab3e90f8a88218;
  hakios-small 22216704 bytes sha256
  e90ef64faf8420522e01d03a4c6f00f081a9ee6b8fa99ea7e8a7c077bb65266d
  (489 jobs verified). Package
  infiniti-ramboot-probe-v62-patch-PRIVATE.zip (13650385 bytes,
  sha256 b6c5470f69f3b96812455fa58e418552549d5713fc87dece1c2d13fa6bb583aa).
  GitHub not updated: not a big change (owner instruction 2026-12-21).
- Screen expectation: Apple logo may stay; lock/Home Screen possible
  if display/backlight/render gate was the blocker. Either way gate62
  log lines prove which upstream gate stops.

## Probe v62 result + v63 gate-proof patch (2026-12-21)

- v62 on device: capture 20/20, dim Apple logo stuck, no lock/Home
  Screen, swap 2, vsyncDelivered 17940, CA_ALWAYS_RENDER worked
  (schedule/render/collect >18k, no idle-disable), soft backlight
  level 500 (dim logo cause), display present, /private/var 3826 MB
  free, Metal device nil but display creation not blocked.
  SpringBoard/PosterBoard created no surface; SB main-queue status
  ticks never ran (0/30) -- main queue/runloop never serviced, exact
  wait unproven. No crash/panic.
- v63 (small hash-verified patch into the v62 folder, same kernel/
  system chunks, CA_ALWAYS_RENDER kept, RAM-only, no auto reboot):
  gate63 libhakios -- CAWindowServer displays/_displays/contexts/
  clientContexts/_contexts counts, one-time ivar dump (name/offset/
  type/ptr/class/count), display gate values (srv390, disp428bit12,
  srv618, flags) in periodic status; SpringBoard separate thread
  probes main queue (dispatch_async) and main runloop
  (CFRunLoopPerformBlock) with mqTicks/rlTicks counters, window/
  screen read only on the main queue. libhakios 129648 bytes sha256
  a4e1af0fd4dd128478b9d70a7de09d22b202db5534c997ac9cf2635009cdbe54;
  hakios-small 22216704 bytes sha256
  ab3d36b41be0de77cb198889f26b7391e9477e2a46d4bd9fcbaf5c358b9882af
  (489 jobs verified). Package
  infiniti-ramboot-probe-v63-patch-PRIVATE.zip (13643639 bytes,
  sha256 c91c72dd58b87fd5708e05a5066222dc441ce79c0ad7ccf6d11476f5f3d7f9c4).
  GitHub not updated: not a big change (owner instruction 2026-12-21).
- Screen expectation: Apple logo most likely stays; v63 proves which
  upstream gate stops (context/display count, SB main queue vs
  runloop) so the next fix is not a guess.

## Probe v63 result + v64 main-thread stack patch (2026-12-21)

- v63 on device: Apple logo stuck, swap 2, vsync 17940, no lock/Home
  Screen, no crash. SpringBoard main queue and main runloop probes
  both ticked 0 times in 30 probes -- SB main thread is in a
  synchronous wait, window/surface never created. backboardd displays
  1, contexts -1 (0 at _impl detect). PosterBoard frozen, launchd
  ~60% CPU.
- v64 (small hash-verified patch into the v63 folder, same kernel/
  system chunks, RAM-only, no auto reboot): gate64 libhakios --
  SpringBoard main-thread stack sample every ~10 s (pc/lr/fp + 24
  frames, suspend/resume), probe re-queue each tick + runloop wake-up
  attempt counter, backboardd status with _impl dump and context
  count. Package infiniti-ramboot-probe-v64-patch-PRIVATE.zip
  (13644645 bytes, sha256
  a5bb0cf003bef25bf1597869a52656775991958707a93faa273943c465d17138).
  GitHub not updated: not a big change (owner instruction 2026-12-21).
- Screen expectation: Apple logo most likely stays; v64 is diagnostic
  and proves exactly where the SB main thread is stuck. Result on
  device pending (log + photo/video).

## Probe v64 result + v65 MCProfileConnection patch (2026-12-21)

- v64 on device: dim Apple logo, swap 2, vsyncDelivered 17938,
  capture 20/20, no crash. gate64 stack samples #3-#30 identical.
  Unsliding by the SpringBoard cache slide (0x1c550000) and
  symbolicating against the local Darwin 27 cache proves the SB
  main thread is blocked in a synchronous XPC reply wait:
  mach_msg2_trap <- dispatch_mach_send_and_wait_for_reply <-
  xpc_connection_send_message_with_reply_sync <- NSXPCConnection
  _sendInvocation <- MCProfileConnection
  waitForMigrationIncludingPostRestoreMigration:... <-
  activationRecordIndicatesCloudConfigurationIsAvailableAndKeyExists:
  <- BYSetupAssistantNeedsToRun <- SBPrepareLaunchSentinel <-
  SBSetupManager init <- UIApplication delegate callbacks. The
  ManagedConfiguration daemon never replies, so main queue/runloop
  ticks stayed 0 and no window/surface was created.
- Reference check: HackiOS inject_sb.c already forces
  -[SBSetupManager _setSetupRequiredReason:] to 0 (setup assistant
  refused), but that runs downstream of this XPC wait; UniXNU-peridot
  has no MCProfileConnection/setup handling. v65 reuses the same
  method_setImplementation swizzle pattern as gate62 _detectDisplays.
- v65 (small hash-verified patch into the v64 folder, same kernel/
  system chunks, RAM-only, no auto reboot): gate65 libhakios in
  SpringBoard answers MCProfileConnection locally --
  activationRecordIndicates... returns NO (*exists=NO), both
  waitForMigration variants complete immediately,
  shouldShowCloudConfigurationUI and
  cloudConfigIndicatesMDMProfileNeedsToBeInstalled return NO; each
  firing logs. gate64 stack sampler/_impl/ivar diagnostics removed
  so the dylib fits the extent (129472 bytes, sha256
  3525a2ed9d4e4d0dc334e88eca037f740391de47df5090697ceb1f97a839470c);
  hakios-small 22216704 bytes sha256
  eb4ecd887e559acbb92a8447ca29b4e37a7e6bb815d6e419c79c3702ba8688dc
  (489 jobs verified). Package
  infiniti-ramboot-probe-v65-patch-PRIVATE.zip (13651373 bytes,
  sha256 7a5aa12afe11cd29e1c874bf04aa28dca1f9ba1a2fe07183cd2a6d5bc0d31d28).
  GitHub not updated: not a proven big change yet.
- Screen expectation: Apple logo may stay; lock/Home Screen
  possible if this XPC wait was the blocker. Proof either way:
  gate65 log lines, mqTicks/rlTicks, swap past 2.

## Probe v65 result — past the Apple logo (2026-12-21)

- v65 on device (owner photo + report): the Apple logo cleared,
  the lock screen was passed and a spinner is now shown spinning
  on a black screen. Frame commit is therefore happening; the
  MCProfileConnection synchronous XPC wait was the blocker that
  kept SpringBoard's main thread from ever creating a window.
- Not yet proven: Home Screen, touch input, or why the spinner
  keeps spinning. Device log capture for this run was still in
  progress when this was recorded; gate65 lines, mqTicks/rlTicks
  and swap count from that log are the next evidence to check.
- RAM-only as always: nothing flashed, wiped or repartitioned.

## Probe v66 — AVFlashlight crash loop (2026-12-21)

- v65 log (20/20, 1312123 bytes): swap 6949, surfaces 6844,
  vsyncDelivered 17180, windows 14, mqTicks/rlTicks ticking.
  SpringBoard crash-loops: no /dev/hakios-torch, so inject_sb.c
  leaves Apple's AVFlashlight (hasFlashlight=NO) and
  flashlight_check's fresh [[AVFlashlight alloc] init] throws
  NSGenericException (stack in libhakios-sb.dylib). Spinner =
  respring loop. UniXNU-peridot has no flashlight handling.
- v66 fix: gate66 AVFlashlight swizzles in libhakios.dylib
  (inject_sb.c torch table reused, level no-op, init cannot
  throw) + bootargs sb_flashlight=0. Dylib 129536 bytes,
  hakios-small sha256
  5acdcc69458517921aeed27c1b2dd5ed9591ed7a0099f91046e2f51a3e23b90d
  (489 jobs verified). Package
  infiniti-ramboot-probe-v66-patch-PRIVATE.zip (13644581 bytes,
  sha256 b6dd6133808f482107b4f436ccb040a2f9a5163b527f9fb2b9b69aab7d4b63b9).
  GitHub not updated: not a proven big change yet.
- Screen expectation: spinner may stay; Home Screen possible if
  the crash loop was the blocker. Proof: gate66 log line, no
  AVFlashlight exception, SpringBoard pid stable.

## Probe v66 result — regression; v67 sent (2026-12-21)

- v66 on device: Apple logo blinking/stuck, no lock screen —
  regression from v65. Swap only 50 (v65: 6,949); SpringBoard
  crashed 16 times (signal 10) creating the first CoverSheet
  date-label font. The gate66 AVFlashlight swizzle was not
  needed; per the HackiOS reference `sb_flashlight=0` alone was
  enough to stop the v65 flashlight crash loop.
- v67 fix: gate66 removed, v65 hakios-small restored exactly
  (sha256 eb4ecd887e559acbb92a8447ca29b4e37a7e6bb815d6e419c79c3702ba8688dc),
  only `sb_flashlight=0` kept in bootargs. Same kernel and 9
  system chunks, RAM-only, no auto reboot, flashlight button
  grey/unavailable. Package
  infiniti-ramboot-probe-v67-patch-PRIVATE.zip (13644072 bytes,
  sha256 59c38a14f88548f4bb61186f708b7509454662f8ac9d9da2bc2b7d4efdff95de),
  sent to the owner to extract into the v66 folder, apply, then
  fastboot probe. GitHub not updated: not a proven big change yet.
- Screen expectation: logo may clear to lock screen / steady
  screen / Home Screen — not guaranteed. On-device v67 result
  pending (probe-log/loader-log/log + photo/video).

## Probe v67 result + v68 gate68 patch (2026-12-21)

- v67 on device (owner video + log): Apple logo blinking on/off,
  no lock screen. Capture 20/20, log 1301681 bytes, platform
  infiniti. `sb_flashlight=0` worked: no flashlight lines and no
  NSGenericException (v65 had both). But SpringBoard restarted
  55 times (55 gate65 installs / 55 distinct SB pids), swap only
  167 (v65: 6949), surfaces 57, mqTicks/rlTicks 0 in all 56
  probes, no unlock line and no flashlight (20 s) line - no SB
  lived to the 10 s unlock / 20 s check. The blinking logo is the
  SB restart loop (~5.3 s cycle) clearing/recreating surfaces.
- First SB[32] crashed signal 10 (only SB crash logged; later SBs
  died ~1 s after start with no crash/SIGKILL log, i.e. clean exit
  or SIGTERM - kernel logs core-signal crashes and SIGKILLs, and
  neither appears). Symbolicated against the local Darwin 27 cache
  (slide 0xbddc000): libobjc protocol-list iterator <-
  objc_enumerateNextClass <- +[SBTestRecipeRegistrar
  registerAllTestRecipes] <- -[SBPrototypeController init] <-
  SBIdleTimerDescriptorFactory _prototypeController/_shouldUseAttentionSensor
  <- -[SpringBoard _completeStartupAfterMainSceneConnect:].
  Not the v66 font crash (that one symbolicates to
  CSProminentTextElementView -> UIFont _variantWeight -> CoreText/
  CoreGraphics -> libFontParser CreateCache, 16x in v66).
  accountsd/linkd also signal-10'd once each in v67.
- v68 (small hash-verified patch into the v67 folder, same kernel
  and 9 system chunks, RAM-only, no auto reboot, sb_flashlight=0
  kept, gate66 not restored): gate68 in libhakios, SpringBoard
  only, installation retried from the probe thread, each hook at
  most once, mask logged - registerAllTestRecipes no-op (exact v67
  crash site); SBPrototypeController _createConnection/
  killSpringBoard/restartSpringBoard log + no-op; UIFont
  _variantWeight returns 0 without creating a variant font (exact
  v66 font-crash path); CSProminentTextElementView
  initWithDate:font:textColor: marker with original called;
  atexit + SIGTERM/SIGHUP/SIGQUIT/SIGUSR1/SIGUSR2 handlers log
  si_pid/si_code/pc/lr then default action; main-thread stack
  sample every 500 ms with unslid frames (v64 sampler) and
  main-queue/runloop re-queue every 1 s, so a ~1 s SB death still
  leaves its site. Dylib built -Os to fit the hakios-small extent
  (129712 bytes, sha256
  e448a785bbdff576b371ed38fe145503b0214d7dd6bd0ac9d502e77e06e0e914;
  exports identical to v65, vsync27 stub selector save/reload
  verified by disassembly); hakios-small 22216704 bytes, sha256
  816ef157644d865dd5e8d4979cd2a00007019859b5bd0460239695ef8f3371be
  (489 jobs verified). Package
  infiniti-ramboot-probe-v68-patch-PRIVATE.zip (13644923 bytes,
  sha256 954bc462097279fbc8a46f3cf27e1bd36f5c75ee030efe98db38fce4bb436cc7);
  apply script hash-verifies every pre-existing file including the
  9 system chunks, accepts v67 or v68 replaceable files, refuses
  on any mismatch; extraction + hash check verified locally.
  GitHub not updated: not a proven big change yet.
- Screen expectation: logo blink may stop and lock screen / steady
  screen / Home Screen may appear; blinking may also continue -
  not guaranteed. Proof either way: gate68 installed mask and
  answered-locally lines, gate68 stack/signal/atexit lines,
  mqTicks/rlTicks, unlock line, swap past 167, SB pid stable.
  Device result pending; no flash/wipe.

## Probe v68 result + v69 gate69 patch (2026-12-21)

- v68 on device: logo blinking as before, no lock screen. Capture
  20/20, log 1312139 bytes. gate68 installed mask 0x7f/0x7f in all
  49 SpringBoard processes, but no answered-locally, atexit, signal,
  crash or SIGKILL line: SpringBoard died silently 49 times right
  after CSProminentTextElementView init + UIFont _variantWeight=0,
  swap only 149, mqTicks/rlTicks 0, no unlock line. Stack #2 main
  thread in MobileGestalt/ANE IORegistry mach_msg wait
  (symbolicated). Our sampler defect: probe thread slept 10 s on
  even ticks, so only stack #1/#2 per SpringBoard.
- Community check (owner request): no exact fix for this spot
  found in HackiOS/UniXNU/OneiOS/community references. Nearest:
  UniXNU-Pagani statfs volume-ID SpringBoard abort loop (io7
  withdrew it), darwin-vm BSUIMappedImageCache writable-temp
  SIGTRAP, OneiOS backboardd GPU-OOM exit restarting SpringBoard.
  None matches silent death with no crash/SIGKILL log.
- v69 (small hash-verified patch into the v68 folder, same kernel
  and 9 system chunks, RAM-only, no auto reboot, sb_flashlight=0
  kept, gate66 not restored): gate69 on gate68 - 100 ms main-thread
  sampler (10 s sleep defect fixed), fatal-signal handlers
  (SIGABRT/SIGBUS/SIGSEGV/SIGTRAP/SIGILL/SIGFPE/SIGSYS),
  UIApplication/SBRestartManager terminate paths log + no-op,
  ANEDeviceInfo aneBoardType answered 0 locally,
  BSUIMappedImageCache init marker. Dylib 129712 bytes sha256
  80d066e866731ca43ce92415aa735e02aa0942b64109a5dc63b68c3ba19c3497;
  hakios-small 22216704 bytes sha256
  580ed79795a21d51df1263cf8ab037d957c9687a64d660cc7173f4fc5d341526
  (489 jobs verified). Package
  infiniti-ramboot-probe-v69-patch-PRIVATE.zip (13645455 bytes,
  sha256 d1d4f0aa6fb11de4d64cd5022f6a0e546747f094d867a926940206359add07d7);
  extraction + hash check verified locally. GitHub not updated:
  not a proven big change yet.
- Screen expectation: logo blink may stop and lock/Home Screen
  may appear; blinking may also continue - not guaranteed. Proof:
  gate69 mask/TERMINATE/answered lines, gate68 stack past #2,
  mqTicks/rlTicks, unlock line, swap past 149, SB pid stable.
  Device result pending; no flash/wipe.

## Probe v69 result + v70 gate70 patch (2026-12-21)

- v69 on device: logo blinking as before, no lock/Home Screen.
  Capture 20/20. SpringBoard restarted 58 times, swap only 176,
  mqTicks/rlTicks 0 in all samples, no unlock line. 606 stack
  samples: lives 2-58 each died silently at ~1.0 s with no
  crash/SIGKILL/atexit/signal/TERMINATE log, while other
  processes' SIGKILL was logged in the same log - a clean
  _exit()-type death, not at a fixed instruction (54 distinct
  final stacks). The silent death already existed in v65
  (lives 3-52); only lives 1-2 reached window/runloop, and that
  surface presented for swap 6,949. sb_flashlight=0 is not the
  cause. gate69 mask stuck at 0x46/0x7f (SBRestartManager/ANE
  hooks never installed); our 100 ms thread_suspend sampler
  slowed launch - our defect.
- Owner direction 2026-12-21: set peridot aside, OnePlus only;
  wants this to be the final fix (no guarantee given).
- v70 (small hash-verified patch into the v69 folder, same kernel
  and 9 system chunks, RAM-only, no auto reboot, flash/wipe
  none): gate70 _exit/exit interpose - in SpringBoard, log the
  caller (unslid) and refuse the exit so setup-sentinel/
  migration/watchdog clean-exit instructions cannot kill the
  launch; other processes get the real function. Launch
  sentinel clear best-effort; sampler back to 500 ms, install
  retry every 100 ms, mask log only on change. gate65, gate68,
  gate69 and sb_flashlight=0 kept. Dylib 129824 bytes sha256
  e44fc850b85c9a121e28608fb99ce2dbd4f6580c68ef700288e642b63194f0f3;
  hakios-small 22216704 bytes sha256
  dd7b0bc60a09e90fa623593a0e19940bfcf9da2de56b0095634deb7fb7dfe426
  (489 jobs verified). Package
  infiniti-ramboot-probe-v70-patch-PRIVATE.zip (13608122 bytes,
  sha256 896f0c113a7e691208c50626c7a0069ddf41993cf8758b77d0c6180a15fd308d);
  extraction + hash check verified locally; sent to owner
  2026-12-21 ~04:31 Asia/Dhaka. GitHub not updated: not a proven
  big change yet.
- Screen expectation: logo blink may stop and lock/Home Screen
  may appear; blinking may also continue - not guaranteed, and
  not a "final fix" until proven on device. Proof: gate70
  REFUSED lines (who requested exit), mqTicks/rlTicks, unlock
  line, swap past 176, SpringBoard pid stable. Device result
  pending; no flash/wipe.

## Probe v70 result + v71 gate71 patch (2026-12-21)

- v70 on device: lock screen steady (photo Sun 20 Dec 10:37,
  "Swipe up to open"), then spinner again. Capture 20/20,
  RAM-only. swap 6964, surfaces 6856, vsyncDelivered 17111,
  backboardd pid 37 stable - frame commit and lock screen
  presentation proven. SpringBoard exec'd 52 times, gate70
  armed 52 times, REFUSED 0 times. First two lives reached
  runloop/unlock (`unlock: asked, answer 0` only there).
- First life death proven: at 20 s `flashlight_check`'s
  `[[AVFlashlight alloc] init]` threw NSGenericException
  (signal 6) despite `sb_flashlight=0` - the shipped
  libhakios-sb.dylib still instantiates AVFlashlight.
- Later lives died silently at ~1.2 s, relaunching on the
  ~5.2 s ThrottleInterval cycle; no crash/atexit/signal/
  gate70 REFUSED/SIGKILL log. Kernel source check: plain
  SIGTERM or clean `_exit` leaves no kernel log line here
  (only signal+reason and SIGKILL are logged), so the silent
  death is not via exit() - an external SIGTERM-like kill or
  syscall-level exit is most likely; who sends it is unknown.
  Dominant final stack symbolicated: main thread in
  `CAContext connect_remote` mach_msg wait on the
  SBRecordingIndicatorManager / completeStartup path - a
  normal startup wait, not the death site. gate69 mask stuck
  at 0x46/0x7f (SBRestartManager/ANE hooks never installed).
- v71 (small hash-verified patch into the v70 folder, same
  kernel and 9 system chunks, RAM-only, no auto reboot,
  flash/wipe none; gate65/68/69/70 and sb_flashlight=0
  kept): gate71 - AVFlashlight no-throw swizzle reusing the
  inject_sb torch-table logic with hasFlashlight/isAvailable
  NO (not v66's YES/YES variant), SIGTERM/SIGHUP/SIGQUIT/
  SIGUSR1/SIGUSR2 refused with sender si_pid logged (handler
  reinstalled and unblocked every 100 ms from the probe
  thread), `_Exit`/`kill`/`raise` interposed (self-kill
  refused), startup markers on
  completeStartupAfterAllEmbeddedScenesConnect and
  _completeStartupAfterMainSceneConnect: (original called).
  Dylib built -Oz (-Os pushed __TEXT past a 16K page boundary
  to 146720 bytes): 130096 bytes, sha256
  4a4b219ebf3dd66487e24fbac230c987e795570b53f3bde59438328559e9f097,
  fits the 135168 extent, exports identical to v70, vsync27
  stub selector save/reload verified by disassembly.
  hakios-small 22216704 bytes sha256
  e7a6024b609def65f966a44f2a346d51afc712edc9e34a0e565ac8b898833a30
  (489 jobs verified). Package
  infiniti-ramboot-probe-v71-patch-PRIVATE.zip (6241418 bytes,
  sha256 ee2b7e985d34813c988b7d52476af9c1a299371c8350fec6abfab2b3746fb25e);
  apply script hash-verifies every pre-existing file
  including the 9 system chunks, replaces only
  hakios-small.apfs/probe.ps1/SHA256SUMS.txt, refuses on any
  mismatch; extraction + hash check verified locally.
- Screen expectation: lock screen may stay steady and Home
  Screen may appear; spinner/respring may also continue -
  not guaranteed. Proof: gate71 signal REFUSED + sender pid,
  gate71 AVFlashlight install line, startup markers, mq/rl
  ticks, unlock line, SpringBoard pid stable. Device result
  pending; no flash/wipe.
- GitHub: steady lock screen judged a big change (no earlier
  version proved a steady lock screen past logo/spinner);
  update to waliur29/infiniti-darwin requested separately.

## Probe v71 result + v72 gate72 patch (2026-12-21)

- v71 on device: logo blink regression, no lock screen. Capture
  20/20, RAM-only. swap only 149 (v70: 6964), SpringBoard 50
  execs, gate71 AVFlashlight 14/14 installed every life,
  startup1 (`_completeStartupAfterMainSceneConnect:`) enter 49x
  but exit 0x, gate71 signal REFUSED 0 (no sender pid line),
  gate70 REFUSED 0, kill/raise REFUSED 0, mqTicks/rlTicks 0 in
  all samples, no unlock line. Death right after startup1 enter
  (wifid termination timestamp) on a ~5 s cycle: not SIGTERM,
  not exit(). v71's new bundle together - constructor-time
  14-method AVFlashlight swizzle, 100 ms signal reinstall+unblock
  loop, startup-marker swizzles, -Oz build - regressed the v70
  baseline (steady lock screen, swap 6964). Which element did it
  is unknown; our package defect.
- v72 (small hash-verified patch into the v71 folder, same
  kernel and 9 system chunks, RAM-only, no auto reboot,
  flash/wipe none): last proven v70 config restored exactly
  (gate65/68/69/70 unchanged, sb_flashlight=0, -Os build) plus
  minimal gate72 only. AVFlashlight `-init` alone made no-throw
  (super init), installed lazily from the probe thread at ~3 s,
  once, retrying until class/method appears - never in the
  constructor, well before the proven 20 s flashlight_check
  throw; hasFlashlight/isAvailable and all other methods
  untouched. SIGTERM/SIGHUP/SIGQUIT/SIGUSR1/SIGUSR2 refused by
  the once-installed gate68 handler with sender si_pid logged
  (no reinstall/unblock loop). `_Exit`/`__exit`/`abort`/`kill`/
  `raise` interposed passively (SpringBoard self-kill/exit
  refused+logged, other processes pass through); `quick_exit`
  is not interposed because the symbol does not exist in the
  SDK libSystem or the iOS 27 dyld cache (checked - referencing
  it could break dylib load). 1 s heartbeat marker
  (`gate72 hb`) so SB life duration is clear. No startup-marker
  swizzle. Fit note: v70 __TEXT had 8 bytes of page slack, so
  -Os gate72 crossed a 16K page (146592 bytes); ~1.9 KB of older
  verbose log strings were shortened (format specifiers
  preserved, gate65-70 markers unchanged) to fit. Dylib 130080
  bytes sha256
  bd74af805410b09c28289800967b3babd1801df0391f624e1740bc75fe67a359,
  fits the 135168 extent, exports identical to v70, interpose
  entries 14 -> 19 (+5 gate72), vsync27 stub selector
  save/reload verified by disassembly. hakios-small 22216704
  bytes sha256
  cbe425df7b6972ac6266dd91476614c3d7c872695a6456d7de201c71f8e5bd28
  (489 jobs verified). Package
  infiniti-ramboot-probe-v72-patch-PRIVATE.zip (6256516 bytes,
  sha256 4b1ec5361e03f3706352ed2b5de0186f88d832ba20e1b4f6baf65a5f9a078572);
  apply script hash-verifies every pre-existing file including
  the 9 system chunks, replaces only
  hakios-small.apfs/probe.ps1/SHA256SUMS.txt, refuses on any
  mismatch; extraction + hash check verified locally.
- Screen expectation: steady lock screen may return and Home
  Screen may appear; logo blink/spinner may also continue -
  not guaranteed. Proof: `gate72 armed`/`gate72 hb`/
  `gate72 avf init no-throw` lines, `gate72 signal REFUSED`
  with the gate68 si_pid line above it, `gate72 ... REFUSED`
  exit-path lines, mq/rl ticks, unlock line, swap past 149,
  SpringBoard pid stable. Device result pending; no flash/wipe.
- GitHub: not updated - v72 is a baseline-restore patch, not a
  proven big change.

## Probe v73 result + v74 bootargs patch (2026-12-21)

- v73 on device: no Apple logo at all - regression past blink.
  Capture 20/20, hash OK, RAM-only, no auto reboot. Log only
  99,732 bytes (v72: 1,266,216). Kernel panic before userspace:
  launchd.darwin (pid 1) could not map the dyld cache
  (`check_np(): -1, errno 12`, "dyld cache '(null)' not loaded",
  "Library not loaded: /usr/lib/libSystem.B.dylib"), initproc
  failed, panic. SpringBoard never started; swap/unlock/gate
  markers all absent.
- sb_delay=5 is NOT the proven cause: in the HackiOS reference
  (inject_sb.c) sb_delay only sleeps in SpringBoard's constructor,
  which never ran. v73 log is identical to v72 up to the dyld
  cache line (init 35 checks OK, same payload/resident addresses,
  same hakios-small family); v72 mapped the cache, v73 did not.
  Only changes from v72: exact v70 hakios-small restored (proven
  steady lock screen in v70) and bootargs 11 bytes longer
  (sb_delay=5, 348 vs 337 bytes). Exact ENOMEM cause unknown -
  flaky cache mapping vs cmdline-length layout shift not separated.
- v74 (tiny hash-verified patch into the v73 folder, same kernel,
  9 system chunks, v70 hakios-small and probe script unchanged,
  RAM-only, no auto reboot, flash/wipe none): bootargs only -
  diagnostic `bl_trace=1` removed, reference `sb_delay=5` and
  `sb_flashlight=0` kept, bootargs back to the proven 337-byte
  length (v70/v72). New bootargs sha256
  62f28725747016f38e77da18436bb21baafb798e78e8e5dd250dfcb024e9d517.
  Apply script hash-verifies every pre-existing file including
  the 9 system chunks and refuses on mismatch; replaces only
  bootargs.txt/SHA256SUMS.txt. Package
  infiniti-ramboot-probe-v74-patch-PRIVATE.zip (4739 bytes,
  sha256 d4ed9373a89a88994c21011a1f5112fa16f722726485253b30ea7bcb06944eef);
  zip integrity verified locally. GitHub not updated: not a
  proven big change.
- Screen expectation: steady lock screen may return and Home
  Screen may appear; logo blink/spinner may also continue - not
  guaranteed. Proof: "dyld cache mapped" line,
  registerAllTestRecipes answered, unlock line, swap past 155,
  SpringBoard pid stable. Device result pending; no flash/wipe.

## Probe v74 result + v75 gate75 patch (2026-12-21)

- v74 on device: lock screen -> spinner repeat, touch did not
  work. Capture 20/20, RAM-only, no auto reboot. swap 7971
  (v70: 6964), surfaces 7895, backboardd pid 37 stable,
  SpringBoard 36 execs (gate70 armed 36, REFUSED 0). The 4 lives
  that reached lock screen/unlock each died at 20 s:
  `flashlight (20 s)` then NSGenericException from
  `[[AVFlashlight alloc] init]` (hasFlashlight false), despite
  `sb_flashlight=0` - the shipped libhakios-sb still instantiates
  AVFlashlight (reference inject_sb.c says sb_flashlight=0 makes
  fix=false so that alloc should not happen; shipped image
  behaviour does not match; kern.bootargs BOOT_LINE_LENGTH is
  1024 on arm64, so not truncation). Remaining lives died
  silently. `unlock: asked, answer 0` 4/4 times. Touch not
  working is owner-reported; log shows input service/property
  lines but no proven touch-event delivery to SpringBoard.
- v75 (small hash-verified patch into the v74 folder, same
  kernel and 9 system chunks, RAM-only, no auto reboot,
  flash/wipe none): v70 config restored exactly (gate65/68/69/
  70, -Os, bootargs unchanged 337 bytes with sb_flashlight=0
  sb_delay=5) plus only minimal gate75 - AVFlashlight `-init`
  alone made no-throw (super init), installed lazily once from
  the probe thread at ~3 s, retrying every 100 ms until the
  class/method appears, never in the constructor, well before
  the proven 20 s flashlight_check throw (v72 gate72 avf part
  reused). hasFlashlight/isAvailable untouched. No signal
  refusal, no _Exit/kill/raise interpose, no heartbeat, no
  startup marker (v71/v72 bundle regressed to logo blink).
  Fit note: v70 __TEXT had 8 bytes of page slack, so gate75
  alone crossed a 16K page (146400 bytes > 135168 extent);
  v72's older verbose log-string shortenings kept (format
  specifiers preserved, gate65-70 markers byte-identical).
  Dylib 129888 bytes sha256
  a1c0c6c0c78518c1f2e9b49b983e49f3fbb4aa13d90bb7717e2e8fb6095a1624,
  fits the 135168 extent, exports identical to v70 (15),
  interpose section same size as v70 (14 entries).
  hakios-small 22216704 bytes sha256
  569fd6a2d42aeb5b567769caefeae4e7454fc8c922b01163bce73eeb181e6511
  (489 jobs verified). Package
  infiniti-ramboot-probe-v75-patch-PRIVATE.zip (6240997 bytes,
  sha256 0f813782ae246fccb4fa3ebed687b7f36eff3dc43d8b32b8a325869b54099419);
  apply script hash-verifies every pre-existing file including
  the 9 system chunks and bootargs, replaces only
  hakios-small.apfs/probe.ps1/SHA256SUMS.txt, refuses on any
  mismatch; extraction + hash check verified locally.
- Screen expectation: lock screen may stay steady past 20 s and
  Home Screen may appear; spinner/respring may also continue,
  touch/unlock fix not proven - not guaranteed. Proof:
  `gate75 avf init no-throw` / `gate75 avf init` lines, no
  NSGenericException at 20 s, unlock line, swap past 7971,
  SpringBoard pid stable. Device result pending; no flash/wipe.
- GitHub: not updated - not a proven big change yet.

## Probe v75 result + v76 flashlight_check no-op patch (2026-12-21)

- v75 on device: logo stuck, swap only 2, mqTicks/rlTicks 0, unlock
  0, SpringBoard 16 lives, gate75 AVFlashlight -init no-throw
  installed once (#30 ~3 s, first life only). Capture 20/20.
- Reverse pattern proven across versions: every AVFlashlight
  swizzle version regressed (v66 swap 50, v71 149, v72 155, v75 2);
  without swizzle lock screen proved (v70 swap 6964, v74 7971).
- Symbolication (dyld cache .symbols): v74 20 s exception alloc is
  SpringBoardUI SBUIFlashlightController's own async
  [[AVFlashlight alloc] init] (_performAsyncDefaultInitalization,
  no hasFlashlight check), triggered by flashlight_check's
  [SBUIFlashlightController sharedInstance] call; sb_flashlight=0
  itself worked (fix=false, torch takeover skipped).
- v75 silent main thread: LaunchServices global unfair lock wait
  (_LSContextInitCommon ulock_wait2), holder in LS database reseed
  XPC reply wait; lsd crashed signal 10 repeatedly. Same stack in
  v74 first life cleared by ~stack #18; v75 never cleared.
  Gate75 as cause unproven; timing vs indirect effect unknown.
- v76 (small hash-verified patch into the v75 folder, same kernel
  and 9 system chunks, RAM-only, no auto reboot, flash/wipe none,
  bootargs unchanged 337 bytes): exact v70 hakios-small restored,
  no swizzle, no libhakios rebuild. Only libhakios-sb.dylib extent
  (block 4773) changed: _flashlight_check entry instruction
  (0xb514) patched to ret, re-signed ldid -S, size unchanged
  132464; image diff vs v70 is 81 bytes (patch + signature).
  hakios-small-v76 sha256
  3eb02feba5a64dfc81f1d0cb1429bdffa505e108ad53234df506c6b32c5d2b6e.
  Package infiniti-ramboot-probe-v76-patch-PRIVATE.zip (6261737
  bytes, sha256
  d463b12b59ac4408626efb4d2b17a4f3283a415f0d769921413adec4fd0cfcbe);
  apply script hash-verifies every pre-existing file including
  the 9 system chunks and bootargs, refuses on mismatch; zip
  integrity verified locally. GitHub not updated: not a proven
  big change.
- Screen expectation: lock screen may return and stay past 20 s,
  Home Screen may appear; spinner/respring/logo may also continue
  - not guaranteed. Proof: no flashlight (20 s) line, no
  NSGenericException, mq/rl ticks, unlock line, swap past 2,
  SpringBoard pid stable. Device result pending; no flash/wipe.

## Probe v76 result — logo blink; ret proven innocent, no v77 fix yet (2026-12-21)

- v76 on device: logo blink, no lock screen. Patch-log hash OK,
  probe capture 20/20, platform infiniti, bootargs 337 bytes
  (sb_flashlight=0 sb_delay=5), RAM-only, no auto reboot.
  swap 146, SpringBoard 48 lives (gate70 armed 48, REFUSED 0),
  unlock 0, flashlight (20 s) 0, NSGenericException 0,
  mqTicks/rlTicks 0. Parent observation corrected: first life
  DID reach CSProminentTextElementView init (#1) and (#2);
  what never arrived in any of the 48 lives is
  registerAllTestRecipes answered locally / unlock.
- Marker table (lives / registerAll answered / unlock /
  flashlight-20s / swap): v70 52/51/2/1/6964, v71 50/0/0/0/149,
  v72 51/0/0/0/155, v74 36/36/4/4/7971, v75 16/0/0/0/2,
  v76 48/0/0/0/146. In lock boots (v70/v74) nearly every life,
  even short ones, passes CSP -> UIFont _variantWeight ->
  registerAll -> death ~0.2 s later; long lives (v70: 2,
  v74: 4) reach unlock and die at the proven 20 s flashlight
  exception. In blink boots every life dies between
  _variantWeight and registerAll. Per-boot state, not a
  per-life coin flip.
- v76 ret is PROVEN innocent for the early death: image diff
  vs v70 is exactly 81 bytes (4-byte ret at libhakios-sb
  _flashlight_check 0xb514, verified by nm/objdump, plus
  re-sign signature bytes; same kernel/chunks/bootargs,
  probe.ps1 differs only in comments/log strings).
  flashlight_check is only called from dispatch_after 20 s /
  60 s / notify on the main queue (inject_sb.c); in v76 the
  main queue never ran (mqTicks 0) and no flashlight line
  appeared, so the patched code never executed before death.
  libhakios-sb itself loaded every life (activation/display
  links markers 48-49x). The ret still stands as the fix for
  the proven 20 s exception, unproven on device only because
  no v76 life lived that long.
- Who kills SpringBoard: still NOT proven. Excluded by log:
  exit/_exit (gate70 REFUSED 0), SIGTERM/SIGHUP/SIGQUIT/
  SIGUSR1/2 and fatal signals (gate68 handler armed 48/48,
  never fired; v71 signal-refusal and v72 _Exit/__exit/abort/
  kill/raise interposes also REFUSED 0), crash (no kernel
  signal line for SpringBoard, while other processes' SIGKILL/
  signal deaths are logged in the same log), jetsam (no
  memorystatus line). Remaining: external SIGKILL (but no
  kernel SIGKILL line for SpringBoard in any run), or a
  syscall-level exit_with_reason/terminate path bypassing
  interposes. Death timing fits a deadline during synchronous
  startup: short-life cycle = sb_delay 5 s + ~0.2 s (v70) to
  ~1.2 s (v74) of startup; v76 ~0.97 s, dying earlier in the
  sequence than v70 despite dying later in time - slower
  startup losing a race. First life in ALL versions (lock and
  blink) blocks ~6 s in LaunchServices _LSContextInitCommon
  unfair-lock wait (symbolicated, ipsw dyld a2s/a2f against
  the local Darwin 27 cache), then proceeds; v76 stack #21
  symbolicates inside CSProminentTextElementView init ->
  SwiftUI UIHostingView creation - normal startup work, not
  a death site. Per-boot variables never controlled: random
  serial/ECID identity every boot (loader log line), epoch,
  ASLR slide, daemon/LS-database race outcome. No version
  was ever rerun unchanged (no A/A test), so every
  "swizzle regressed / no-swizzle locked" pattern is
  confounded with per-boot variance.
- Decision: NO v77 fix patch - root cause not proven, and a
  new patch would repeat the complained-of pattern. Next
  step is the missing A/A experiment: rerun v76 exactly as
  already applied in the Desktop infiniti-ramboot-probe-v42
  folder (fastboot, 1-probe.cmd, nothing to download, RAM
  only, no flash/wipe, no auto reboot). If lock screen
  returns and stays past 20 s, per-boot race and the ret
  fix are both proven in one run. If blink repeats, a
  diagnostic-only v77 (exit_with_reason/terminate interpose
  + timestamped startup markers, screen likely blink) is
  justified next. Screen expectation for the rerun: either
  steady lock screen past 20 s / Home Screen, or logo blink
  again - not guaranteed either way. Proof either way:
  registerAll answered count, unlock line, flashlight (20 s)
  line absence, swap, SpringBoard pid stability.
  GitHub not updated: not a big change.

## v76 full consolidated package (2026-12-21)
- Owner asked for the full file with system included. Built
  `infiniti-ramboot-probe-v76-full-PRIVATE.zip` (4,543,596,886 bytes,
  sha256 `1ba89197d3d03eefb32d51c0dc2160306355bde08b3af629923df5a5c56ffb22`):
  exact v76 config (v70 proven + flashlight_check no-op ret,
  bootargs 337 bytes sb_flashlight=0 sb_delay=5) with kernel,
  loader, probe-loader, hakios-small, board files and all 9 system
  chunks in one fresh folder; no dependence on the old folder.
  All 19 SHA256SUMS entries verified OK before zipping; zip
  integrity test passed. RAM-only, no auto reboot, no flash/wipe.
  Private; GitHub not updated (not a big change).

## Probe v76 full result + v77 Synaptics touch patch (2026-12-21)

- v76 full on device: lock screen steady, time changing, no
  spinner, flashlight exception 0, capture 20/20, SpringBoard
  1 life, mq/rl ticks running, unlock answer 0. Touch does not
  work. Proven cause: board.dts had no touch feature and the
  kernel had no Synaptics driver; input service/backboardd run
  (hakios: input lines, touch detection mode changes) but no
  event reaches /dev/hakios-touch.
- Wiring from the phone DTB: Synaptics S3910 on spi@1a80000
  (qupv3 wrap4 se0), MISO gpio48 MOSI gpio49 CLK gpio50 CS
  gpio51, irq gpio158, reset gpio159, io supply pmh0101_l4
  (L4B_E0, RPMh ldob4), analog supply a PMIC GPIO (pmh0110
  gpio9) the firmware leaves on. Clocks from gcc-kaanapali.c:
  wrap_4 m-ahb 0x23548, s-ahb 0x2354c, wrap4 s0 CBCR 0xa9004,
  vote register 0x52018, votes 25/24/22/23/26.
- v77 (small hash-verified patch into the Desktop
  infiniti-ramboot-probe-v76-full folder, same hakios-small and
  9 system chunks, bootargs unchanged 337 bytes sb_flashlight=0
  sb_delay=5, RAM-only, no auto reboot, flash/wipe none): new
  kernel with board/synaptics.c - Synaptics TCM SPI driver
  reusing geni_spi.h (GENI FIFO, pin function kept as found)
  with GPIO bitbang SPI mode 0 fallback (fts.c pattern),
  reset/irq GPIO, io supply vote, TCM run-application /
  identify / get-application-info / enable-report, custom
  50-byte report (synaptics_report.h) and default 1+11n report
  decode, posts DOWN/MOVE/UP to /dev/hakios-touch, gate
  markers for every link (thread/map/start/avdd/supply/clocks/
  engine/spi/reset/identify/app-info/enable/finger DOWN) plus
  raw message logging. Board feature touch-synaptics +
  touch { } wiring in board/board.dts; driver starts by the
  board feature alone (no bootarg change). Kernel rebuilt
  exit 0 (llvm-23, 19611752 bytes, sha256
  2b7aade406e6530b8ce199327bc35b6547c6d370f409acf140d8fd5253ed95a9;
  strings prove synaptics gate lines). Package
  infiniti-ramboot-probe-v77-patch-PRIVATE.zip (7405090 bytes,
  sha256
  4d814fa005fd7c31b075f830e321611107af747735a57afb18b341e47f9a6bb9);
  apply script hash-verifies every pre-existing file including
  the 9 system chunks and bootargs, replaces only kernel,
  board/board.dts, probe.ps1, SHA256SUMS.txt, refuses on any
  mismatch; all hashes + zip integrity verified locally.
- Screen expectation: lock screen may stay steady and touch/
  swipe may work, Home Screen may appear; lock screen with
  touch still dead is also possible (TCM framing, analog
  supply and report layout unproven on this device) - not
  guaranteed. Proof: synaptics: gate lines, identify part,
  finger DOWN lines, unlock line, swap, SpringBoard pid.
  Device result pending; no flash/wipe.
- GitHub: steady lock screen + spinner gone is a big change,
  but the update was not done in this run (patch first);
  still pending, code/docs only.

## Probe v77 result + v78 touch-isolation patch (2026-12-21)

- v77 on device: logo then black screen. Capture 20/20, RAM-only.
  swap only 4 (layers 0x0 after swap #3/#4 cleared them, same
  initial swaps as v76), vsyncDelivered frozen 620, panel scan
  still 120 Hz, backboardd pid 37 alive, SpringBoard 1 life
  alive (cpu rising) but mqTicks/rlTicks 0 in every sample,
  registerAllTestRecipes answered 0 (not 1), unlock 0.
- Gate68 stack symbolicated (ipsw dyld a2s, local Darwin 27
  cache): early main thread in LaunchServices
  _LSContextInitCommon / __LAUNCH_SERVICES_WAS_ASKED_TO_PERFORM_
  BLOCKING_IO_ON_THE_MAIN_QUEUE__ + NSXPC send; later (#20-#60,
  identical) main thread in BoardServices
  BSXPCServiceConnectionMessage sendSynchronouslyWithError:
  from ActivityKit - a synchronous XPC wait that never returns,
  so the main queue never ran and no lock-screen window/frame
  was created. Same race class as the proven per-boot variance:
  exact v76 config gave both logo blink (mq 0) and steady lock
  screen, so v77's black screen is NOT proven driver-caused;
  v77 bring-up (seconds of bitbang command reads + 80 ms polling
  of 256 bytes) ran through the startup window and may have
  shifted timing - unproven either way.
- Touch controller dead, proven: supply FAIL ldob4 address 0
  (cmd_db at 0x81c60000 matches DTB aop_cmd_db_region; name vs
  mapping vs database not separated - no other cmd_db user is
  proven on infiniti), pins as found function 0 so GENI never
  drove them (driver kept found function), bitbang commands
  0x14/0x20/0x05 all no answer in 1 s, irq gpio158 high
  throughout, polls 2250 messages 0. AVDD (pmh0110 gpio9
  enable2v8) was never switched - "firmware leaves it on" is
  unproven; SPMI arbiter is v8 (chnl_map) and soc.dtsi has no
  channel-map, so no AVDD write was attempted in v78.
  DTB: spi@1a80000 status ok, synaptics nodes disabled,
  hbp_spi okay, vcc_1v8 = pmh0101_l4 (L4B_E0, 1.8 V),
  power-delay-ms 200, reset-active 10, reset-delay 80,
  spi-max-frequency 10 MHz, pinctrl qup4_se0_l0..l3 drive 4 mA.
  pinctrl-kaanapali.c: gpio48-51 funcs [gpio, qup4_se0, ...],
  so qup4_se0 = pin function 1 (fts.c/goodix.c PIN_FUNCTION_SPI).
- v78 (small hash-verified patch into the Desktop
  infiniti-ramboot-probe-v76-full folder, now at v77; same
  board.dts/hakios-small/9 system chunks, bootargs unchanged
  337 bytes sb_flashlight=0 sb_delay=5, RAM-only, no auto
  reboot, flash/wipe none; kernel only): touch bring-up
  deferred 45 s after thread start (out of the SpringBoard
  startup race; lock screen first), GENI pin function 1 set
  (4 mA, bias-disable) with bitbang fallback + reset + identify
  retry in the same run if GENI identify fails, supply gate
  logs cmd_db magic/version/VRM slave counts and every ldo*
  rail name/address and votes the unique b4 rail if the exact
  name misses, DTB power-delay 200 ms before reset release,
  command reads and polling irq-gated (2 s fallback read;
  v77 read 256 bytes by hand every 80 ms regardless).
  Kernel rebuilt exit 0 (llvm-23 via xnu-clang in the assembled
  xnu-12377-hakios tree, synaptics.o recompiled, 19611784
  bytes, sha256
  f04120b5387e1d96afea9b1355e693a9e6a19a44cea93f73477cff6a55382136;
  strings prove gate defer/pin function 1/b4 rail/bitbang
  fallback lines). Package
  infiniti-ramboot-probe-v78-patch-PRIVATE.zip (7405498 bytes,
  sha256
  4fbaca94cf7d572509aa1cabfe3176fc17077709279b8bfe97731da97bf4c87f);
  apply script hash-verifies every pre-existing file including
  the 9 system chunks, board.dts and bootargs, replaces only
  kernel/probe.ps1/SHA256SUMS.txt, refuses on any mismatch;
  all 19 SHA256SUMS entries + zip integrity verified locally.
- Screen expectation: steady lock screen may return; touch may
  work after ~45 s and Home Screen may appear; logo/black or
  lock screen with touch still dead (AVDD/supply name/report
  layout unproven) also possible - not guaranteed. Proof:
  synaptics gate defer/supply rail list/spi/identify/finger
  DOWN lines, mqTicks, registerAll answered, unlock, swap,
  SpringBoard pid. Device result pending; no flash/wipe.
- GitHub: not updated - regression-fix/diagnostic patch, not a
  proven big change (v76-full steady-lock update still pending).

## Probe v78 result + v79 gate79 kernel exit-refusal patch (2026-12-21)

- v78 on device: logo blink. Capture 20/20, platform infiniti,
  bootargs 337 bytes (sb_flashlight=0 sb_delay=5), RAM-only, no
  auto reboot. swap 188, SpringBoard 63 lives (gate70 armed 63,
  REFUSED 0), registerAll answered 0, unlock 0, mq/rl ticks 0,
  flashlight/exception 0. First 3 SB lives died before synaptics
  gate start (line 3037; gate70 armed lines 1166/2336/2540), so
  the blink is NOT touch-driver-caused; bring-up was deferred
  45 s as designed. Touch still dead: supply FAIL ldob4 address
  0, b4 rails 0, no VRM rail name starts "ldo" (124 entries),
  GENI (pin function 1) and bitbang commands both no answer,
  irq high, messages 0. AVDD still never switched (unproven).
- Root cause by elimination, now kernel-proven paths: the kernel
  logs every SIGKILL with sender (kern_sig.c psignal), every
  abort_with_reason and every signal exit with a reason
  (kern_exit.c); no such line names SpringBoard in any blink or
  lock log, gate68 signal/atexit never fired, gate70 exit/_exit
  interposes never fired (cache-internal callers bypass
  interpose), task_terminate refuses BSD tasks. Remaining path:
  SpringBoard exits itself via the clean exit(2) syscall ~1 s
  after its constructor (cycle 6.09 s = sb_delay 5 + ~1.09 s;
  first life longer, LS _LSContextInitCommon unfair-lock wait
  under FBProcess watchdog-policy creation, 12 stack samples in
  lock and blink boots alike). Per-boot race: same config gave
  lock (v70 swap 6964/51 answered, v74 7971/36, v76-full 1 life
  steady) and blink (v71/v72/v75/v76/v78, answered 0); in blink
  boots every life dies between CSProminentTextElementView init
  and registerAllTestRecipes, in lock boots nearly every life
  passes registerAll. Who inside SpringBoard calls exit is
  still unknown - v79 logs the caller.
- v79 (small hash-verified patch into the Desktop
  infiniti-ramboot-probe-v76-full folder, now at v78; same
  board.dts/hakios-small/9 system chunks/probe.ps1, bootargs
  unchanged 337 bytes, RAM-only, no auto reboot, flash/wipe
  none; kernel only): gate79 in bsd/dev/arm/systemcalls.c -
  SpringBoard exit(2) syscall refused in kernel, caller logged
  (rval, pid, tid, slide, lr, frame chain) and the calling
  thread parked instead of ending the process; gate79 marker
  in kern_exit.c exit_with_reason logs every SpringBoard exit
  path (rv/signaled/reason/caller/current proc) if death
  bypasses the exit syscall. Synaptics: supply vote unchanged
  (no guess); every VRM rail name dumped (rail4 + address when
  the name carries '4') so the next version votes from proof.
  Kernel rebuilt exit 0 (llvm-23 via xnu-clang, 19611904 bytes,
  sha256
  32875a2f7248c785a3911930764094d01ceb6fb592ab2bf0d6efb034394906eb;
  strings prove gate79/rail4 lines). Package
  infiniti-ramboot-probe-v79-patch-PRIVATE.zip (7401719 bytes,
  sha256
  e928bba71a20dd9da6ab6b3262764af765cd35e0331929e53fb2b224c385868b);
  apply script hash-verifies every pre-existing file including
  the 9 system chunks, board.dts, probe.ps1 and bootargs,
  replaces only kernel/SHA256SUMS.txt, refuses on any mismatch;
  SHA256SUMS 19 entries verified against the local folder
  (board.dts/probe.ps1 are the v78 hashes, local folder is v76
  state) + zip integrity verified. probe.ps1 unchanged, so
  probe-log.txt first line still says v78; kernel is v79.
- Screen expectation: blink may stop and lock screen may stay
  steady (Home Screen may appear) if the parked exit thread is
  not the main thread; logo stuck also possible if it is -
  not guaranteed. Touch may still be dead (rail name dump this
  run, vote next). Proof: gate79 REFUSED line with caller,
  gate79 exit_with_reason line, registerAll answered, mqTicks,
  unlock, swap, SpringBoard pid stable, synaptics rail names.
  Device result pending; no flash/wipe.
- GitHub: not updated - not a proven big change yet (v76-full
  steady-lock update still pending).

## Probe v79 result + v80 L4B_E0 supply vote patch (2026-12-21)
- v79 on device: lock screen steady, touch/swipe dead. Capture
  20/20, SpringBoard 1 life (pid 32), registerAll answered 1,
  unlock answer 0, mq/rl ticks running, flashlight exception 0.
  gate79 fired 0 times - exit park not triggered, this was a
  lock boot; park remains unproven on a blink boot.
- Touch dead proven: supply FAIL ldob4 (address 0), GENI and
  bitbang commands no answer, irq gpio158 high, messages 0.
  v79 rail dump proved pmh0101_l4 rail name is L4B_E0 at
  0x40800 (DTB vcc_1v8 = L4B_E0). AVDD pmh0110 gpio9 still
  never switched, unproven.
- v80 (small hash-verified patch into v76-full folder at v79,
  kernel only, bootargs 337 bytes unchanged, RAM-only, no auto
  reboot): supply_on votes proven L4B_E0 when ldob4 misses.
  Kernel 19611928 bytes sha256
  e60802a1a1093c43ac0e3a766a03c0547d63371847cd61a30418d2b3c1ee2c01,
  build exit 0, strings verified. Package
  infiniti-ramboot-probe-v80-patch-PRIVATE.zip (7402015 bytes,
  sha256 e261d1e285d6410d4110a34b60af1609cde7860ffab8b587697e3aaed5ae35b9),
  zip integrity + SHA256SUMS verified.
- Screen expectation: lock screen steady, touch/swipe may work
  after ~45 s and Home Screen may appear; touch may still be
  dead if AVDD is off; blink also possible - not guaranteed.
  GitHub not updated (steady-lock big-change update still pending).
- Note (2026-12-21 user spotted): v80 patch is kernel-only, so
  probe.ps1 banner in the folder still says v78. Verified v80
  kernel hash e60802a1... differs from v79 kernel 32875a2f...
  and matches SHA256SUMS. Future patches must also update the
  probe.ps1 banner text to the current version.

## Probe v80 result (2026-12-21)
- v80 on device (owner report + photo): lock screen steady
  (Mon 21 Dec, "Swipe up to open"), no spinner, clock updating,
  flashlight exception gone. Touch/swipe still does not work and
  nothing appears after the lock screen. **Home Screen not
  reached; touch not proven.** Device log for this run was still
  pending when this was written, so the touch-controller state
  under the L4B_E0 vote (and the AVDD question) is unknown.
- GitHub updated to v80 at the owner's request (steady lock
  screen, spinner and flashlight exception gone; touch/Home
  Screen explicitly not proven). Only code/docs published;
  private packages/binaries/logs/firmware stay private.

## Probe v80 log + v81 AVDD switch patch (2026-12-21)
- v80 device log (owner log, via parent task): lock screen steady,
  capture 20/20, SpringBoard 1 life, swap 17,910, registerAll
  answered, unlock answer 0. Touch controller still silent (irq
  high, messages 0) although the L4B_E0 supply vote is proven
  (1800 mV) and clocks/engine/SPI are OK; GENI and bitbang both
  no answer. AVDD (pmh0110 gpio9) was never switched - log said
  "not switched". gate79 fired once, refused an exit, and
  SpringBoard survived. Home Screen/touch still not proven.
- DTB wiring proven from the extracted fdt.dtb: synaptics_tcm
  enable2v8_gpio / synaptics_tcm_hbp synaptics,avdd-gpio =
  <pmh0110 pinctrl@8800, 9, 1>; pmh0110@3 = SPMI slave 3 (bus 0),
  so gpio9 peripheral 0x88 + (9 - 1) = 0x90, PPID 0x390. Pinctrl
  state ts_gpio_avdd_on (in the touch node's pinctrl-0): normal,
  drive-strength 2, input-disable, output-enable, output-high,
  power-source 1. Arbiter v8: core 0xc400000, chnls 0xc900000,
  obsrvr 0xc4c0000, chnl_map 0xc403000; bus-0 spmi@c426000 cnfg
  0xc426000, intr 0xc8c0000, chnl_owner 0xc42a000.
- v81 (small hash-verified patch into the v76-full folder at v80,
  kernel + probe.ps1 banner only, bootargs 337 bytes unchanged
  sb_flashlight=0 sb_delay=5, RAM-only, no auto reboot,
  flash/wipe none): synaptics.c avdd_on() switches pmh0110 gpio9
  on over SPMI before the L4B_E0 vote (ftm5.c register bytes:
  VIN 0x41=1, pull 0x42=5, dig-out 0x45=2, out-src 0x44=0x80,
  mode 0x40=1, en 0x46=0x80), only after owner == this system
  and subtype 0x10..0x13 checks, every write read back, gate avdd
  lines log as-found/write/readback/rt-sts; already-on is logged
  and left alone. board_table.h infiniti spmi now names the v8
  channel_map (0xc403000) and chnl_owner table (0xc42a000) so
  board/spmi.h can map the arbiter. probe.ps1 banner/log updated
  to v81 (was v78). Kernel rebuilt exit 0 (llvm-23 via xnu-clang,
  19611984 bytes, sha256
  02e0b0e99de2d74476bc483149cf677c8afdd26638eddb38aff66bf8f210828d;
  strings prove 13 gate avdd lines, "not switched" gone).
  Package infiniti-ramboot-probe-v81-patch-PRIVATE.zip
  (7408208 bytes, sha256
  69574ebbff13db60e32349ffc778ffa76edbb2312d39d178918c73c18d9aa640);
  apply script hash-verifies every pre-existing file including
  the 9 system chunks and bootargs, replaces only
  kernel/probe.ps1/SHA256SUMS.txt, refuses on any mismatch;
  SHA256SUMS 19 entries verified (board.dts against the v77
  patch copy, the rest against the local folder/patch), zip
  integrity verified after extraction.
- Screen expectation: lock screen may stay steady; if AVDD was
  the blocker, touch/swipe may work after ~45 s and Home Screen
  may appear; touch still dead (AVDD already on, or another
  blocker) or logo blink also possible - not guaranteed.
  Proof: gate avdd OK line, identify answer, irq/messages,
  finger DOWN, unlock answer, swap, SpringBoard pid.
  Device result pending; no flash/wipe.
- GitHub: not updated - not a proven big change yet.

## Probe v81 result + v82 avdd strcmp NULL-check patch (2026-12-21)
- v81 on device (owner log, via parent task): lock screen steady
  (swap fb-state #2 507, registerAll answered, unlock answer 0),
  synaptics gate start/defer 45 s, then right after the gate avdd
  arbiter line (version 0x80000001, channel 522, owner 0) a kernel
  panic: data abort pc=0xfffffff00755a9e0 (_strcmp+0x10,
  ldrb [x0], x0=0), lr=0xfffffff00760bd10 (_avdd_read+0xf0).
  The coloured bar on screen is a frozen-frame artifact of the
  panic, not a proven separate display bug. Home Screen/touch
  still not proven.
- Cause proven in source: synaptics.c avdd_read/avdd_write retry
  loops ran `strcmp(problem, SPMI_SAYS_DROPPED)==0` with no NULL
  check; a successful SPMI read/write returns NULL, so the next
  loop check strcmp()ed NULL and panicked. The first SPMI read
  had therefore succeeded; the AVDD switch/read-back was never
  reached and the touch controller's answer is still unproven.
- v82 (small hash-verified patch into the v76-full folder at v81,
  kernel + probe.ps1 banner v82 only, bootargs 337 bytes
  unchanged sb_flashlight=0 sb_delay=5, RAM-only, no auto
  reboot, flash/wipe none): both retry loops now check
  `problem != NULL && strcmp(...)==0` (camera.c/torch.c pattern).
  Same defect class audited across bsd/dev/board: camera.c,
  torch.c, ddr.c, goodix.c already NULL-guard their problem
  strcmp, sm7150_rpmh.c guards !res; synaptics.c held the only
  two unguarded sites. Kernel rebuilt exit 0 (llvm-23 via
  xnu-clang, make build, synaptics.o recompiled, Mach-O arm64,
  19611984 bytes, sha256
  6c6d69e7933488a769717bdbc1b6f004fc327eb61a6d0f4efd165d6d1735e3f9;
  strings prove 13 gate avdd lines; disassembly of _avdd_read
  proves cbnz NULL check before the retry strcmp). Package
  infiniti-ramboot-probe-v82-patch-PRIVATE.zip (7408460 bytes,
  sha256
  0b0279220fdf4cf586ce256964dbdef68d753bb28871faf66fcdd6a43a24a582);
  apply script hash-verifies every pre-existing file including
  the 9 system chunks and bootargs (337 bytes), replaceable
  hashes now include the v81 kernel/probe.ps1/SHA256SUMS, replaces
  only kernel/probe.ps1/SHA256SUMS.txt, refuses on any mismatch;
  SHA256SUMS 19 entries verified (board.dts against the v77
  patch copy, the rest against the local folder/patch), zip
  integrity + extraction hashes verified.
- Screen expectation: lock screen may stay steady past the 45 s
  defer without this panic; if AVDD then switches and was the
  blocker, touch/swipe may work and Home Screen may appear;
  touch still dead (AVDD already on, write refused, or another
  blocker) or logo blink also possible - not guaranteed. Proof:
  gate avdd as-found/write/read-back/OK lines, identify answer,
  irq/messages, finger DOWN, unlock answer, swap, SpringBoard
  pid. Device result pending; no flash/wipe.
- GitHub: not updated - not a proven big change yet.

## Probe v82 result + v83 AVDD subtype-range patch (2026-12-21)
- v82 on device (owner log, via parent task): lock screen steady,
  touch dead (messages 0, irq high, GENI/bitbang no answer).
  Supply L4B_E0 vote OK (1800 mV), but the AVDD check stopped:
  `gate avdd FAIL: subtype 0x15 is not an LV/MV GPIO
  (0x10..0x13); AVDD not switched`. Home Screen/touch still not
  proven.
- Cause: our subtype range was too narrow. Linux
  pinctrl-spmi-gpio: 0x14 = LV_VIN2_CLK, 0x15 = MV_VIN3_CLK,
  same LV/MV register layout, so subtype 0x15 on pmh0110 gpio9
  is a valid LV/MV GPIO and the AVDD switch was never attempted.
- v83 (small hash-verified patch into the v76-full folder at v82,
  kernel + probe.ps1 banner v83 only, bootargs 337 bytes
  unchanged sb_flashlight=0 sb_delay=5, RAM-only, no auto
  reboot, flash/wipe none): synaptics.c subtype check
  0x10..0x13 -> 0x10..0x15, comment/message name
  0x15 = MV_VIN3_CLK; AVDD switch path unchanged (owner check,
  every write read back, gate avdd log). read_message() now
  always logs unframed raw bytes (log_raw cap 10), so a silent
  wire is distinguishable from an unrecognised framing.
  bt_uart.c/cs35l41.c untouched. Kernel rebuilt exit 0
  (llvm-23 via xnu-clang, make build, synaptics.o recompiled,
  Mach-O arm64, 19611984 bytes, sha256
  8e32631aeed5d3a25189a26895aafeb61b1a9fb2feb63d14b0a37698292f35b1;
  strings prove the 0x10..0x15/MV_VIN3_CLK gate avdd line and
  the old 0x10..0x13 line is gone; disassembly of synaptics.o
  proves the range check, sub w8,w22,#0x16 / cmn w8,#0x6 / b.hs
  past the FAIL, and read_message's unframed log_raw path capped
  by cmp w9,#0x9 / b.hi). Package
  infiniti-ramboot-probe-v83-patch-PRIVATE.zip (7408525 bytes,
  sha256
  155ce2435a177baf7bcaa54fb97c76b2f05811a66ad4198ece2fc84a04bb7de0);
  apply script hash-verifies every pre-existing file including
  the 9 system chunks and bootargs (337 bytes), replaceable
  hashes now include the v82 kernel/probe.ps1/SHA256SUMS,
  replaces only kernel/probe.ps1/SHA256SUMS.txt, refuses on any
  mismatch, prints "Patch applied OK: folder is now v83";
  SHA256SUMS 19 entries (only kernel/probe.ps1 lines changed
  from v82, bootargs hash unchanged).
- Screen expectation: lock screen may stay steady; if AVDD now
  switches and was the blocker, touch/swipe may work after the
  ~45 s defer and Home Screen may appear; touch still dead
  (another blocker) or logo blink also possible - not
  guaranteed. Proof: gate avdd as-found/write/read-back/OK
  lines, unframed raw lines, identify answer, irq/messages,
  finger DOWN, unlock answer, swap, SpringBoard pid. Device
  result pending; no flash/wipe.
- GitHub: not updated - not a proven big change yet.

## Probe v83 result + v84 consolidated touch-gate patch (2026-12-21)
- v83 on device (owner logs): lock screen steady, capture 20/20,
  swap fb-state#20 13562, registerAll answered, unlock answer 0,
  no panic, gate79 not fired. AVDD proven switched: as-found
  subtype 0x15, 6 writes read back, "gate avdd OK pmh0110 gpio9
  switched output high rt-sts 0". Supply L4B_E0 1800 mV OK;
  clocks (vote 0x7c00000, source 19200000 Hz), engine (fw 0x102,
  ready) and GENI SPI (pin function 1) all OK in the log. Yet
  identify FAIL on GENI and bitbang, commands 0x14/0x20/0x05 no
  answer in 1 s, irq gpio158 high throughout, messages 0, polls
  105, unframed raw[256] all 0x00 (10 capped). Pins as found:
  SPI cfg 0x801 each, int/reset 0x1; reset pulsed low 10 ms.
  Home Screen/touch still not proven. Buttons: no buttons: lines
  in the log (buttons driver needs buttons=1, bootargs unchanged).
- DTB re-check: enabled path is /soc/synaptics@0 (synaptics-tcm)
  on hbp_spi@0 (oplus,hbp_spi_bus, okay, 19 MHz, bus,spi-mode 0,
  rx/tx-dummy 0, spi-cs-setup 50); power,vddi = pmh0101_l4
  1800 mV only, AVDD = pmh0110 gpio9 (ts_avdd_on: normal,
  drive 2, input-disable, output-enable, output-high,
  power-source 1). No other touch supply/enable GPIO in the DTB.
  SPI pinctrl qup4_se0_l0..l3 drive 4 bias-disable; irq drive 8
  bias-pull-up input-enable; reset drive 8 bias-disable
  output-high (active) / output-low (idle). Reference
  syna_tcm2_platform_spi.c: reads clock out 0xff dummy bytes
  (v77-v83 sent 0x00), reset defaults 20/200 ms.
- v84 (small hash-verified patch into the v76-full folder at v83,
  kernel + probe.ps1 banner v84 only, bootargs 337 bytes unchanged
  sb_flashlight=0 sb_delay=5, RAM-only, no auto reboot,
  flash/wipe none): every remaining plausible gate in one run -
  0xff read dummy; SPI pins keep as-found cfg bit 11 (firmware
  left 0x801, gpio_configure cleared bit 11 since v77; input-
  enable candidate on this TLMM, unproven) with cfg read-back
  logged; reset bias-disable per DT; MISO/IRQ pull probe (does
  the controller drive the lines or follow our pull?); identify
  also as command 0x02 and after long reset 20/200 ms; if still
  silent, AVDD VIN back to as-found 2 (DT power-source is 1) for
  one identify retry, restored to 1 if it also fails - no guessed
  voltage, only the firmware's own value; GENI register dump,
  miso-during-write bytes, irq-low tick count, buttons marker.
  Kernel rebuilt exit 0 (xnu-clang via env.sh xnumake,
  synaptics.o recompiled, Mach-O arm64, 19612304 bytes, sha256
  ef418973ee1cce3039398fad41a979f586a0a9871e1e8d4d6875edf90c8d1ed5;
  strings prove gate probe/buttons/as-found-VIN lines;
  disassembly of synaptics.o proves the 0xff dummy fill and cfg
  values 0x844 (GENI) / 0x801 (probe pull-down) with bit 11).
  Package infiniti-ramboot-probe-v84-patch-PRIVATE.zip (7410247
  bytes, sha256
  89c1e5b6be457c94dad5fb37258e10aa259483dca29c8c4372848954d4c623c5);
  apply script hash-verifies every pre-existing file including
  the 9 system chunks and bootargs (337 bytes), replaceable
  hashes include v83 kernel/probe.ps1/SHA256SUMS, replaces only
  kernel/probe.ps1/SHA256SUMS.txt, refuses on any mismatch,
  prints "Patch applied OK: folder is now v84"; SHA256SUMS 19
  entries verified against the local folder (board.dts against
  the v77 patch copy), zip integrity + in-zip hashes verified.
- Screen expectation: lock screen may stay steady; if one of
  these gates was the blocker, touch/swipe may work after the
  ~45 s defer and Home Screen may appear; touch still dead (the
  gate probe line then proves whether the controller drives
  MISO/IRQ at all) or logo blink also possible - not guaranteed.
  Proof: pins geni/bitbang cfg, gate probe, gate identify
  OK/FAIL, unframed raw, irq/messages, finger DOWN, unlock,
  swap, SpringBoard pid. Device result pending; no flash/wipe.
- GitHub: not updated - not a proven big change yet.

## Probe v84 result + v85 output-enable patch (2026-12-21)
- v84 on device: lock screen, spinner a few times, then lock
  screen steady; touch/button dead. SpringBoard crashed signal
  10 in first 4 lives (spinner), 5th life steady, swap 12670.
  Touch identify FAIL GENI+bitbang, irq high, messages 0.
- Cause: our bug - bitbang CLK/MOSI output=false (cfg 0x800),
  gpio_set only writes level, so clock/data never reached the
  controller. GENI MOSI/CLK/CS also lacked output enable.
- v85 (small patch into v76-full at v84, kernel+banner v85,
  bootargs 337 bytes, RAM-only, no auto reboot): CLK/MOSI/CS
  output enable cfg 0xa00, MISO input; GENI cfg 0xa44/0x844;
  gate v85 marker. Kernel 19612304 bytes sha256
  4a5705d7a6e725d28a5f537d70d82c9a0352be9021c5b8996c24590df17fe9e9.
  Package infiniti-ramboot-probe-v85-patch-PRIVATE.zip
  (7408928 bytes, sha256
  a6d16642540b676375314ac8165f83608abfe7be502660a4dfe729f528383231),
  hash-verified apply, zip integrity verified.
- Screen expectation: lock screen may stay, spinner may recur;
  touch/swipe may work after ~45s, Home Screen may appear,
  not guaranteed. GitHub not updated (not big change yet).

## Probe v85 result + v86 gate86 crash-diagnostic patch (2026-12-21)
- v85 on device: coloured bar, lock screen did not come,
  swapsShown 0, SpringBoard 16 lives dying signal 10 in libobjc
  realizeClassWithoutSwift, FAR inside the dyld cache but its
  page not mapped; per-boot race, v85 output-enable not the
  cause. Touch still dead, identify FAIL. Home Screen not reached.
- v86 (small hash-verified patch into v76-full folder at v85,
  kernel + probe.ps1 banner v86 only, bootargs 337 bytes
  unchanged, RAM-only, no auto reboot, flash/wipe none):
  diagnostic only, no timing/lock change, v85 touch output
  enable kept. hk_crash_report (osfmk/arm64/loader_return.c)
  now logs gate86 for SpringBoard crashes: dfsc/wnr from ESR
  plus copyin 8-byte read of FAR and PC pages (err/val) on the
  dying thread, same copyin path as the existing frame chain -
  success means mapped (faulted in if needed), EFAULT means no
  readable mapping at crash time. Kernel rebuilt exit 0
  (env.sh xnumake replica, loader_return.o recompiled, Mach-O
  arm64, 19612304 bytes, sha256
  4eefa995d9ca5a1e4139cd6175a96bc110baae8f23547496c439a8d974c7f809;
  strings prove gate86 + gate v85 lines; disassembly of
  _hk_crash_report proves strncmp 16, far&~7 mask, copyin 8).
  Package infiniti-ramboot-probe-v86-patch-PRIVATE.zip
  (7410500 bytes, sha256
  b1068866492e773101b7c5d62e5072dc2e82706830a285d59e38aead423067e6);
  apply script (copied from v85, stale v83->v84 log line fixed)
  hash-verifies every pre-existing file including the 9 system
  chunks and bootargs, replaceable hashes include v85
  kernel/probe.ps1/SHA256SUMS, replaces only
  kernel/probe.ps1/SHA256SUMS.txt, refuses on any mismatch,
  prints "Patch applied OK: folder is now v86"; SHA256SUMS 19
  entries, zip integrity + extraction hashes verified.
- Screen expectation: diagnostic only, screen most likely same
  as v85 (coloured bar/logo, swapsShown 0); per-boot race may
  still give a steady lock screen, Home Screen not expected
  from this patch - not guaranteed. Proof: gate86 line
  (farRead/pcRead err+val, dfsc/wnr), swapsShown, SpringBoard
  lives, identify. Device result pending; no flash/wipe.
- GitHub: not updated - not a proven big change.

## Probe v86 result + v87 eGPIO-enable + gate87 patch (2026-12-21)
- v86 on device (owner log log-22b2cef5.txt, capture 9/20): coloured
  bar, swapsShown 0, system-wide signal 10 crash 170 in 15 processes,
  gate86 farRead err14, pcRead ok. Not memory pressure (2.44 GB free).
  SIGBUS means the vm_map entry exists but vm_fault failed -
  PROTECTION_FAILURE or MEMORY_ERROR, which one unknown. Touch
  identify still FAIL. Home Screen/touch not proven.
- Touch cause proven: TLMM eGPIO enable bit12 was never set. SPI pins
  as-found 0x801 (bit11 egpio_present=1, bit12 enable=0, remote-owned),
  GENI cfg 0xa44/0x844, bitbang 0xa00/0x800 - bit12 always 0, so
  CLK/MOSI/CS/MISO never reached the pad. Linux pinctrl-kaanapali:
  egpio_enable=12, egpio_present=11, oe_bit=9.
- v87 (small hash-verified patch into the v76-full folder at v86,
  kernel + probe.ps1 banner v87 only, bootargs 337 bytes unchanged,
  RAM-only, no auto reboot, flash/wipe none): synaptics-local
  pin_configure_egpio reads cfg, sets bit12 when bit11 present (bit13
  clear), logs cfg before/after (gate v87); tlmm.h generic unchanged.
  Attempts in one run: (a) GENI+eGPIO+OE=1 cfg miso 0x1844
  mosi/clk/cs 0x1a44; (b) bitbang+eGPIO+OE=1 drive 4 mA, CS
  setup/hold 60 us, cfg miso 0x1800 rest 0x1a40; (c) GENI+eGPIO+OE=0
  cfg 0x1844 all pins. Power order per reference: VDDI vote first,
  then AVDD, 200 ms settle, reset held low. Identify: pending drain,
  IDENTIFY 0x02, on status RUN_APPLICATION 0x14, IDENTIFY again; a
  status no longer ends the wait for the identify message. Crash
  diagnostic only: sleh.c handle_user_abort logs gate87 for the first
  20 vm_fault failures (result, fault_addr, fault_type, pid/comm, pc);
  vm_shared_region_pager.c data_request failure logs gate87
  retval+offset+length (first 20). No timing/lock/mapping change.
  Kernel rebuilt exit 0 (env.sh xnumake replica, synaptics.o/sleh.o/
  vm_shared_region_pager.o recompiled, Mach-O arm64, 19612456 bytes,
  sha256
  92b82be2b309b93cd102685dd6fb76d7ae5cb382565a972f7b22e6ef48c673a4;
  strings prove gate v87 attempt a/b/c + gate87 vm_fault/pager lines,
  gate v85 line gone; disassembly of synaptics.o proves _geni_pins
  mov #0x1844 / tst #0x800 / orr #0x1800 (mosi/clk/cs 0x1a44 OE=1,
  0x1844 OE=0), _bitbang_init mov #0x1a40 and miso and #0x1800,
  _bitbang_transfer CS sleep 60 us twice). Package
  infiniti-ramboot-probe-v87-patch-PRIVATE.zip (7410721 bytes, sha256
  71cdc2cca7e609ab20cd66e563b3c2f3029e59a82c3a307f44c897fbcd319599);
  apply script hash-verifies every pre-existing file including the
  9 system chunks and bootargs (337 bytes), replaceable hashes now
  include the v86 kernel/probe.ps1/SHA256SUMS, replaces only
  kernel/probe.ps1/SHA256SUMS.txt, refuses on any mismatch, prints
  "Patch applied OK: folder is now v87"; SHA256SUMS 19 entries
  verified (only kernel/probe.ps1 lines changed from v86; board.dts
  against the v77 patch copy, the rest against the local v76-full
  folder, bootargs 337 bytes), zip integrity + extraction hashes
  verified.
- Screen expectation: if eGPIO enable was the touch gate, lock
  screen may come and touch/swipe may work after the ~45 s defer,
  Home Screen may appear if SpringBoard stays up; coloured bar/logo
  blink may also recur (crash race not fixed, diagnostic only) - not
  guaranteed. Proof: gate v87 cfg before/after + attempt a/b/c lines,
  gate identify OK/FAIL, irq/messages, finger DOWN, unlock, swap,
  gate87 vm_fault result/pager retval. Device result pending; no
  flash/wipe.
- GitHub: not updated - not a proven big change yet.

## Probe v87 result + v88 identify-gate patch (2026-12-21)
- v87 on device (owner logs log-52d59f15.txt +
  probe-log-9cd03cb6.txt, capture 20/20): lock screen steady,
  spinner none, time changing, swapsShown 13570 (fb-state #20),
  signal 10 crash 0. Touch/button dead; touch reports 0,
  posted 0, irq low stuck, messages 456.
- Touch cause proven - our bug, not the controller: on attempt
  (a) GENI+egpio+oe1 the controller answered. Drain pending
  code 0x10, 28 bytes, raw a5 10 1c 00 01 01 53 33 39 31 30
  56 41 30 41 30 = "S3910VA0A0"; IDENTIFY 0x2 answered code
  0x1, 28 payload bytes, same S3910 payload; then code 0x11,
  43 payload bytes repeatedly (a5 11 2b 00 00...), 417 of them
  plus 20 of 31 bytes. Identify only accepted code 0x10 from
  command_wait ("status 0x1, still waiting for identify"), so
  success was called FAIL: bitbang/oe0/long-reset/VIN attempts
  ran, pins were left in bitbang cfg, app-info 0x20 and enable
  0x5 went out on the dead transport (miso 00, no answer), and
  polling was GENI over bitbang pins. Home Screen/touch still
  not proven; lock-screen baseline is the v87 state to keep.
- v88 (small hash-verified patch into the v76-full folder at
  v87, kernel + probe.ps1 banner v88 only, bootargs 337 bytes
  unchanged, RAM-only, no auto reboot, flash/wipe none; no
  timing/config/defer/power change): code 0x01 with a >=24-byte
  identify payload and a drained 0x10/0x01 both count as
  identify OK and stop every further attempt/reset/VIN change;
  app-info 0x20, enable 0x5 and polling stay on the same
  transport and pin mux that identified (fail path restores
  GENI egpio oe1 pins/transport instead of GENI polling over
  bitbang pins). Code 0x11 reports met while waiting for a
  command answer are decoded, not discarded. The 43-byte
  report matched neither existing layout (custom 50, default
  1+11n), so it is decoded with validated candidate layouts
  strictest first - (1) 1 header + 7x6 (class/id,x16,y16,z),
  (2) 8 header + 7x5 custom, (3) 3 header + 10x4 (class/id,
  12-bit x/y); a non-zero frame a candidate reads as empty is
  rejected for that candidate, only an all-zero frame posts
  UP as empty; DOWN/MOVE/UP post through post_contacts.
  Full raw of the first and first non-zero touch reports and
  of the app-info answer is logged (gate v88, capped) so the
  true 43-byte layout is provable from the next log either
  way. Kernel rebuilt exit 0 (env.sh xnumake replica,
  synaptics.o recompiled, Mach-O arm64, 19628960 bytes,
  sha256
  5244100deddbcf075f1b06d0bf27025b538efd7cbdb7e9ba775ebdbd1dbedf3e;
  strings prove 7 gate v88 lines; disassembly of synaptics.o
  proves cmp #0x11/#0x10 in command_wait/drain and cmp #0x2b
  (43) in handle_touch). Package
  infiniti-ramboot-probe-v88-patch-PRIVATE.zip (7413386 bytes,
  sha256
  2faffa6a5c4b2fb4e2936582d04a5008b776bb623b5dfc898b5faa0578c38497);
  apply script hash-verifies every pre-existing file including
  the 9 system chunks and bootargs (337 bytes), replaceable
  hashes now include the v87 kernel/probe.ps1/SHA256SUMS,
  replaces only kernel/probe.ps1/SHA256SUMS.txt, refuses on
  any mismatch, prints "Patch applied OK: folder is now v88";
  SHA256SUMS 19 entries verified (only kernel/probe.ps1 lines
  changed from v87; board.dts against the v77 patch copy, the
  rest against the local v76-full folder/patch), zip
  integrity + extraction hashes verified.
- Screen expectation: lock screen may stay steady as v87;
  after the ~45 s defer touch/swipe may work and Home Screen
  may appear if the 43-byte layout candidate is right; touch
  still dead (layout unproven - gate v88 raw then proves it)
  or logo blink also possible - not guaranteed. Proof: gate
  v88 drain/command identify OK, gate app-info/enable on GENI,
  gate v88 touch layout/raw, finger DOWN, posted, unlock,
  swap, SpringBoard pid. Device result pending; no flash/wipe.
- GitHub: not updated - touch not proven yet, not a big change.

## Probe v88 result (2026-12-21)
- v88 on device (owner log log-7514833a.txt, capture 20/20):
  lock screen steady, swapsShown 10642. Identify OK
  S3910VA0A0, app-info max 12719x27719, enable OK, touch
  reports 2428, undecodable 1560, posted 1056. Touch worked
  but scrambled: candidate-layout decoding posted garbage
  coordinates (e.g. 31015,21188 and 50299,53308, many fake
  fingers at once), because the 43-byte report's real layout
  is none of the v88 candidates (first non-zero raw:
  payload[0..30] zero, then 10 06 19 c1 6b 09 80 00 00 02
  00 84). Home Screen not reached.
- Video evidence (owner video
  da520c4a969626f06fdd190e6bb8964aa6e476266e8f06225a345de8a1e55b38.mp4):
  swiping on the lock screen opens search/keyboard and
  control center with scrambled coordinates - touch events
  reach SpringBoard and open UI; only the coordinates are
  garbage. Orientation inversion is not proven; the layout
  is the problem.
- Fix plan unchanged for v89: read the firmware
  touch-report-config (GET 0x25), set the reference default
  config (SET 0x26), verify by read-back, decode with one
  generic config parser (firmware config as fallback), no
  orientation change, no candidate-layout posting.
- GitHub: not updated yet - parent handles the push.

## Probe v89 touch report-config patch (2026-12-21)
- v89 (small hash-verified patch into the v76-full folder at
  v88, kernel + probe.ps1 banner v89 only, bootargs 337 bytes
  unchanged, RAM-only, no auto reboot, flash/wipe none; no
  timing/config/defer/power/orientation change): before
  enabling touch, GET touch-report-config 0x25 (logged gate
  v89), SET the reference default config 0x26
  (FOREACH_ACTIVE_OBJECT, index 4, classification 4, x 16,
  y 16, z 8, x-width 12, y-width 12, FOREACH_END, END),
  read back GET 0x25 and verify byte for byte; the verified
  default is the parser config, on any SET/verify failure
  the firmware config from the first GET is the parser
  config instead. One generic config parser decodes every
  report (validated: id < 10, x/y within panel, no duplicate
  id, classification 0 = lift); the v88 candidate-layout
  posting is removed, and with no known config reports are
  raw-logged only, nothing posted. Kernel rebuilt exit 0
  (env.sh xnumake replica, synaptics.o recompiled, Mach-O
  arm64, 19629224 bytes, sha256
  aede82c9ae6e5bc2268398dd7014910255a0b5c000d7b3790805fe6ce379f45e;
  strings prove 14 gate v89 lines - get/set/verify config,
  parser fallback/unknown, first decoded finger; gate v88
  identify lines kept). Package
  infiniti-ramboot-probe-v89-patch-PRIVATE.zip (7414130
  bytes, sha256
  0bb6bcf68265c06ff272ddaa1e62070b996be485b0212505115d35bbb54838d6);
  apply script hash-verifies every pre-existing file including
  the 9 system chunks and bootargs (337 bytes), replaceable
  hashes now include the v88 kernel/probe.ps1/SHA256SUMS,
  replaces only kernel/probe.ps1/SHA256SUMS.txt, refuses on
  any mismatch, prints "Patch applied OK: folder is now v89";
  SHA256SUMS 19 entries verified (only kernel/probe.ps1 lines
  changed from v88; board.dts against the v77 patch copy, the
  rest against the local v76-full folder), zip integrity +
  in-zip hashes verified.
- Screen expectation: lock screen may stay steady as v88;
  after the ~45 s defer touch/swipe may work with correct
  coordinates and Home Screen may appear if config set/verify
  works on device; touch still scrambled/dead (config path
  unproven) or logo blink also possible - not guaranteed.
  Proof: gate v89 get/set/verify config, parser config,
  first decoded finger, finger DOWN, posted, unlock, swap,
  SpringBoard pid. Device result pending; no flash/wipe.
- GitHub: not updated - parent handles the push.

## Probe v89 result (2026-12-21)
- v89 on device: Apple logo stuck, capture 20/20, swapsShown
  50, SpringBoard 16 lives signal 10 far 0 pc 18f75cde4 -
  crash began before touch bring-up (per-boot race, as
  v85/v86; v87/v88 lock screen was steady). Home Screen not
  reached.
- Touch still proved the config path: identify OK
  S3910VA0A0, app-info max 12719x27719, GET config 128
  bytes with an invalid firmware config (10 08 c6 30 c7 c0
  01 06...), SET default 17 bytes answered code 0x1, verify
  read-back 128 bytes: 01 06 04 07 04 08 10 09 10 0a 08 0b
  0c 0c 0c 03 00 0c 0c cb 20 03... - the first 17 bytes
  match the default config exactly, so SET succeeded; the
  controller returns a fixed 128-byte buffer with a
  non-zero stale tail past CFG_END. But v89 verify demanded
  len == 17, called it a mismatch, and the parser config
  stayed unknown (config_layout_parse rejected the stale
  tail), so no report would ever post. Touch reports 0,
  posted 0.
- GitHub: not updated - not a proven big change.

## Probe v90 touch config verify patch (2026-12-21)
- v90 (small hash-verified patch into the v76-full folder at
  v89, kernel + probe.ps1 banner v90 only, bootargs 337
  bytes unchanged, RAM-only, no auto reboot, flash/wipe
  none; no timing/power/defer/bootargs change, v88 baseline
  intact): synaptics.c only - (1) verify read-back accepts
  len >= sizeof(default_config) with the first 17 bytes
  matching the default config (parser config = default,
  gate v90 log); (2) config_layout_parse ignores whatever
  follows CFG_END (fixed 128-byte buffer proven on v89), so
  a verify-got fallback config is valid too. Kernel rebuilt
  exit 0 (env.sh xnumake replica, XNU_CLANG_DIR
  /usr/lib/llvm-23/bin, synaptics.o recompiled, Mach-O
  arm64, 19629224 bytes, sha256
  9250f724b16421a5c18bc087e41ce51521e4f3d459f20e30a7a21730109755d2;
  strings prove 2 gate v90 lines - verify OK/mismatch;
  gate v89 lines kept; build log v90-build.log). Package
  infiniti-ramboot-probe-v90-patch-PRIVATE.zip (7414071
  bytes, sha256
  01c055c27fb24a3b44b7d4275d1f198ba5cd173b1cf252f5ba35ae04d72c0dd5);
  apply script hash-verifies every pre-existing file
  including the 9 system chunks and bootargs (337 bytes),
  replaceable hashes now include the v89
  kernel/probe.ps1/SHA256SUMS, replaces only
  kernel/probe.ps1/SHA256SUMS.txt, refuses on any mismatch,
  prints "Patch applied OK: folder is now v90"; SHA256SUMS
  19 entries verified (only kernel/probe.ps1 lines changed
  from v89; board.dts against the v77 patch copy, the rest
  against the local v76-full folder), zip integrity +
  extraction hashes verified (extracted tree identical).
- Screen expectation: lock screen may return steady as
  v87/v88, or logo blink/stuck (per-boot race, as v89);
  after the ~45 s defer touch/swipe may work with correct
  coordinates and Home Screen may appear if the boot wins
  the race; touch still dead also possible - not
  guaranteed. Proof: gate v90 verify config OK, first
  decoded finger, finger DOWN, posted, unlock, swap,
  SpringBoard pid. Device result pending; no flash/wipe.
- GitHub: not updated - not a proven big change.

## Probe v90 result + v91 diagnostic plan (2026-12-21)
- v90 on device (owner logs probe-log-c978e55a.txt capture 20/20
  banner v90 + log-d7940120.txt): steady lock-screen baseline -
  swapsShown 14860 (fb-state #20, line 7278), SpringBoard pid 32
  one life, no SpringBoard crash; signal 10 lines are one
  backboardd[37] crash early (lines 736/744), backboardd[123]
  then ran the display. Touch config gate fixed: gate v90 verify
  config OK (line 2688, parser config = default), identify OK
  S3910VA0A0, enable OK (line 2693), touch reports 1705,
  undecodable 0, posted 1200, finger 0 DOWN 76 times, DOWN
  x 1483-54565, y 13076-65272 (normalized 0-65535, plausible,
  not garbage). First gesture DOWN 31574,65225 with moves up
  (y 65111, 64925, 64700) was read by the backboardd input
  thread (hakios: input: sample type 1/2, lines 2729-2739;
  inject.c logs only the first 4 samples, count < 4, so later
  gestures leave no sample lines). Buttons bootarg absent
  (line 2694). Home Screen not proven in the log.
- Unlock line proven in source, not a swipe marker:
  "hakios: unlock: asked, answer 0" (once, line 1964, before
  synaptics gate start line 2494) is libhakios-sb unlock() in
  inject_sb.c: SBLockScreenManager unlockUIFromSource:24
  withOptions:nil returned NO. It is called by a dispatch_after
  10 s auto-unlock in SpringBoard init (unless autounlock=0)
  and by the com.hakios.unlock Darwin notification - a swipe up
  never calls it and logs nothing there, so no second unlock
  line after touch proves nothing about the swipe. Why the
  early auto-unlock returns NO is unproven (cover sheet /
  authentication state at 10 s unknown). libhakios-sb lives in
  the system chunks, so a small kernel+probe.ps1 patch cannot
  change or re-ask it; bootargs stay 337 bytes.
- Remaining gate unproven: whether a full swipe-up gesture
  (DOWN at bottom edge, MOVE up, UP) is posted by the kernel,
  read from /dev/hakios-touch, and recognized by SpringBoard.
  Kernel logs only DOWN today; MOVE/UP are silent, and the
  userspace sample log caps at 4. No proven fix yet, so v91
  is planned diagnostic-only, kernel side: (1) synaptics.c
  post_contacts gesture summary per completed gesture (gate
  v91: start/end, dx/dy, moves, duration ms, swipe-up /
  swipe-down / tap / drag kind, bottom-edge start flag) plus
  gesture counters in the periodic summary; (2) input.c queue
  proof (gate v91: reader pid on open, DOWN/UP samples read
  with read total and queue depth, dropped-oldest counter).
  Baseline unchanged: v88-v90 lock screen + touch config path,
  defer/power/timing/bootargs untouched, banner v91, RAM-only,
  no auto reboot, small hash-verified patch into v76-full.
  Screen may not change at all (diagnostic only) - not
  guaranteed. SpringBoard lock/unlock state and unlock
  ask/answer cannot be logged from the kernel in a small
  patch; photo/video plus gate62/fb-state remain that proof.
- v91 build/package NOT done yet: an execution-risk security
  notice on the source-tree tool result stopped kernel
  rebuild/packaging pending explicit user go-ahead to build
  in that tree. No source edited, no patch zip made.
- GitHub: not updated. Touch with plausible coordinates is
  progress, but Home Screen is unproven and v91 is diagnostic
  only, so this is not yet a proven big change to publish.

## Probe v91 diagnostic patch (2026-12-21)
- v91 built and packaged after the owner's explicit go-ahead
  (supersedes the "v91 build/package NOT done yet" note above):
  small hash-verified patch into the v76-full folder at v90,
  kernel + probe.ps1 banner v91 only, bootargs 337 bytes
  unchanged, RAM-only, no auto reboot, flash/wipe none;
  diagnostic only, baseline untouched - no touch config, defer,
  power or timing change, posting/queue behaviour unchanged.
  synaptics.c: post_contacts tracks each contact's start, MOVE
  count and start time; on lift one gate v91 gesture summary
  (start/end, dx/dy, moves, duration ms, swipe-up / swipe-down /
  tap / drag kind - swipe |dy| >= 8000 and |dy| > |dx|, tap
  |dx|,|dy| < 2000, else drag - and bottom-edge start flag,
  start y >= 58982, the bottom tenth of normalized 0-65535),
  capped at 128 lines, plus gesture counters (total, per kind,
  bottom-edge, logged) in the periodic summary. input.c: queue
  proof counters under touch_lock (posted, dropped-oldest, read
  total with DOWN/UP apart); gate v91 reader pid logged on read
  open (root and non-root), and one capped (128) gate v91 queue
  proof line per read batch carrying a DOWN or UP (plus every
  512th sample read) with batch down/up, read totals, posted,
  queue depth and dropped-oldest.
- Kernel rebuilt exit 0 (env.sh xnumake replica, XNU_CLANG_DIR
  /usr/lib/llvm-23/bin, input.o and synaptics.o recompiled,
  Mach-O arm64, 19629552 bytes, sha256
  192c45cf4dbb0201f01cf8fac807aa809dca99f31b1603a333610b11fb7edda4;
  strings prove 5 gate v91 lines - gesture, gestures summary,
  queue proof, reader pid x2 - and the 2 gate v90 lines kept;
  disassembly of synaptics.o/input.o proves the 128 caps
  (cmp #0x80) and tap threshold 2000; build log v91-build.log).
  Package infiniti-ramboot-probe-v91-patch-PRIVATE.zip (7416909
  bytes, sha256
  2154be6a2636b2b3dfe37e8e6a6c5a02c371896b2b5c25b7f9057125ccfd8f61);
  apply script hash-verifies every pre-existing file including
  the 9 system chunks and bootargs (337 bytes), replaceable
  hashes now include the v90 kernel/probe.ps1/SHA256SUMS,
  replaces only kernel/probe.ps1/SHA256SUMS.txt, refuses on any
  mismatch, prints "Patch applied OK: folder is now v91";
  SHA256SUMS 19 entries verified (only kernel/probe.ps1 lines
  changed from v90; board.dts against the v77 patch copy, the
  rest against the local v76-full folder), zip integrity +
  extraction hashes verified (extracted tree identical).
- Screen expectation: diagnostic only, screen may not change
  at all - steady lock screen as v90 most likely, Home Screen
  may or may not appear, logo blink/stuck (per-boot race) also
  possible - not guaranteed. Proof: gate v91 gesture lines
  (swipe-up with bottom-edge yes or not), gate v91 queue proof
  (reader pid, DOWN/UP read totals, depth, dropped-oldest),
  gate v91 gestures summary, gate v90 verify config OK, posted,
  swap, SpringBoard pid. Device result pending; no flash/wipe.
- GitHub: not updated - diagnostic only, not a proven big
  change.

## Home Screen reached (2026-12-22)
- Owner video (36 s, sent 2026-12-22 06:38 Asia/Dhaka, before
  running the v91 diagnostic): unlock past the lock screen to
  the **Home Screen**, working touch, Settings/General, Phone
  and Safari open. This supersedes every earlier "Home Screen
  not reached / not proven" note above; those lines remain as
  history of their versions.
- Basis: v90 steady lock screen + correct-coordinate touch
  (verify config OK, reports 1705, undecodable 0, posted 1200,
  swapsShown 14860, SpringBoard one life). v91 diagnostic
  patch was prepared but the Home Screen result does not
  depend on it.
- Still unproven: GPU acceleration, Wi-Fi, audio, sensors,
  camera, cellular, physical buttons; per-boot SpringBoard
  crash race (logo blink/stuck) still occurs on some boots.
  RAM-only throughout; no flash, wipe or repartition.
- GitHub: big-change update pushed at the owner's request
  (README/STATUS/CHANGELOG/description, probe-v89 docs
  replaced by probe-v90, cleanup + CI verified in the same
  update).

## Probe v92 gate diagnostic patch (2026-12-22)
- Owner: GPU/Metal wanted, icons not loading, panel supports 165 Hz;
  button/Wi-Fi/audio gates in the same run, v90 Home Screen baseline
  must not regress.
- Evidence: bootargs metal=0 gpu=0 gl=0, log metalDevice=nil and
  "no GPU draws" (software rendering - icon load gate), fb-state
  panelHz 120 periodUs 8295. Board features are only display-scan +
  touch-synaptics: no gpu-a660 (Adreno 840 is gen8, driver is
  A660-family, no profile/firmware in small image, HakiosGPU never
  starts), no buttons-pmic (DTB wiring: PMK8850 pon_hlos@1300 slave 0
  peripheral 0x13 pwrkey+resin, volume-down PMIC GPIO - not in
  board.dts yet), no wifi-wcn6750 (CNSS radio, different path), no
  adsp (audio sink only). Display scan is followed, not set; 165 Hz
  needs a DSI panel mode switch the kernel does not have.
- v92 (small hash-verified patch into v76-full at v90/v91, kernel +
  probe.ps1 banner v92 only, bootargs 337 bytes unchanged, RAM-only,
  no auto reboot): drivers.c gate_v92_report() logs gate v92 lines
  for GPU/Metal/icon, buttons, Wi-Fi, audio, display; no register
  touched, baseline unchanged. Kernel rebuilt exit 0 (drivers.o,
  Mach-O arm64, 19629552 bytes, sha256
  121ccc42d2c5fd39e02d69d29824bd2bdaa1d5f33edcc2567dd82de5e8f7d1ce;
  strings prove 6 gate v92 lines; build log v92-build.log). Package
  infiniti-ramboot-probe-v92-patch-PRIVATE.zip (7416504 bytes, sha256
  a5d1167bb76a4468b34bdbde292db6bd3d43ea71a601fea75ea9efbb3c9ab557);
  SHA256SUMS 19 entries, zip integrity verified.
- Screen expectation: diagnostic only - Home Screen most likely as
  v90, icons most likely still slow/absent, 120 Hz most likely;
  logo blink/stuck (per-boot race) also possible - not guaranteed.
  Proof: gate v92 lines, fb-state panelHz/periodUs, swapsShown.
  Device result pending; no flash/wipe.
- GitHub: not updated - diagnostic only, not a proven big change.

## Probe v92 result + v93 buttons patch (2026-12-22)
- v92 on device (owner logs log-42145cfb.txt + probe-log-36752e91.txt,
  capture 20/20): swapsShown 13258, panelHz 120, touch reports
  195/posted 167, SpringBoard ended signal 9. Gate v92 lines 56-61:
  features 0x40002000 (display-scan + touch-synaptics only), metal=0
  gpu=0, no buttons/wifi/adsp bootarg. Owner: Wi-Fi will not turn on,
  Bluetooth Settings spins.
- DTB wiring (parent-verified): pon_hlos@1300 slave 0 peripheral
  0x13, pwrkey linux,code 0x74, resin code 0x73 = volume UP on this
  phone; gpio_keys vol_down code 0x72, gpios phandle 0x6fa pin 6
  active-low; 0x6fa = pmh0101@1 (slave 1) pinctrl@8800, so GPIO6 is
  peripheral 0x18d. buttons.c's assumed mapping (resin=vol down,
  GPIO=vol up) is reversed here.
- v93 (small hash-verified patch into v76-full at v92, kernel +
  probe.ps1 banner v93 only, bootargs 337 bytes unchanged, RAM-only,
  no auto reboot, flash/wipe none; v90 Home Screen + touch baseline
  otherwise unchanged): board_table.h infiniti row gains
  HAKIOS_HAS_BUTTONS_PMIC + .buttons { pon 0x013, volume_gpio 0x18d,
  resin_volume_up 1 } (board.h field renamed volume_up ->
  volume_gpio + resin_volume_up flag; other boards' mapping
  unchanged). buttons.c: pon_volume/gpio_volume pointers by board
  flag, default on when the board lists buttons-pmic and no buttons=
  bootarg is given (buttons=0 disables), read-only SPMI observer
  poll, gate v93 marker lines in init + step 5; existing buttons
  step 1-5 and PRESSED/released lines are the press proof.
  synaptics.c gate-buttons log line updated to default-on.
  drivers.c gate_v93_report replaces gate_v92: buttons gate plus
  honest gates with next steps -- GPU/Metal/icon (Adreno 840 gen8
  vs A660-family driver, no profile/firmware in small image; next:
  gen8 driver port), Wi-Fi (CNSS vs WCN6750 driver; next: CNSS
  driver), Bluetooth (no BT wiring/feature/bootarg; next: DTB
  wiring + matching driver), audio (no adsp feature/firmware/
  memory; next: SM8850 ADSP bring-up), battery (battery-uefi
  feature 0, no battery=1/battery_shared_pa in 337-byte bootargs,
  no loader cache proven in v92 log; stays off, no fake level),
  display 165 Hz (scan followed not set, no DSI mode switch).
  No fake enable anywhere.
- Kernel rebuilt exit 0 (env.sh + xnumake replica with BUILD_LTO=0,
  XNU_CLANG_DIR /usr/lib/llvm-23/bin; buttons.o/drivers.o/board.o/
  synaptics.o recompiled, Mach-O arm64, 19629608 bytes, sha256
  a7f77f6f09d97aec57732f1b3eb7f6b854c4dea73677366d5d11022ca5203c05;
  strings prove 10 gate v93 lines, 0 gate v92; build log
  v93-build.log). Note: kernel/build.sh would regenerate
  board_table.h from arch/arm64/boot/dts and overwrite the infiniti
  buttons row -- the replica xnumake path (as v87-v92) does not.
- Package infiniti-ramboot-probe-v93-patch-PRIVATE.zip (7417763
  bytes, sha256
  63a592253e4586104c40ae68a64cabadc7f25eb112c8390b08110d7b1808b366);
  apply script hash-verifies every pre-existing file including the
  9 system chunks and bootargs (337 bytes), replaceable hashes now
  include the v92 kernel/probe.ps1/SHA256SUMS, replaces only
  kernel/probe.ps1/SHA256SUMS.txt, refuses on any mismatch, prints
  "Patch applied OK: folder is now v93"; SHA256SUMS 19 entries
  verified (only kernel/probe.ps1 lines changed from v92;
  board.dts against the v77 patch copy, the rest against the local
  v76-full folder), zip integrity + extraction hashes verified
  (extracted tree identical).
- Screen expectation: Home Screen + touch most likely as v90/v92;
  power/volume keys may work now (volume direction proves the
  resin/GPIO mapping); icons still slow/absent, Wi-Fi/Bluetooth
  still cannot turn on, audio/battery unchanged, 120 Hz; logo
  blink/stuck (per-boot race) also possible - not guaranteed.
  Proof: gate v93 lines, buttons step 1-5, PRESSED per key,
  fb-state panelHz, swapsShown, posted. Device result pending;
  no flash/wipe.
- GitHub: not updated - buttons not proven on device yet, not a
  proven big change.

## Probe v93 result + v94 action/volume patch (2026-12-22)
- v93 on device (owner logs log-7454a583.txt + probe-log-499c5836.txt,
  capture 20/20): swapsShown 13562, panelHz 120, buttons step 1-5 OK
  (pon status 0x10 released, GPIO6 input/pull-up/enabled level high),
  30006 bus reads 0 failed, but 0 presses of power/volume in the log
  and touch reports 0/posted 0 in that capture. Owner afterwards:
  power button works, volume and action buttons do not.
- DTB: action/Plus key is oplus-magic-buttom, gpios TLMM gpio97
  active-low, linux,code 0x2df, pinctrl gpio_aikey_gpio_default-state
  (function gpio, drive 6, bias-disable) - it was never wired in
  buttons.c (only power + two volume keys), so it could not work.
  Volume wiring (resin=up bit6, PMH0101 GPIO6=down) is as DTB and
  power on the same PON block works, so why volume shows nothing is
  unproven (kernel bit not moving vs userspace/HUD); v94 logs raw
  transitions to prove which.
- v94 (small hash-verified patch into v76-full at v93, kernel +
  probe.ps1 banner v94 only, bootargs 337 bytes unchanged, RAM-only,
  no auto reboot, flash/wipe none; Home Screen baseline unchanged):
  board.buttons.action_gpio=97 (infiniti only); buttons.c polls
  TLMM gpio97 active-low in the same 16 ms thread, eGPIO enable
  bit12 set if bit11 present (synaptics v87), function/output
  cleared, cfg/io logged gate v94, posted as HAKIOS_BUTTON_HOME
  record; raw pon-status and volume-GPIO level transitions logged
  gate v94 (capped 64); summary counts action presses; drivers.c
  gate_v94_report. Kernel rebuilt exit 0 (env.sh xnumake replica,
  BUILD_LTO=0, XNU_CLANG_DIR /usr/lib/llvm-23/bin, buttons.o/
  drivers.o/synaptics.o recompiled, Mach-O arm64, 19629784 bytes,
  sha256 6744244d7e7b85c059dea8e41b274e70fe9007a573037407926eaad3a2e7981b;
  strings prove 13 gate v94 lines; build log v94-build.log).
  Package infiniti-ramboot-probe-v94-patch-PRIVATE.zip (7401360
  bytes, sha256 1ca82da3925c461c0cfde4da6362869b49ad1dd9fe4c6059248c855d6a166892);
  apply script hash-verifies every pre-existing file including the
  9 system chunks and bootargs (337 bytes), replaceable hashes now
  include the v93 kernel/probe.ps1/SHA256SUMS, replaces only
  kernel/probe.ps1/SHA256SUMS.txt, refuses on any mismatch, prints
  "Patch applied OK: folder is now v94"; SHA256SUMS 19 entries
  verified, zip integrity verified.
- Screen expectation: Home Screen + touch + power most likely as
  v93; action key may now act as Home, volume may show HUD or the
  gate v94 raw lines will prove whether its bits move; icons still
  slow, Wi-Fi/Bluetooth still off, 120 Hz; logo blink/stuck
  (per-boot race) also possible - not guaranteed. Proof: gate v94
  action cfg/io, PRESSED per key incl. action, gate v94 pon/gpio
  raw transitions, swapsShown. Device result pending; no flash/wipe.
- GitHub: not updated - not a proven big change yet.

## Probe v94 result + v95 diagnostic kernel (2026-12-22)
- v94 on device (owner logs log-e05432c9.txt + probe-log-bcaf1536.txt,
  capture 20/20): logo -> spinner -> lock screen -> spinner,
  swapsShown 7048, panel 120 Hz, backboardd pid37 kept swapping
  (spinner animation). SpringBoard pid32 reached windows14 then
  signal 10 (lines 2284/2302; farRead err14, second thread far
  10f65ffff at the end of a 128K region x0=10f640000 x1=1ffff);
  restart pid237 lock screen/windows14, unlock asked answer 0, then
  signal 10 right after the first touch DOWN sample type1 (line
  4092, pc unslid 185137990, far 0, esr 56000080, pcRead err14 --
  pc page unmapped), SpringBoard not-running for the rest of the
  capture, so spinner returned and Home Screen did not appear this
  boot. Touch itself OK: reports 618, posted 375, undecodable 0,
  gesture swipe-up bottom-edge yes. Buttons proven in kernel:
  power, volume up (resin bit6), volume down (GPIO level), action
  gpio97, all PRESSED/released in log (from line 6343); no HUD/Home
  seen because SpringBoard was dead. Per-boot SpringBoard crash
  race (v90 Home Screen in one life); no proof the v94 button change
  caused the crash (crash before any button press). gate87
  vm_fault-fail lines in this log: 0, so the SIGBUS Mach code/sender
  is unproven -- SIGBUS is EXC_BAD_ACCESS with code !=
  KERN_INVALID_ADDRESS (ux_exception.c), but which code/thread is
  unknown.
- v95 (diagnostic only, baseline unchanged, no exit-park: parking a
  SIGBUS thread would leave SpringBoard half-dead, unproven/unsafe):
  drivers.c gate_v95_report replaces gate_v94 (buttons/GPU/Wi-Fi/
  Bluetooth/audio/battery/display gates kept, plus gate v95
  springboard-crash line); ux_exception.c gate v95 ux-exception
  (exception/code/subcode/signal/tid, SpringBoard fatal signals
  only, before threadsignal) + hk_uthread_exc accessor;
  kern_sig.c gate v95 threadsignal (caller return address, current
  proc, code, target tid); loader_return.c gate v95 crash (tid,
  uu_exception/uu_code/uu_subcode, esr + esr-ec, pc/lr unslid, far);
  sleh.c gate v95 vm_fault-fail (SpringBoard-only cap 32, result/
  fault_addr/type/fault_code/esr/pc/tid). No timing, lock, mapping,
  touch, button, display or bootargs change; bootargs stay 337
  bytes, RAM-only, no auto reboot.
- Kernel rebuilt exit 0 (env.sh xnumake replica, BUILD_LTO=0,
  XNU_CLANG_DIR /usr/lib/llvm-23/bin; drivers/ux_exception/kern_sig/
  loader_return/sleh recompiled, Mach-O arm64, 19629864 bytes,
  sha256
  0c8845279d62ee3c9945455c02a17fcab631d7fc6f9c62d23a385913d17b7e4e;
  strings prove 13 gate v95 lines, 5 gate v94 lines remain from
  buttons.c/synaptics.c; build log v95-build.log).
- Package infiniti-ramboot-probe-v95-patch-PRIVATE.zip (7420993
  bytes, sha256
  ac617c69feae4bcf5cf727b0fa2a68ec55943c6c677378394a4678839c8a3b56)
  made after owner's explicit go-ahead ("sob allow", no permission
  to be asked for patches): small hash-verified patch into v76-full
  at v94, kernel + probe.ps1 banner v95 only, bootargs 337 bytes
  unchanged, RAM-only, no auto reboot; apply script replaceable
  hashes now include the v94 kernel/probe.ps1/SHA256SUMS, replaces
  only kernel/probe.ps1/SHA256SUMS.txt, refuses on any mismatch,
  prints "Patch applied OK: folder is now v95"; SHA256SUMS 19
  entries verified (only kernel/probe.ps1 lines changed from v94;
  board.dts against the v77 patch copy, chunks unchanged from v94),
  zip integrity + extraction hashes verified (extracted tree
  identical). Device result pending; no flash/wipe.
- Screen expectation: diagnostic only, screen may not change --
  Home Screen + touch + buttons as v90/v94 if the boot wins the
  race, or lock screen -> spinner / logo blink if SpringBoard dies
  signal 10 again; icons still slow, Wi-Fi/Bluetooth still off,
  120 Hz; not guaranteed. Proof: gate v95 ux-exception /
  threadsignal / vm_fault-fail / crash lines naming thread, Mach
  code and signal generator, plus PRESSED, posted, swapsShown.
- GitHub: not updated - diagnostic only, not a proven big change.

## Probe v94 owner result (2nd boot) + v96 action/volume patch (2026-12-22)
- Owner: v95 diagnostic will not be flashed, rebuild wanted; v94 sound/
  GPU/volume button not fixed, action double press does something
  screenshot-like, Home Screen then spinner again. Standing permission:
  no asking for patches ("sob allow").
- v94 2nd boot (owner logs probe-log-e9cde266.txt capture 20/20 banner
  v94 + log-8546d4c1.txt): Home Screen + touch, swapsShown 10734
  (fb-state #20), panel 120 Hz, touch reports 870/posted 653 by the last
  summary, gestures incl. swipe-up bottom-edge. Buttons proven in
  kernel again: volume up 6, volume down 4, action 8 presses, power 0
  in that capture; no volume HUD line in the log. Action double press
  proven as double HOME: presses at 371.830 s and 372.046 s (~100 ms
  release-to-press) posted two HOME records (buttons.c action record =
  HAKIOS_BUTTON_HOME, inject maps it to HID consumer Menu 0x40) and
  SBSwitcherViewController appeared at 03:15:16.920 -- the app switcher
  cards are the screenshot-like screen. Spinner after Home this boot
  was a different path from the 1st boot's SpringBoard signal 10:
  backboardd[37] died signal 6 on a push_surface assertion
  (ogl-context.cpp:1309, line 6254), runningboardd[31] then SIGKILLed
  SpringBoard[32] (namespace 15, lines 6391/6466), backboardd restarted
  as pid 289 and kept swapping, SpringBoard did not restart in the
  capture (wait-state not-running). That assertion is userspace
  libhakios, not fixed by a kernel patch. Sound: HAL audio device
  present (line 509) yet owner reports Settings sound grey/no audio;
  adsp feature 0, no ADSP/speaker route. GPU metal=0 gpu=0,
  metalDevice=nil, software rendering, icons slow.
- v96 (small hash-verified patch into v76-full at v94 or v95,
  kernel + probe.ps1 banner v96 only, bootargs 337 bytes unchanged,
  RAM-only, no auto reboot, flash/wipe none; lock/Home/touch/power
  baseline unchanged): buttons.c action single-press HOME only -- a
  2nd action press starting within 700 ms of the previous posted
  release is suppressed (not posted, its release not posted either,
  gate v96 log + suppressed count in the minute summary), one press
  still goes Home; power/volume records unchanged. input.c gate v96
  button queue proof: button records counted apart from touch DOWN/UP
  and logged (cap 64) with reader pid and last record finger
  (1=lock 2=volume-up 3=volume-down 4=home/action), proving userspace
  read each volume/action record -- no HUD with queue proof present
  means the audio route/volume service, not the kernel bit (volume
  goes to the same queue and HID consumer usages 0xe9/0xea as the
  proven HOME record). drivers.c gate_v96_report replaces gate_v95;
  the v95 crash diagnostic code (gate v95 ux-exception/threadsignal/
  vm_fault-fail/crash in ux_exception.c/kern_sig.c/loader_return.c/
  sleh.c) is kept unchanged. Sound/GPU/Wi-Fi/Bluetooth/battery/
  display: no fake enable, gate lines name the next step (SM8850 ADSP
  bring-up, gen8 A8xx GPU port, CNSS Wi-Fi, DTB BT wiring, loader
  battery cache, DSI mode switch for 165 Hz).
- Kernel rebuilt exit 0 (env.sh xnumake replica, BUILD_LTO=0,
  XNU_CLANG_DIR /usr/lib/llvm-23/bin; input.o/drivers.o/buttons.o
  recompiled, Mach-O arm64, 19629928 bytes, sha256
  0be35feb4048d9497091a7364aa0490d6cc2c33af3a032cabd9d0596c4990e1a;
  strings prove 17 gate v96 lines, gate v95 crash lines kept, 0 gate
  v94; build log v96-build.log). Package
  infiniti-ramboot-probe-v96-patch-PRIVATE.zip (7422666 bytes, sha256
  4a45ab9b594c14ca146542c2914271a79a52f5f7b9529dbc2c460550f9133f81);
  apply script hash-verifies every pre-existing file including the
  9 system chunks and bootargs (337 bytes), replaceable hashes now
  include both the v95 and v94 kernel/probe.ps1/SHA256SUMS (owner is
  on v94, v95 not flashed), replaces only kernel/probe.ps1/
  SHA256SUMS.txt, refuses on any mismatch, prints "Patch applied OK:
  folder is now v96"; SHA256SUMS 19 entries verified (only
  kernel/probe.ps1 lines changed from v95; board.dts against the v77
  patch copy, the rest against the local v76-full folder), zip
  integrity + extraction hashes verified (extracted tree identical).
- Screen expectation: Home Screen + touch most likely if the boot
  wins the race; action once or twice quickly = Home only, no app
  switcher; volume HUD may or may not appear (no audio route);
  icons still slow, sound grey, Wi-Fi/Bluetooth still off, 120 Hz;
  spinner/logo blink still possible (SpringBoard signal-10 race or
  backboardd assertion path) - not guaranteed. Proof: gate v96
  lines, PRESSED per key, gate v96 button queue proof, gate v96
  action suppressed on a quick double press, gate v95 crash lines
  if SpringBoard dies, posted, swapsShown. Device result pending;
  no flash/wipe.
- GitHub: not updated - not a proven big change yet.

## Probe v96 result + v97 surface/spinner patch (2026-12-22)
- v96 on device (owner report + logs probe-log-2354185d.txt capture 20/20
  banner v96 + log-3c20cd4e.txt): checking anything brings the spinner,
  sound/GPU not fixed, the rest uncheckable for the spinner. Log: Home/touch
  baseline reached (touch reports 1114, posted 813, undecodable 0, gestures
  43 incl. swipe-up bottom-edge), swapsShown 8123 (fb-state #20), panel
  120 Hz, backboardd[37] kept swapping to the end, but SpringBoard[32]
  died signal 10 (line 5416 gate v95 crash: tid 248, uu_exception 1,
  uu_code 10, uu_subcode 0x314618008, esr 56000080 esr-ec 0x15,
  pc-unslid 1804c9f38, far 0; gate68 si_pid 0 si_code 1) and never
  restarted in the capture (wait-state not-running) -- that dead
  SpringBoard is the spinner, not a backboardd death (no push_surface
  assertion this boot). Just before the crash, full-screen IOSurface
  allocations failed 28 times in the log (828x1792, 5963776 bytes, only
  4-5 surfaces/17 MB in use; first at Preferences opening, line 3598;
  small 333x333 icon surfaces still succeeded at lines 5409-5412).
  Buttons: only volume-down pressed once (294.110 s, released 215 ms),
  power/volume-up/action 0 in that capture, and no gate v96 button queue
  proof line appeared at all although userspace read touch samples
  (input: sample type 1/2, lines 3423-3432) -- per-read proof lines
  cannot be the only evidence. Sound: adsp feature 0, HAL device present
  (line 508), no ADSP/speaker route, Settings grey. GPU: metal=0 gpu=0,
  metalDevice=nil (line 792), no GPU draws (line 782), software icons.
  Wi-Fi/Bluetooth/battery/165 Hz gates unchanged from v96 report lines.
- v97 (small hash-verified patch into v76-full at v96, kernel +
  probe.ps1 banner v97 only, bootargs 337 bytes unchanged, RAM-only,
  no auto reboot, flash/wipe none; lock/Home/touch/power baseline and
  action single-press HOME unchanged): MiniIOSurface.cpp surfaceMemory()
  -- a failed allocation now evicts every non-busy kept piece (wired
  memory of other sizes; a same-size piece would already have been
  reused) and retries once, logging gate v97 surface (evicted
  count/bytes, retry OK/still no memory, surfaces/MB in use). input.c
  hakios_input_queue_report() prints gate v97 queue counters (reader
  pid, posted/read totals, button records apart, depth, dropped-oldest)
  from the buttons minute summary; per-read gate v97 button queue proof
  kept. drivers.c gate_v97_report replaces gate_v96 (surface/spinner
  line added; GPU/Wi-Fi/Bluetooth/audio/battery/display honest gates
  and next steps unchanged, no fake enable); buttons.c gate strings
  v97, behaviour unchanged; v95 crash diagnostic kept.
- Kernel rebuilt exit 0 (env.sh xnumake replica, BUILD_LTO=0,
  XNU_CLANG_DIR /usr/lib/llvm-23/bin; MiniIOSurface.cpo/input.o/
  drivers.o/buttons.o recompiled, Mach-O arm64, 19629976 bytes, sha256
  655c25dbdfd47c1fdbf3a94eebaffa50570bf9af822093571b6e916aebbca6c7;
  strings prove 20 gate v97 lines, 0 gate v96, gate v95 kept;
  surfaceMemory disassembly checked; build log v97-build.log).
  Package infiniti-ramboot-probe-v97-patch-PRIVATE.zip (7423272 bytes,
  sha256 ecc01482eb7edf9c2c63fbdbbd11d563824edfba7b6423b878c7282be05e9932);
  apply script hash-verifies every pre-existing file including the
  9 system chunks and bootargs (337 bytes), replaceable hashes now
  include the v96 kernel/probe.ps1/SHA256SUMS, replaces only
  kernel/probe.ps1/SHA256SUMS.txt, refuses on any mismatch, prints
  "Patch applied OK: folder is now v97"; SHA256SUMS 19 entries verified
  (only kernel/probe.ps1 lines changed from v96), zip integrity +
  extraction hashes verified (extracted tree identical).
- Screen expectation: Home Screen + touch most likely if the boot wins
  the race; opening Settings/apps may now get its full-screen surface
  (gate v97 surface retry OK) and stay, or spinner may still come
  (still-no-memory means the wired limit is elsewhere; signal-10 race
  also possible) - not guaranteed. Icons still slow, sound grey,
  Wi-Fi/Bluetooth still off, 120 Hz. Proof: gate v97 lines, gate v97
  surface retry, gate v97 queue counters, PRESSED per key, gate v95
  crash lines if SpringBoard dies, posted, swapsShown. Device result
  pending; no flash/wipe.
- GitHub: not updated - not a proven big change yet.

## Probe v97 result + v98 gen8 GPU patch (2026-12-22)
- v97 on device (owner report + logs probe-log-33779084.txt capture
  20/20 banner v97 + log-b0a5496c.txt): action press -> spinner; Wi-Fi
  no; volume nothing; GPU/icon same. Log: Home/touch baseline,
  swapsShown 10512 by fb-state #26, backboardd[294] swapping at end,
  SpringBoard not-running (last pid 32). Cause this boot is NOT
  surface alloc (gate v97 surface lines 0, no alloc failure, retry
  never fired) and NOT signal-10 race: volume up x2/down x2 proven
  PRESSED, action PRESSED 405.350s released 405.499s (single HOME
  posted), then backboardd[37] Assertion failed push_surface
  ogl-context.cpp:1309, crash signal 6 (line ~4971), same userspace
  libhakios path as v94 2nd boot; SpringBoard then not-running,
  spinner. Later power/volume/action presses still proven in kernel
  (final summary power1 volup4 voldown4 action4) but no HUD (no audio
  route) and SpringBoard dead. metalDevice=nil, no GPU draws.
- v98 (small hash-verified patch into v76-full at v97, kernel +
  probe.ps1 banner v98 + SHA256SUMS + hakios-small.apfs, bootargs 337
  bytes unchanged, RAM-only, no auto reboot, flash/wipe none;
  lock/Home/touch/buttons, v97 surface retry and action single-press
  HOME unchanged in code paths): Adreno 840 gen8 driver imported from
  melvincarroz/ios-hyper (popsicle SM8850/Adreno 840, same chip id
  0x44050a01) -- bsd/dev/board/adreno_gen8.c + adreno_gen8_regs.h
  (APSL/license headers kept, credit comment added; regs header
  byte-identical to existing gen8_regs.h), added to bsd/conf/files,
  CONFIG_ADRENO_GEN8 in kconfig.h; board.h HAKIOS_HAS_GPU_GEN8 =
  1u<<31 (bit 31 was free), board_table.h infiniti row gains the
  feature and feature names gain "gpu-gen8"; adreno.c dispatches
  hakios_gpu_*/hakios_adreno_stop/quiesce to gen8 when the feature is
  present (A660/A618 paths unchanged; unmap returns true as ios-hyper);
  drivers.c calls hakios_gen8_init() after hakios_adreno_init() as
  ios-hyper does (A660 init returns at once on infiniti, no gpu-a660
  feature); thermal.c gains hakios_thermal_guard() returning 0 (this
  tree has no guard policy, gen8 governor holds gpu8_speed).
  Default-on for infiniti only: bootargs carry gpu=0 metal=0 and no
  gpu8, so with neither gpu8 nor gpu=1 given, phases 1..6 run with
  keep=1 (log "gate v98 gpu8 default-on infiniti"); gpu8=0 still
  disables (escape hatch, but needs a bootargs edit). Metal stays 0:
  system-0.chunk contains the string "HakiosMetal.bundle" (no
  libvulkan_freedreno in any chunk), so a HakiosMetal plug-in likely
  already exists in the system image, backend unknown (probably A660
  native); v99 must check before metal=1, icons/metal stay software
  until Turnip/metal2vulkan userspace. gate_v98_report replaces
  gate_v97 (buttons/surface/crash lines kept, surface line now records
  the v97 push_surface result and does not claim the spinner fixed;
  GPU line as above; Wi-Fi line: Peach/Ganges FastConnect
  (peach/ + amss20.bin + tmel_peach_20.elf in OnePlus firmware, same
  as popsicle), Peach core port next, not CNSS/WCN6750; Bluetooth:
  same combo, GENI UART, gngbtfw20.tlv/gngbtnv20 NOT in our firmware
  extract, needs phone pull + DTB bt_uart wiring; audio: ADSP regions
  match popsicle (q6_adsp_dtb_region@a1380000,
  adspslpi_region@a1400000), adsp firmware in extract, but
  sm8850_dsp.c + ACDB graphs + amp driver not ported, sound stays
  grey; battery/display unchanged). buttons.c/input.c/MiniIOSurface
  gate strings v97 -> v98, behaviour unchanged.
- Small image rebuilt losslessly: extracted all 185 files/86 dirs/1
  symlink from v76-full hakios-small.apfs (apfs.py, manifest of
  mode/uid/gid, root mode 042705), added fw/gen80200_gmu.bin (114231),
  gen80200_sqe.fw (121172), gen80200_aqe.fw (25880),
  gen80200_zap.mbn (12088) from the OnePlus firmware tar (private
  only), rebuilt with mkapfs.py -z --plain fw (fw plain/uncompressed),
  re-extracted and hash-compared: 189 files = old 185 + 4, every old
  file hash identical, mode/uid/gid identical, symlink/root identical,
  census clean (276 entries, checksums 0 bad). check-image.py's
  apfsck/apfs-tool are not built in this tree, so that step could not
  run. New hakios-small.apfs 16531456 bytes, sha256
  e5c2a59460dbea07fc5a72c4b8b8ae3524add89df4ce458b6d31a1007811a1b5
  (smaller than the old 22216704: non-fw files now decmpfs-compressed,
  fw plain).
- Kernel rebuilt exit 0 (env.sh xnumake replica, BUILD_LTO=0,
  XNU_CLANG_DIR /usr/lib/llvm-23/bin; first attempt failed on
  hakios_gpu_unmap return value, fixed to return true as ios-hyper;
  adreno_gen8.o/drivers.o etc recompiled, Mach-O arm64, 20080032
  bytes, sha256
  413d1634fc18b149bdd938aab9153ebeca9abdc23a7eb3159622e975acea500b;
  strings prove 22 gate v98 lines, 0 gate v97, dgpu default-on /
  AN INDIRECT BUFFER RAN / THE GPU STAYS ON / gen80200 names;
  disassembly: hakios_drivers_init calls hakios_adreno_init then
  hakios_gen8_init, and gen8 init parses gpu8/gpu then
  hakios_board_has(0x80000000); build log v98-build.log).
- Package infiniti-ramboot-probe-v98-patch-PRIVATE.zip (13868742
  bytes, sha256
  73618501af3ec72183e1d7a574a5742de9e6355989eb65f2ef43a40225d0ccc4);
  apply script hash-verifies every pre-existing file including the
  9 system chunks and bootargs (337 bytes), hakios-small.apfs moved
  to replaceable (old + new hash), replaceable hashes now include
  the v97 kernel/probe.ps1/SHA256SUMS, replaces kernel/probe.ps1/
  SHA256SUMS.txt/hakios-small.apfs, refuses on any mismatch, prints
  "Patch applied OK: folder is now v98"; SHA256SUMS 19 entries
  verified (only kernel/probe.ps1/hakios-small.apfs lines changed
  from v97; board.dts against the v77 patch copy, the rest against
  the local v76-full folder), zip integrity + extraction hashes
  verified (extracted tree identical), apply-script hashes dry-checked
  against actual v97/v98 files.
- Screen expectation: Home Screen + touch most likely if the GPU
  phases pass and the boot wins the race; a phase hang means
  logo/black screen (last dgpu line names the phase); icons still
  slow/software, sound grey, Wi-Fi/Bluetooth still off, volume HUD
  may still not show, spinner may still come (push_surface assertion,
  userspace libhakios) - not guaranteed, spinner not claimed fixed.
  Proof: gate v98 lines, dgpu phase 1..6 done, AN INDIRECT BUFFER
  RAN, dgpu THE GPU STAYS ON, PRESSED per key, gate v98 queue
  counters, posted, swapsShown. Device result pending; no flash/wipe.
- GitHub: not updated - GPU not proven on device yet, not a proven
  big change.

## Probe v98 result + v99 push_surface assert patch (2026-12-22)
- v98 on device: GPU gen8 phase 1..6 pass, AN INDIRECT BUFFER RAN,
  THE GPU STAYS ON, Home/touch/Settings reached (capture 10/20,
  swapsShown 3903, panel 120 Hz, touch reports 223/posted 168), but
  going Settings -> Home backboardd[37] Assertion failed push_surface
  ogl-context.cpp:1309, signal 6, SpringBoard SIGKILLed, spinner
  stayed for good. Same assertion v94 2nd boot and v97. push_surface
  is CA::OGL::Context::push_surface (QuartzCore 0x18434f83c); it
  asserts when the surface is not in the context's tracked list.
  ios-hyper has no fix for this; the GPU staying on did not fix it.
- v99 (small hash-verified patch into v76-full at v98, kernel +
  probe.ps1 banner v99 + SHA256SUMS + hakios-small.apfs, bootargs
  337 bytes unchanged, RAM-only, no auto reboot, flash/wipe none;
  lock/Home/touch/buttons, gen8 GPU default-on, surface retry and
  action single-press HOME unchanged): libhakios rebuilt on the v70
  path (sunfish inject.c + fix10 inject.c.patch + inject-v70.patch)
  plus inject-v99.patch (v99-libhakios/, build-libhakios-v99.sh) --
  in backboardd's constructor, warmup_off_the_main_thread pattern:
  QuartzCore 0x18434f8f8, only if the word there is exactly
  0xb4000a88 (cbz guarding the assert) it becomes nop 0xd503201f
  (slide + cache range check, vm_protect READ|WRITE|COPY, write,
  icache flush via the existing vsync27_icache_flush --
  __builtin___clear_cache does not link on Darwin arm64e, undefined
  ___clear_cache -- restore READ|EXECUTE); word mismatch = left
  alone. gate99 log either way (nop'd / left alone with reason), so a
  missing gate99 line means the fix never ran. Dylib 146336 bytes,
  sha256 dd5c00fabb52be8419ac7441d8bb0e32703905218a7b5774b468787bc204669e
  (__TEXT crossed a 16 KB page boundary, +635 bytes of content);
  disassembly proves the 0xb4000a88 compare, vm_protect prot 0x13
  (READ|WRITE|COPY) and the 0xd503201f store.
- Small image rebuilt losslessly: extracted v98 hakios-small.apfs
  (sha256 e5c2a59460dbea07fc5a72c4b8b8ae3524add89df4ce458b6d31a1007811a1b5,
  volume hakios, manifest of mode/uid/gid, root 042705 -- extract
  root under /tmp, the workspace fs strips setgid), replaced only
  lib/libhakios.dylib, rebuilt with mkapfs.py -z --plain fw,
  re-extracted and hash-compared: 189 files, only libhakios changed,
  mode/uid/gid/symlink/root identical, census clean (276 entries,
  checksums 0 bad, apfs.py info volume hakios). New hakios-small.apfs
  16535552 bytes, sha256
  3ba16296a1363bcc22e3d7c3f0025d3173dab8882c637ccc63fe11ebf91abef6.
- Kernel: gate v98 -> v99 name/string only (drivers.c
  gate_v99_report, buttons.c, input.c, adreno_gen8.c,
  MiniIOSurface.cpp; gate v95 historical lines kept; drivers.c
  surface line now records the v98 result above). Rebuilt exit 0
  (env.sh xnumake replica, BUILD_LTO=0, XNU_CLANG_DIR
  /usr/lib/llvm-23/bin, WIFI_OBJECT empty -- no ath11k.o;
  MiniIOSurface.cpo/input.o/drivers.o/buttons.o/adreno_gen8.o
  recompiled, Mach-O arm64, 20080032 bytes, sha256
  d86241a69477780e128ee5431ac3fe780661178e321e7428b473f19699d66d6c;
  strings prove 22 gate v99 lines, 0 gate v98; build log
  v99-build.log).
- Package infiniti-ramboot-probe-v99-patch-PRIVATE.zip (13869560
  bytes, sha256
  caec1cdf60aab06f75956798fb57a802c774348b9aefd63da96365a228933115);
  apply script hash-verifies every pre-existing file including the
  9 system chunks and bootargs (337 bytes), replaceable hashes now
  prepend the v98 kernel/probe.ps1/SHA256SUMS/hakios-small.apfs
  (old lists kept), replaces kernel/probe.ps1/SHA256SUMS.txt/
  hakios-small.apfs, refuses on any mismatch, prints "Patch applied
  OK: folder is now v99"; probe.ps1 banner v99 with UTF-8 BOM
  (bug/change/screen/proof). SHA256SUMS 19 entries verified 19/19
  (only kernel/probe.ps1/hakios-small.apfs lines changed from v98;
  board.dts against the v77 patch copy, the rest against the local
  v76-full folder), zip integrity + extraction verified (extracted
  tree identical), apply-script hashes dry-checked against actual
  v98/v99 files (final folder would pass SHA256SUMS 19/19).
- Screen expectation: Home Screen + touch most likely if the boot
  wins the race; Settings -> Home may now stay without the spinner
  if the nop works -- not guaranteed; if gate99 says left alone, the
  spinner will most likely come again. Icons still slow/software,
  sound grey, Wi-Fi/Bluetooth still off, 120 Hz. Proof: gate99
  push_surface assert line, gate v99 lines, dgpu phase 1..6,
  AN INDIRECT BUFFER RAN, THE GPU STAYS ON, PRESSED per key, posted,
  swapsShown, Settings -> Home repeated. Device result pending;
  no flash/wipe.
- GitHub: not updated - not a proven big change yet.

## Probe v99 result + v100 live FPS overlay + battery patch (2026-12-22)
- v99 on device (owner report + logs probe-log-9cc900c4.txt capture 20/20
  banner v99 + log-10a7b897.txt): About page does not open; GPU seems to
  work ~1 s at times, perceived 25-30 fps, live FPS wanted;
  battery/sound/Wi-Fi/Bluetooth dead. Log: gate99 push_surface assert
  nop'd at 0x18434f8f8, no push_surface assertion, swapsShown 14040
  (fb-state #20), panel 120 Hz (periodUs 8295), touch reports
  2233/posted 1811, SpringBoard[32] alive to the end (wait-state),
  surface retry OK several times. fps: lines read ~60.2/s (swap rate,
  CA_ALWAYS_RENDER) with dips to 12; dgpu governor worked 0 ms every
  30 s, metalDevice=nil, no GPU draws -- GPU stays on but UI is
  software-rendered. Preferences died signal 6: uncaught
  NSInternalInconsistencyException ML3Database _MLDatabaseProperties
  no such table (About path). Battery SOC=-1.
- v100 (small hash-verified patch into v76-full at v99, kernel +
  probe.ps1 banner v100 + SHA256SUMS only, hakios-small.apfs unchanged
  from v99, bootargs 337 bytes unchanged, RAM-only, no auto reboot,
  flash/wipe none; lock/Home/touch/buttons, gen8 GPU default-on,
  metal 0, surface retry, action single-press HOME unchanged):
  (1) live FPS overlay in MiniIOMobileFramebuffer -- sampled hash of
  the bottom layer each swap counts distinct frames; overlay top-left
  under the status bar shows FPS <distinct>/<swap> for the last
  completed second, drawn into the panel buffer after each frame copy
  (next frame overwrites; first second 0/0). (2) battery: ios-hyper
  vbat.c/vbat_core.h imported (popsicle SM8850; OnePlus DTB
  vadc@9000, vbat_sns reg 0x278f, iin 0x2717 match) -- PMK8850 ADC
  voltage -> SOC estimate on a Li-ion curve (4.45 V full, not a fuel
  gauge, temperature not measured), reported every 10 s via
  hakios_battery_report; spmi.h hakios_spmi_map_bus1 + board.h
  cnfg_bus1 + infiniti row 0x0c43b000; default-on infiniti only
  (vbat=0 disables; other boards keep the boot-arg gate); if the ADC
  channel owner is not us it logs and stops, no fake level.
  Wi-Fi (Peach/ath12k object + firmware), Bluetooth (gngbtfw20/
  gngbtnv20 firmware not in extract, needs phone pull), audio
  (sm8850_dsp + ACDB + NXP TFA98xx amp, not CS35L43) remain honest
  gates, no fake enable. Gate strings v99 -> v100.
- Kernel rebuilt exit 0 (env.sh xnumake replica, BUILD_LTO=0,
  XNU_CLANG_DIR /usr/lib/llvm-23/bin, WIFI_OBJECT empty;
  MiniIOMobileFramebuffer.cpo/MiniIOSurface.cpo/input.o/drivers.o/
  buttons.o/adreno_gen8.o/vbat.o recompiled, Mach-O arm64, 20080688
  bytes, sha256
  6dcdfa0501e74467c218cdc915503f96a56ae116a4a48668789b461895e2817d;
  strings prove gate v100 lines, 0 gate v99, vbat: lines; build log
  v100-build.log). Package
  infiniti-ramboot-probe-v100-patch-PRIVATE.zip (7462457 bytes, sha256
  7abe37473b40a4c4158f4ff50383eb9bd7162adff8f1937e415d05445468d9b9);
  apply script hash-verifies every pre-existing file including the
  9 system chunks, hakios-small.apfs (v99 hash, unchanged) and
  bootargs (337 bytes), replaceable hashes prepend v99
  kernel/probe.ps1/SHA256SUMS, replaces only kernel/probe.ps1/
  SHA256SUMS.txt, refuses on any mismatch, prints "Patch applied OK:
  folder is now v100"; SHA256SUMS 19 entries verified (17 against
  local v76-full + patch, board.dts against v77 copy, hakios-small
  against v99 copy), zip integrity verified.
- Screen expectation: Home Screen + touch + FPS overlay top-left most
  likely; battery icon/% may show if the ADC channel is ours (else
  log names the owner, no fake %); icons still slow/software, sound
  grey, Wi-Fi/Bluetooth off, About may still crash, 120 Hz -- not
  guaranteed. Proof: overlay photo/video, gate v100 lines, vbat:
  mV smoothed % shown, fps: lines, swapsShown, PRESSED, posted.
  Device result pending; no flash/wipe.
- GitHub: not updated - not a proven big change yet.

## Probe v100 result + v101 Preferences ML3 guard patch (2026-12-22)
- v100 on device: capture 20/20, swapsShown 13688, panel 120 Hz, touch
  reports 2340/posted 1828, SpringBoard one life crash 0, FPS overlay
  worked (distinct/swap 0/61, 10/61, 21/33, 5/42, 4/37, 11/46; log fps
  median 60.2), battery 100 -> 98.2% charging shown. But metal=0 gpu=0,
  metalDevice=nil, no GPU draws, dgpu worked 0 ms -- UI software-rendered;
  surface alloc failed 137 times, retry still no memory; Preferences
  died signal 6: ML3Database _MLDatabaseProperties no such table
  (About page).
- GPU chain checked for v101: kernel gen8 + BoardGPU/HakiosGPU +
  accelerator Metal naming under metal=1 already exist, and
  system-0.chunk carries the /hakios/lib/HakiosMetal.bundle symlink
  target string (symlink verified in ios27/image-tree;
  QuartzCore default.metallib is in mkimage26 KEPT_FILES), but
  hakios-small has no HakiosMetal.bundle and no
  libvulkan_freedreno.dylib (189-file manifest), and the local plug-in
  core is A6XX-only (kChipId 0x06030500). The Adreno 840 path is
  ios-hyper's Turnip (external/turnip/build.sh, Mesa 85fda3b) +
  metal2vulkan (external/metal2vulkan/build.sh, Rust 1.99.1 with
  aarch64-apple-ios) + HakiosMetalCA (darwin/userland/metal27.sh,
  LLVM 21, Mesa compiler archives), then metal naming + plug-in
  metal_m2v + backboardd camtl gates. This machine has only llvm-23
  and Rust 1.100.1 without the iOS target, /tmp is 512 MB tmpfs, so
  that build was not attempted in v101 and metal was NOT faked on;
  chain and blockers recorded in v101-gpu-userspace/README.md.
- v101 (small hash-verified patch into v76-full at v100, kernel +
  probe.ps1 banner v101 + SHA256SUMS + hakios-small.apfs, bootargs 337
  bytes unchanged, RAM-only, no auto reboot, flash/wipe none;
  lock/Home/touch/buttons, gen8 GPU default-on, metal 0, FPS overlay,
  battery, surface retry, action single-press HOME unchanged):
  libhakios-nobt.dylib rebuilt (v101-libhakios-nobt/, upstream
  inject_nobt.c CoreBluetooth behaviour unchanged for chronod, plus
  gate101 guard; etc/inject.conf sends it into chronod and Preferences,
  verified inside the small image) -- in the Preferences process only,
  NSException -raise and +raise:format:/+raise:format:arguments: are
  swizzled and objc_exception_throw is interposed (__DATA,__interpose,
  used attribute; section verified in the binary), and an exception
  whose reason names ML3Database/_MLDatabaseProperties is logged
  (gate101 swallowed, capped) and returns instead of aborting
  Settings; every other exception passes through to the real throw/
  raise. Dylib 67984 bytes, sha256
  171aac492f8799d273b6319d343a687d8c250172f69731fa5304b3f51a66be14
  (arm64e, pacstrip + ldid; strings prove gate101 installed/swallowed/
  NOT-installed lines). No DB seed. Risk stated: swallowing a throw
  resumes the ML3 caller after the throw site; if it then dereferences
  what the query would have returned, Preferences may still die,
  differently -- gate101 lines plus About opening (or the new crash)
  is the evidence.
- Small image rebuilt losslessly: extracted v99/v100 hakios-small.apfs
  (sha256 3ba16296a1363bcc22e3d7c3f0025d3173dab8882c637ccc63fe11ebf91abef6),
  replaced only lib/libhakios-nobt.dylib, rebuilt with
  mkapfs.py -z --plain fw, re-extracted and hash-compared: 189 files,
  only libhakios-nobt changed, mode/uid/gid/symlink/root identical.
  New hakios-small.apfs 16539648 bytes, sha256
  6b35a6ac1bd1b7691f4dfd0ea808dddcfd34a8f7399536163d28952cc612a304.
- Kernel: gate v100 -> v101 name/string only (drivers.c gate_v101_report
  with v100 result, GPU chain and About gate lines; buttons.c, input.c,
  adreno_gen8.c, vbat.c, MiniIOSurface.cpp). Rebuilt exit 0 (env.sh
  xnumake replica, BUILD_LTO=0, XNU_CLANG_DIR /usr/lib/llvm-23/bin,
  WIFI_OBJECT empty; Mach-O arm64, 20080688 bytes, sha256
  4ab959954da77145c7eb4480dcad7677f937f62d5064e1c4f66af2fadcd030c1;
  strings prove 25 gate v101 lines, 0 gate v100; build log
  v101-build.log).
- Package infiniti-ramboot-probe-v101-patch-PRIVATE.zip (13878652
  bytes, sha256
  98f1cce79988ed79705498e56b68159aa7cd94a6f71bb907b3ad69f886ac5e71);
  apply script hash-verifies every pre-existing file including the
  9 system chunks and bootargs (337 bytes), hakios-small.apfs moved to
  replaceable (v100 hash prepended, old lists kept), replaceable
  hashes prepend the v100 kernel/probe.ps1/SHA256SUMS, replaces
  kernel/probe.ps1/SHA256SUMS.txt/hakios-small.apfs, refuses on any
  mismatch, prints "Patch applied OK: folder is now v101"; probe.ps1
  banner v101 with UTF-8 BOM (bug/why/change/screen/proof).
  SHA256SUMS 19 entries verified 19/19 (changed files direct,
  board.dts against the v77 patch copy, system chunks unchanged from
  the v100 verified list, rest against local v76-full), zip integrity
  + extraction verified (extracted tree identical), apply-script
  replaceable hashes dry-checked against actual v100 files.
- Screen expectation: Home Screen + touch + FPS overlay most likely;
  Settings About may now open if the guard swallows the ML3 exception
  and the caller continues safely -- not guaranteed; icons still
  slow/software, sound grey, Wi-Fi/Bluetooth still off, GPU/Metal
  still not on, 120 Hz. Proof: gate101 installed + gate101 swallowed
  lines, About page photo/video, gate v101 lines, fps:/vbat: lines,
  swapsShown, PRESSED, posted. Device result pending; no flash/wipe.
- GitHub: not updated - not a proven big change yet.

## Probe v101 result + v102 HakiosMetal/Turnip Metal patch (2026-12-22)
- v101 on device: spinner, FPS overlay 0/25, capture 10/20, SpringBoard
  signal-10 crash-loop, gate101 lines 0 (ML3 guard never reached/proven
  this boot), metalDevice=nil, backboardd alive. Same shape as the known
  per-boot SpringBoard signal-10 race; not a proven v101 regression, and
  the About guard remains unproven. UI still software-rendered.
- v102 (small hash-verified patch into v76-full at v101, kernel +
  probe.ps1 banner v102 + SHA256SUMS + hakios-small.apfs, bootargs 337
  bytes unchanged, RAM-only, no auto reboot, flash/wipe none;
  lock/Home/touch/buttons, gen8 GPU default-on, FPS overlay, battery,
  surface retry, action single-press HOME, push_surface nop, ML3 guard
  unchanged): HakiosMetal bundle built following ios-hyper
  darwin/userland/metal27.sh by hand (its scripts not run; plan in
  v102-gpu-userspace/PLUGIN-GATES-PLAN.md, build in v102-hakiosmetal/).
  DEVIATION: LLVM 23 (/usr/lib/llvm-23/bin, xnu-clang wraps it) instead
  of ios-hyper's pinned LLVM 21, which is not installed here; ld64.lld
  also needed an explicit -platform_version ios 16.0 16.5. Mesa 25.0.7
  compiler archives via mk-mesa.sh IOS_ARCH=arm64 (13 archives, -j2,
  workspace disk; tar --no-same-owner and the turnip mesa-venv
  meson 1.12.1/ninja 1.13.2 reused), A6XX core libhakios-metal.a via
  make ios MESA=1 IOS_ARCH=arm64, final link arm64 + chained fixups
  (LC_DYLD_CHAINED_FIXUPS present) of HakiosMetalCA.m + ca_paths.c +
  core + Mesa archives + metal2vulkan frontend.o (1561000, sha256
  6afa951eed738d3af232254045af3a3faa8e846778c0e75152cc4526709de7f0) +
  libadreno_metal_bridge.a (140306720, sha256
  2cbaae82c06987b8646ed7f2fd6b1cb292dc1f2c27eebfaae36a34f2e2b71b68),
  -dead_strip; header cpu-subtype rewritten to arm64e PAC ABI
  0x80000002, pacstrip (0 PAC rewrites, 4 hint-space kept), ldid -S
  (/tmp staging only via ldid-wrap). Bundle HakiosMetal 22887392 bytes,
  sha256 59a0b9a12a29e4a6e15fd3b77403b270f45ec4525f1c985599d30cd77a933c64
  (Mach-O arm64e PAC00 bundle, platform ios minos 16.0 sdk 16.5);
  Info.plist 814 bytes sha256
  3769fa7fadfa09da5aad20b0e07f09c92fb307fc1630b9dea394c0447f975dea.
  Turnip libvulkan_freedreno.dylib 17308784 bytes sha256
  96bdb0674bafea02ad48ce2d794dc324278456a25f8a991105d2611e956833f0
  (dlopen'd at runtime, not linked). ca-share
  QuartzCore-default.metallib still absent (optional path, log
  expected). Plug-in gate: metal_m2v default-on (!metal_m2v=0) with
  gate v102 metal_m2v default-on / no-metal2vulkan-linked log lines;
  fallthrough safety kept (failed open -> A6XX core refuses chip
  0x44050a01 -> nil device -> software road); hm_shown unchanged.
  camtl gate inert on Darwin 27 (window_server_fixes returns early),
  not changed.
- Kernel: publishAccelerator Metal naming default-on on gen8 boards
  (HAKIOS_HAS_GPU_GEN8 via hakios_board_has, board.h already included):
  mtl8=0 disables (gate v102 mtl8=0 log), metal=1 keeps the old road,
  otherwise metal=0 bootarg overridden with gate v102 metal default-on
  infiniti log and metal=1 for the existing IOAcceleratorES line;
  properties still set before registerService. Gate strings
  v101 -> v102 (drivers.c gate_v102_report with v101 result + v102
  gpu/metal line, buttons.c, input.c, adreno_gen8.c, vbat.c,
  MiniIOSurface.cpp; gate101 userspace name kept). Rebuilt exit 0
  (env.sh xnumake replica, BUILD_LTO=0, XNU_CLANG_DIR
  /usr/lib/llvm-23/bin, WIFI_OBJECT empty, -j2; MiniIOMobileFramebuffer
  /MiniIOSurface/input/drivers/buttons/vbat/adreno_gen8 recompiled,
  Mach-O arm64, 20080688 bytes, sha256
  d04243889bf0197bacf1d07b02257c741e47c00014ab6fcfc0a12a6dfdcb7d28;
  strings prove 27 gate v102 lines, 0 gate v101, gate v102 metal/mtl8
  lines; build log v102-build.log).
- Small image rebuilt losslessly: extracted v101 hakios-small.apfs
  (sha256 6b35a6ac1bd1b7691f4dfd0ea808dddcfd34a8f7399536163d28952cc612a304;
  extract root under /tmp as v99/v101, workspace fs strips setgid),
  added only lib/HakiosMetal.bundle/ (42705 root:root, as
  HakiosAudio.driver) with HakiosMetal (100775) + Info.plist (100644)
  and lib/libvulkan_freedreno.dylib (100775), rebuilt with
  mkapfs.py -z --plain fw, re-extracted and hash-compared: 192 files =
  old 189 + 3, every old entry hash/mode/uid/gid/symlink/root identical,
  additions exact (v102-hakiosmetal/make-v102-apfs.py). New
  hakios-small.apfs 28237824 bytes, sha256
  f1acc135e1640226fec443ba029d52105bdd71ee8736e7aec6ecc9b2390d2d74.
- Package infiniti-ramboot-probe-v102-patch-PRIVATE.zip (25231279
  bytes, sha256
  f82229e304e2a05e9ab6e6b5f7f9a4206b6b293dc314eedb5a0ed93be1f027cb);
  apply script hash-verifies every pre-existing file including the
  9 system chunks and bootargs (337 bytes), replaceable hashes prepend
  the v101 kernel/probe.ps1/SHA256SUMS/hakios-small.apfs (old lists
  kept), replaces kernel/probe.ps1/SHA256SUMS.txt/hakios-small.apfs,
  refuses on any mismatch, prints "Patch applied OK: folder is now
  v102"; probe.ps1 banner v102 with UTF-8 BOM (bug/why/change/screen/
  proof, body after banner byte-identical to v101). SHA256SUMS 19
  entries verified 19/19 (changed files direct, board.dts against the
  v77 patch copy, rest against local v76-full), zip integrity +
  extraction hashes verified, apply-script replaceable hashes
  dry-checked against actual v101 files
  (v102-hakiosmetal/make-v102-patch.py).
- Screen expectation: Home Screen + touch most likely if the boot wins
  the race; icons/animation may now be GPU-drawn (FPS overlay distinct
  rising, metalDevice non-nil) or the same software UI if the plug-in
  falls through to nil; measured risk is a half-working device
  aborting backboardd/SpringBoard (spinner/logo loop) instead of
  degrading. Sound grey, Wi-Fi/Bluetooth still off, 120 Hz -- not
  guaranteed. Proof: gate v102 metal default-on + gate v102 metal_m2v
  default-on lines, IOAcceleratorES metal=1, device: (metal2vulkan
  over Turnip), metal2vulkan status draws>0, gate62 metalDevice
  non-nil, dgpu worked >0 ms, FPS distinct, gate v102 lines,
  swapsShown, PRESSED, posted. Escape: mtl8=0 bootargs edit or the
  previous patch folder. Device result pending; no flash/wipe.
- GitHub: not updated - Metal on device not proven yet, not a proven
  big change.

## Probe v102 result + v103 HM_HIDDEN SpringBoard/iconservicesagent patch (2026-12-22)
- v102 on device (owner: Apple logo then black screen, FPS overlay 1/2,
  capture 10/20; logs probe-log-7c2ae407/log-3eec5453 and continuation
  probe-log-162fedab/log-d7fa9bd3): swapsShown 4, panel 120 Hz, touch
  reports 3124/posted 2411, metalDevice=NativeBridgeMetalDevice,
  IOAcceleratorES metal=1, backboardd metal2vulkan draws ran
  (c3 d3 p57, vk171), chronod/cameracaptured/FitnessWidget shown the
  device and did not crash. But SpringBoard died signal 6 15 times and
  iconservicesagent 13 times, every life: MPSDeviceComputePipelineState
  assertion "metallib not found: default.metallib for identifier
  com.apple.MetalPerformanceShaders.MPSImage" (14 metallib lines) --
  the MPS metallibs are left out of this system image, so a process
  that takes MPS with a device aborts; black screen, no Home Screen.
  Regression vs v100 (Home/touch/FPS/battery, software UI) caused by
  showing every process the device (hm_shown default); ios-hyper's own
  comment in HakiosMetalCA.m names this exact SpringBoard/SiriUICore
  abort road.
- v103 (small hash-verified patch into v76-full at v102, kernel +
  probe.ps1 banner v103 + SHA256SUMS + hakios-small.apfs, bootargs
  337 bytes unchanged, RAM-only, no auto reboot, flash/wipe none;
  lock/Home/touch/buttons, gen8 GPU + Metal naming default-on, FPS
  overlay, battery, surface retry, action single-press HOME,
  push_surface nop, ML3 guard unchanged): plug-in HM_HIDDEN =
  "Spotlight,SpringBoard,iconservicesagent" (v103-hakiosmetal/, gate
  v103 hidden log line when a process is not shown; metal_all=1 still
  shows every process). Hidden processes take the v100 software road;
  backboardd keeps the metal2vulkan device for compositing. Bundle
  rebuilt (build-bundle.sh, LLVM 23 deviation as v102) 22887392 bytes
  sha256 9eec8fd34a0c5ca997d6e028f62316bf7733c509ec6ca6f0dfc7c9aa3c248b22;
  strings prove gate v103 hidden/metal_m2v + HM_HIDDEN list. Small
  image rebuilt losslessly from v102 (make-v103-apfs.py): 192 files,
  only lib/HakiosMetal.bundle/HakiosMetal changed, mode/uid/gid/
  symlink/root identical; new hakios-small.apfs 28237824 bytes sha256
  9aef00761005f293337d37333a26c52fa1fb0bd2dde9a3518e23eb2a7130f457.
- Kernel: gate v102 -> v103 name/string only (drivers.c gate_v103_report
  with v102 result + v103 hidden line, buttons.c, input.c,
  adreno_gen8.c, vbat.c, MiniIOMobileFramebuffer.cpp, MiniIOSurface.cpp;
  gate101/gate99/gate95 historical names kept). Rebuilt exit 0
  (v103-build.sh, BUILD_LTO=0, llvm-23, WIFI_OBJECT empty, -j2; Mach-O
  arm64, 20080688 bytes, sha256
  f5353fa66ee7fe010edcc5664134d312b3622b84417abe9034449ea1ed4268f5;
  strings 27 gate v103, 0 gate v102; build log v103-build.log).
- Package infiniti-ramboot-probe-v103-patch-PRIVATE.zip (25231196
  bytes, sha256
  95de060c33f28b0422e28d820a1cb6162e69f5c8cd8a1e097815da1ba8676b86);
  apply script hash-verifies every pre-existing file including the
  9 system chunks and bootargs (337 bytes), replaceable hashes prepend
  the v102 kernel/probe.ps1/SHA256SUMS/hakios-small.apfs (old lists
  kept), replaces kernel/probe.ps1/SHA256SUMS.txt/hakios-small.apfs,
  refuses on any mismatch, prints "Patch applied OK: folder is now
  v103"; probe.ps1 banner v103 with UTF-8 BOM. SHA256SUMS 19/19,
  zip integrity + extraction hashes verified, replaceable hashes
  dry-checked against actual v102 files (make-v103-patch.py).
- Screen expectation: Home Screen + touch most likely if the boot wins
  the race; compositing may be GPU-drawn (backboardd device, FPS
  distinct rising, swapsShown rising) or the same software UI; sound
  grey, Wi-Fi/Bluetooth off, 120 Hz -- not guaranteed. Proof: gate v103
  hidden lines for SpringBoard + iconservicesagent, gate v103
  metal/metal_m2v, device: (metal2vulkan over Turnip) in backboardd,
  draws>0, SpringBoard alive (no signal 6 loop), swapsShown, PRESSED,
  posted. Device result pending; no flash/wipe.
- GitHub: not updated - not a proven big change yet (v102 regressed;
  v103 unproven on device).

## Probe v103 result + v104 HM_HIDDEN WidgetRenderer_Default patch (2026-12-22)
- v103 boot1 (owner: GPU a bit improved, dock blur, notification bar
  spinner; capture 9/20, logs probe-log-041b5503/log-6c02fab6):
  Home/touch reached, swapsShown 4054, panel 120 Hz, touch reports
  806/posted 628, gate v103 hidden for SpringBoard[32] +
  iconservicesagent[84/383], backboardd metalDevice=
  NativeBridgeMetalDevice, m2v draws ran (c4155 d4155), FPS 50-61
  before the crash. But WidgetRenderer_Default took the device 116
  times and died signal 6 every time at the same pc/lr right after the
  device line (device lines: WidgetRenderer 116, FitnessWidget 2,
  backboardd/cameracaptured/chronod 1 each). Notification swipe-down
  then killed SpringBoard[32] signal 10 (tid 252, pc-unslid 18c81d8e4),
  no respawn, spinner at 24 fps with backboardd alive -- display/GPU/
  backboardd death and push_surface assertion ruled out this boot;
  whether the widget crash loop caused the SpringBoard death is
  unproven, exact MPS/metallib cause for WidgetRenderer also unproven
  in this log (no metallib line for it).
- v103 boot2 (owner: Apple logo then black screen; capture 12/20 in
  probe-log-ece076ef, log-e54b827b): swapsShown 4, panel 120 Hz, touch
  reports 18/posted 4, device lines only backboardd + cameracaptured,
  gate v103 hidden lines 0, SpringBoard[32] alive but stuck (wait-state
  cpuMs rising, main wait), dgpu worked 0 ms. Known per-boot stall/race
  shape; not a proven v103 regression.
- v104 (small hash-verified patch into v76-full at v103, kernel +
  probe.ps1 banner v104 + SHA256SUMS + hakios-small.apfs, bootargs
  337 bytes unchanged, RAM-only, no auto reboot, flash/wipe none;
  lock/Home/touch/buttons, gen8 GPU + Metal naming default-on, FPS
  overlay, battery, surface retry, action single-press HOME,
  push_surface nop, ML3 guard unchanged): plug-in HM_HIDDEN =
  "Spotlight,SpringBoard,iconservicesagent,WidgetRenderer_Default"
  (v104-hakiosmetal/, gate v104 hidden log line; HM_HIDDEN now also
  wins over HM_SHOWN on the metal_all=0 road so hidden processes
  cannot be resurrected by the shown list; metal_all=1 still shows
  every process). Widgets take the software road; backboardd keeps
  the metal2vulkan device for compositing/dock blur. Bundle rebuilt
  (build-bundle.sh, LLVM 23 deviation as v102/v103) 22887392 bytes
  sha256 29d849dbfd5ad23bb1c46aaa6e34b3c94c113a892f1ea5fc2fae5272899cd66e;
  strings prove gate v104 hidden/metal_m2v + HM_HIDDEN list. Small
  image rebuilt losslessly from v103 (make-v104-apfs.py): 192 files,
  only lib/HakiosMetal.bundle/HakiosMetal changed, mode/uid/gid/
  symlink/root identical; new hakios-small.apfs 28237824 bytes sha256
  3378344357890410d452ffe67b82b98f2fb00f18011cbaa8f76efb8a3d50a5f2.
- Kernel: gate v103 -> v104 name/string only (drivers.c
  gate_v104_report with v103 result + v104 hidden line, buttons.c,
  input.c, adreno_gen8.c, vbat.c, MiniIOMobileFramebuffer.cpp,
  MiniIOSurface.cpp; gate101/gate99/gate95 historical names kept).
  Rebuilt exit 0 (v104-build.sh, BUILD_LTO=0, llvm-23, WIFI_OBJECT
  empty, -j2; Mach-O arm64, 20080688 bytes, sha256
  2df7956745d2a08b2e7b0d62230ea45d7e2a464a16a51a89fecda6c636dc4266;
  strings 27 gate v104, 0 gate v103; build log v104-build.log).
- Package infiniti-ramboot-probe-v104-patch-PRIVATE.zip (25231310
  bytes, sha256
  ca3ed2882625a175b3fc60787d9c324574d1fd63c73f03e339c5447e280a8144);
  apply script hash-verifies every pre-existing file including the
  9 system chunks and bootargs (337 bytes), replaceable hashes prepend
  the v103 kernel/probe.ps1/SHA256SUMS/hakios-small.apfs (old lists
  kept), replaces kernel/probe.ps1/SHA256SUMS.txt/hakios-small.apfs,
  refuses on any mismatch, prints "Patch applied OK: folder is now
  v104"; probe.ps1 banner v104 with UTF-8 BOM. SHA256SUMS 19/19,
  zip integrity + extraction hashes verified, replaceable hashes
  dry-checked against actual v103 files (make-v104-patch.py).
- Screen expectation: Home Screen + touch + dock blur most likely if
  the boot wins the race; widgets software-rendered, notification
  swipe may stay or the spinner may return (SpringBoard signal-10
  race not proven fixed); sound grey, Wi-Fi/Bluetooth off, 120 Hz --
  not guaranteed. Proof: gate v104 hidden lines (SpringBoard,
  iconservicesagent, WidgetRenderer_Default), no WidgetRenderer_Default
  device/signal-6 loop, gate v104 metal/metal_m2v, device:
  (metal2vulkan over Turnip) in backboardd, draws, swapsShown,
  SpringBoard alive after notification swipe, PRESSED, posted.
  Device result pending; no flash/wipe.
- GitHub: not updated - not a proven big change yet (v104 unproven
  on device).

## Probe v104 result + v105 restricted Metal default patch (2026-12-22)
- v104 on device (owner: lockscreen unlock spinner stuck; capture 7/20,
  logs probe-log-04a94904/log-fdbb8b60): swapsShown 2338, panel 120 Hz,
  touch reports 49/posted 38, WidgetRenderer_Default hidden once then
  runningboardd SIGKILL (signal-6 loop cured), backboardd device/draws
  ran, but SpringBoard[32] signal 10 at unlock (pc-unslid 18a47c26c)
  and 8 respawns signal 10 at same early pc-unslid 19f0fe72c. Only
  backboardd/cameracaptured/chronod/FitnessWidget took the device.
- v105 (small hash-verified patch into v76-full at v104, kernel +
  probe.ps1 banner v105 + SHA256SUMS + hakios-small.apfs, bootargs 337
  bytes unchanged, RAM-only, no auto reboot, flash/wipe none; baseline
  lock/Home/touch/buttons, gen8 GPU, Metal naming, FPS, battery,
  surface retry, action single-press, push_surface nop, ML3 guard
  unchanged): HakiosMetal restricted road is default (ios-hyper
  metal_all=0 road: window server + HM_SHOWN minus HM_HIDDEN +
  non-Apple apps; metal_all=1 escape), gate v105 hidden/metal_m2v.
  Bundle 22887296 bytes sha256
  cae38d5ec876835c4497c01589e429d6cbf9c5d712a1842a1ae2759ae10fab87;
  small image 28237824 bytes sha256
  a8c84c2ae8769a7449f799bea7786263e6a11842e90ad337377de9d5d428c1c7
  (192 files, only HakiosMetal changed, lossless verified). Kernel
  gate v104->v105 only, 20080688 bytes sha256
  01e63f5a8ddc277dab168b6d60ad4ddb8862fca28fde0ddf5b5f2b7d60f4ab20,
  build exit 0, strings 27 gate v105 / 0 gate v104, log v105-build.log.
- Package infiniti-ramboot-probe-v105-patch-PRIVATE.zip (25230081
  bytes, sha256
  e50778f8e6384accc7a5e99dbb3d5d050fc1b1a2414053ba65af0ea02ceda164);
  SHA256SUMS 19/19, zip integrity + extraction verified, replaceable
  v104 hashes dry-checked. Screen: Home + touch + dock blur most
  likely if race won; spinner/black may return, cure unproven.
  Sound grey, Wi-Fi/Bluetooth off, 120 Hz. Proof: gate v105 hidden,
  only backboardd device line, draws, swapsShown, SpringBoard alive
  after unlock. Device result pending; no flash/wipe.
- GitHub: not updated - not a proven big change yet.

## Probe v105 result + v106 iconpool patch (2026-12-22)
- v105 on device (owner: lockscreen -> spinner; capture 12/20,
  log-818a0918): swapsShown 4753, restricted road worked -- only
  backboardd shown the Metal device, gate v105 hidden for SpringBoard/
  iconservicesagent/WidgetRenderer_Default/chronod/cameracaptured/
  FitnessWidget -- but SpringBoard died signal 10 in 14 lives at
  CoreGraphics ERROR_CGRenderingBufferProvider_BufferIsNotBigEnough
  (pc-unslid 0x183b1c0d0), caller -[UIImage
  sbf_memoryMappedImageWithPool:] IMP unslid 0x1bc1da7d8, 128 KiB icon
  pool last byte fault KERN_MEMORY_ERROR, wired ~5.2 GB, free ~30 MB.
  Caller has a nil fallback.
- v106 (small hash-verified patch into v76-full at v105, kernel +
  probe.ps1 banner v106 + SHA256SUMS + hakios-small.apfs, bootargs 337
  bytes unchanged, RAM-only, no auto reboot, flash/wipe none; baseline
  lock/Home/touch/buttons, gen8 GPU, restricted Metal default, FPS,
  battery, surface retry, action single-press, push_surface nop, ML3
  guard unchanged): new standalone lib/libhakios-iconpool.dylib
  (v106-hakiosmetal/inject_iconpool-v106.c, arm64e, pacstrip, ldid -S,
  install_name /hakios/lib/libhakios-iconpool.dylib, 51328 bytes
  sha256 d266f9f51b73753a18219d5e677ccff0f54089d1fbb9b93263bd4df5b1cedd32;
  strings + disassembly verified: exact IMP-unslid compare
  0x1bc1da7d8 via dladdr + dyld image slide, refuse returns nil).
  Constructor SpringBoard only; installs only if UIImage
  sbf_memoryMappedImageWithPool: exists, returns object, IMP-slide ==
  0x1bc1da7d8, else "gate v106 iconpool: left alone ..." and nothing
  touched; installed/refused log lines via /dev/console. etc/inject.conf
  gains exactly one appended line "/hakios/lib/libhakios-iconpool.dylib
  SpringBoard" (existing lines byte-exact). HakiosMetal bundle gate
  v105 -> v106 rename only (plugin copy, 3 gate strings), rebuilt
  22887296 bytes sha256
  04af0ed7981e996fd74456f0db1a29f23bdc4b2ca08bf8c7abe2243250c77bfe,
  strings 3 gate v106 / 0 gate v105. Small image 28246016 bytes sha256
  99c0f93b35de44d308c910f702e5c546cf3fc47cd3664441a2d9d5265ff88ff4
  (193 files = 192+1, only HakiosMetal + inject.conf changed, iconpool
  added mode 100775 uid/gid 0, mode/uid/gid/symlink/root identical
  otherwise, lossless verified, make-v106-apfs.py).
- Kernel: gate v105 -> v106 strings in drivers.c/buttons.c/input.c/
  adreno_gen8.c/vbat.c/MiniIOMobileFramebuffer.cpp/MiniIOSurface.cpp,
  drivers.c gate report extended with v105 result + v106 iconpool line
  (inside the existing springboard-crash string). Rebuilt exit 0
  (v106-build.sh, log v106-build.log; Mach-O arm64, 20097072 bytes,
  sha256 a6210411ad5f2d7ccd68b3bace9ed08697a823172814270e51ab9e20f3d20778;
  strings 27 gate v106, 0 gate v105).
- Package infiniti-ramboot-probe-v106-patch-PRIVATE.zip (25235068
  bytes, sha256
  200bd2c95efc7ce0fee1f099cd6091c6c248bd2fa54aa843dcfd80accef6706c);
  SHA256SUMS 19/19, zip integrity + extraction verified, replaceable
  v105 hashes dry-checked, apply hash-verifies incl 9 chunks +
  bootargs 337, prints "Patch applied OK: folder is now v106", banner
  v106, RAM-only, no auto reboot (make-v106-patch.py).
- Screen expectation: lock -> Home + touch + dock blur most likely if
  gate v106 iconpool installed + refused and the race is won; icons may
  be blank/slow on the non-pooled road, spinner/black may return if
  left alone or a widget signal-10 continues; sound grey,
  Wi-Fi/Bluetooth off, 120 Hz -- not guaranteed. Proof: gate v106
  iconpool installed + refused (or left alone + reason), gate v106
  hidden, only backboardd device line, draws, swapsShown, SpringBoard
  alive after unlock, PRESSED, posted. Device result pending; no
  flash/wipe.
- GitHub: not updated - not a proven big change yet.

## Probe v106 result + v107 120 Hz publish / GPU floor / ringer guard patch (2026-12-22)
- v106 on device (owner: FPS max 61/61, About opens, UI not fully
  optimised, sound absent, Wi-Fi/Bluetooth broken, notification +
  blur present but blur not perfect everywhere, ring button in
  notification/control centre -> spinner; capture 20/20, logs
  probe-log-1e8509dd/log-88fb789a): swapsShown 13796, panel 120 Hz
  (periodUs ~8296), touch reports 2078/posted 1454, iconpool
  installed+refused, only backboardd shown Metal device, m2v draws
  ran, buttons volume up/down + action + power PRESSED proven.
  Ring death proven in log: tap gesture 120 at 26499,25744, then
  SpringBoard[32] signal 10, faulting tid 3634 in _strcspn
  pc-unslid 0x187ea2c90 far 0x2416d03d6 under os_log
  (_os_log_fmt_compose) from ___58-[SBRingerControl
  _avsc_setRingerMuted:reason:clientType:]_block_invoke frame
  unslid 0x22758c42c (symbolicated in 27.2 dyld cache with ipsw
  a2s): bad C-string pointer in ringer os_log, no audio route.
  UI cap proven: fb-state refreshHz 60 every capture,
  vsyncDelivered +904/15 s (~60/s) vs panelHz 120; GPU gov mostly
  422 MHz floor. Blur imperfect: SpringBoard/iconservicesagent/
  WidgetRenderer hidden from Metal (MPS metallib missing, v102
  abort proof), only backboardd composites on GPU.
- v107 (small hash-verified patch into v76-full at v106, kernel +
  probe.ps1 banner v107 + SHA256SUMS + hakios-small.apfs, bootargs
  337 bytes unchanged, RAM-only, no auto reboot, flash/wipe none;
  baseline lock/Home/touch/buttons, gen8 GPU, restricted Metal,
  iconpool, FPS, battery, surface retry, action single-press,
  push_surface nop, ML3 guard unchanged): (1) MiniIOMobileFramebuffer
  refreshHz() publishes 120 Hz mode+vsync on gen8 boards
  (fb_hz=N wins, fb_hz=60 escape; gate v107 display published
  refresh line; mode/intervals/armVSync all read the one value).
  (2) GPU governor drawing floor GOV_LEAST 422->578 MHz, rest 222.
  (3) SpringBoard dylib (libhakios-iconpool, 51344 bytes sha256
  91f6a05216af050306b0d15138f4060e7a1ebffda843fd86e926c549119336bc)
  also refuses -[SBRingerControl
  _avsc_setRingerMuted:reason:clientType:] if class/method exist
  and type encoding returns void (gate v107 ringer
  installed/refused, else left alone + reason; ring toggle inert,
  sound still broken, no fake audio enable). Small image
  28246016 bytes sha256
  9f913c6cb640fe1a8a19972647b5cb2e18035f6a3ffd34e59b3eb37f299d330a
  (193 files, only HakiosMetal bundle + iconpool dylib changed,
  lossless verified). Kernel 20113496 bytes sha256
  b6915f22f05a54909586afca0f9a6d38dbb7fbb418d5a73186939ea9077305bf,
  build exit 0, strings 28 gate v107 / 0 gate v106, v107-build.log.
- 165 Hz / fully GPU (owner asked): NOT fake-enabled. Panel scan
  measured 120 Hz and kernel has no DSI panel mode switch, so
  publishing 165 would lie; gate v107 display line records this,
  next step is DSI/AD296 165 Hz timing switch, then fb_hz follows
  measured scan. Fully-GPU UI needs MPS metallib
  (com.apple.MetalPerformanceShaders.MPSImage) in system image so
  SpringBoard/iconservicesagent/WidgetRenderer can be shown the
  device; until then backboardd GPU compositing only, vibrant
  blur plain. Wi-Fi/Bluetooth/sound unchanged.
- Package infiniti-ramboot-probe-v107-patch-PRIVATE.zip (25237644
  bytes, sha256
  ab7916a3243cc0e2431cca8f2466d297cbcf98181e522659a0e559150ebcd3f0);
  SHA256SUMS 19/19, zip integrity + extraction verified,
  replaceable v106 hashes dry-checked, apply hash-verifies incl
  9 chunks + bootargs 337, prints "Patch applied OK: folder is
  now v107", banner v107, RAM-only, no auto reboot.
- Screen expectation: lock -> Home + touch + blur most likely,
  swipe smoother, FPS distinct/swap may pass 61, ring button
  inert instead of spinner; spinner/black may return, not
  guaranteed. Sound grey, Wi-Fi/Bluetooth off, 120 Hz (not 165).
  Proof: gate v107 display published refresh 120, fb-state
  refreshHz 120, vsyncDelivered ~1800/15 s, dgpu gov at least
  578 while drawing, gate v107 ringer installed + refused after
  ring tap with SpringBoard alive, gate v107 hidden/iconpool,
  swapsShown, PRESSED, posted. Device result pending; no
  flash/wipe.
- GitHub: not updated - v106 Home/About/notification/blur is
  incremental on the already-published Home Screen state and
  v107 unproven on device; push only on a proven big change.

## Probe v107 result + v108 60 Hz revert patch (2026-12-22)
- v107 on device (owner: FPS max 21/21, lock/Home Screen never
  appeared, only battery icon + gesture bar, rest black; capture
  20/20, logs probe-log-5be6fe77/log-467db18f): swapsShown 3142
  (v106: 13796), refreshHz 120 + vsyncDelivered 22489 (~120/s) +
  panelHz 120 periodUs 8296 -- the 120 Hz publish itself worked --
  but the third full-screen IOSurface alloc failed from the start
  and never recovered: 2673 alloc-fail lines (surfaces 3-4, 17 MB,
  kept pieces 0 to evict, retry still no memory), metal2vulkan
  draws stopped at c26/d26 (v106 c15097), frame timing 20/s with
  37.5 ms GPU fence wait, old surface presented (battery icon +
  gesture bar). SpringBoard[32]/backboardd[37] one life each, no
  crash; touch reports 2812/posted 1934; ringer guard left alone
  (SBRingerControl method not found at constructor time, inert);
  GPU floor 578 never engaged (no drawing work). Memory pressure
  chronic as v106 (free ~30 MB, wired ~5.2 GB); at 120 Hz the
  in-flight surface request landed before any kept piece existed.
  Log buffer filled by the fail storm (capture 13-20 same size).
- v108 (small hash-verified patch into v76-full at v107, kernel +
  probe.ps1 banner v108 + SHA256SUMS + hakios-small.apfs, bootargs
  337 bytes unchanged, RAM-only, no auto reboot, flash/wipe none;
  baseline lock/Home/touch/buttons, gen8 GPU, restricted Metal,
  iconpool, FPS, battery, surface retry, action single-press,
  push_surface nop, ML3 guard unchanged): (1) refreshHz() default
  back to 60 Hz (v106 road; fb_hz=N wins, fb_hz=120 escape kept
  for a later test once a full-screen surface is reserved before
  the memory collapse). (2) Surface alloc-fail log lines
  rate-limited (first 5, then every 500th with count; log-only).
  (3) GPU governor floor 578 MHz + ringer guard kept (both inert
  in v107, first real test now). Bundle 22887296 bytes sha256
  fce30c3b90ea94a778fc7fc29c9d21fbf747054c672a0d48dbb41f0480f95037,
  iconpool 51344 bytes sha256
  3cd545b2306371e24ae44b2c88428afa50b596929d5dfee9b3163353eb421a16,
  gate v108 rename only. Small image 28246016 bytes sha256
  80bac07283c0f03d1219f3626abe11c91bfe429ba48e61dbd36f213cf1fa613f
  (193 files, only bundle + iconpool changed, lossless verified).
  Kernel 20113536 bytes sha256
  74fdfef79f34c263612702b55ad36802326e33eb24cad8cb164b540594d822c8,
  build exit 0, strings 28 gate v108 / 0 gate v107, v108-build.log.
- Package infiniti-ramboot-probe-v108-patch-PRIVATE.zip (25238010
  bytes, sha256
  dc53f6e77d96f4d3f263d86b3e3da78082c20640f27dd6ff5a68206389ce28ac);
  SHA256SUMS 19/19, zip integrity + extraction verified,
  replaceable v107 hashes dry-checked, apply hash-verifies incl
  9 chunks + bootargs 337, prints "Patch applied OK: folder is
  now v108", banner v108, RAM-only, no auto reboot.
- Screen expectation: lock -> Home + touch + blur most likely
  (v106 road), FPS overlay to ~61/61, ring button may still
  spinner (guard inert in v107, method lookup timing unfixed);
  spinner/black may return, not guaranteed. Sound grey,
  Wi-Fi/Bluetooth off, panel 120 Hz, UI clock 60 Hz. Proof:
  gate v108 display published refresh 60, fb-state refreshHz 60
  + panelHz 120, swapsShown back in v106 range, gate v108
  hidden/iconpool, only backboardd device, draws, dgpu gov at
  least 578 while drawing, PRESSED, posted. Device result
  pending; no flash/wipe.
- GitHub: not updated - v108 is a revert of an unproven change,
  not a proven big change; push only on a proven big change.

## Probe v108 not run + v109 re-issue patch (2026-12-22)
- v108 on device: NOT RUN. Owner reported lockscreen unlock ->
  spinner, capture 7/20, logs probe-log-41cd0162/log-c6ef162f, but
  probe banner is v107, all gate lines v107, refreshHz 120,
  swapsShown 2168 at capture 7 -- folder was still at v107, the
  v108 60 Hz revert was never applied. In that v107 boot SpringBoard
  died signal 10 at the unlock swipe (gesture swipe-up posted, then
  SpringBoard[178] signal 10); earlier lives 32/149 also signal 10.
- v109 (small hash-verified patch into v76-full at v107 or v108,
  kernel + probe.ps1 banner v109 + SHA256SUMS + hakios-small.apfs,
  bootargs 337 bytes unchanged, RAM-only, no auto reboot, flash/wipe
  none; baseline unchanged): same content as v108 (published refresh
  60 Hz default, fb_hz=120 escape, surface alloc-fail log rate-limit,
  GPU floor 578 MHz + ringer guard kept), gate/banner renamed v109.
  Apply replaceable hashes prepend v108, v107 and older retained, so
  a folder still at v107 applies directly; instructions say do not
  run 1-probe.cmd unless "Patch applied OK: folder is now v109".
  Bundle 22887296 bytes sha256
  a910f63d0484f283d885c01d6f43acc85fb1e12f83e099253b967ca18f954ef2,
  iconpool 51344 bytes sha256
  4c018d117773effeebd21bbd889cb43d8979d0a9600075369b5f107bc38991cd,
  gate v109 rename only. Small image 28246016 bytes sha256
  5cc50d81c0e1b9ad375a4daffe4e1b2a67f9564d651a767ef7ba2bf4d7b8534f
  (193 files, only bundle + iconpool changed, lossless verified).
  Kernel 20113536 bytes sha256
  6a85f992f75d8dfa840f73a5606bb9675422afa2856b429f29e044ae47d50ef8,
  build exit 0, strings 28 gate v109 / 0 gate v108, v109-build.log.
- Package infiniti-ramboot-probe-v109-patch-PRIVATE.zip (25237559
  bytes, sha256
  81d51f64a9bf737d45e4dd2088c9be6e71d96b5f5d22a6a87b348186af257862);
  SHA256SUMS 19/19, zip integrity + extraction verified, replaceable
  v108 hashes dry-checked, apply hash-verifies incl 9 chunks +
  bootargs 337, banner v109, RAM-only, no auto reboot.
- Screen expectation: lock -> Home + touch + blur most likely
  (v106 road), FPS ~61/61; spinner/black may return, not
  guaranteed. Sound grey, Wi-Fi/Bluetooth off, panel 120 Hz, UI
  clock 60 Hz. Proof: banner v109, gate v109 display published
  refresh 60, fb-state refreshHz 60 + panelHz 120, swapsShown,
  gate v109 hidden/iconpool, only backboardd device, draws, PRESSED.
  Device result pending; no flash/wipe.
- GitHub: not updated - re-issue of unproven v108, not a proven big
  change; push only on a proven big change.

## Probe v109 result + v110 surface reserve patch (2026-12-22)
- v109 on device (owner: Apple logo stuck, power pressed twice ->
  lockscreen, clock blinking, FPS max 21/21; capture 20/20, logs
  probe-log-27ff3545/log-4cea082a): banner/gate v109, refreshHz 60
  every capture, panelHz 120 -- the 60 Hz revert DID run -- yet
  swapsShown only 3538 (v106: 13796), flat 20 swaps/s, fps lines
  20-21/s, full-screen surface alloc failing from the start
  (fail #10500, surfaces 3-4, 17 MB, kept pieces 0), dgpu worked
  ~0 ms, layers/dispPower toggling (clock blink), freeMB 25-101.
  SpringBoard windows 14, iconpool installed+refused, only
  backboardd shown the Metal device, ringer guard left alone.
  Conclusion: the v107 regression was NOT the 120 Hz publish
  alone; the third full-screen surface never lands under the
  chronic memory pressure and compositing presents the old
  surface at 20 fps.
- v110 (small hash-verified patch into v76-full at v109, kernel +
  probe.ps1 banner v110 + SHA256SUMS + hakios-small.apfs, bootargs
  337 bytes unchanged, RAM-only, no auto reboot, flash/wipe none;
  baseline lock/Home/touch/buttons, gen8 GPU, restricted Metal,
  iconpool, FPS, battery, surface retry, action single-press,
  push_surface nop, ML3 guard unchanged): (1) surface reserve in
  MiniIOSurface surfaceMemory() -- on the first fresh big-surface
  allocs, while memory is plentiful, up to 2 extra same-size
  pieces are allocated into the kept pool, clear and ready
  (gate v110 reserve line, bounded 4 tries), so in-flight frames
  reuse reserved memory instead of failing; (2) GPU governor
  drawing floor GOV_LEAST back to the proven v106 422 MHz (index
  5; the v107 578 raise never engaged, gov worked ~0). Refresh
  stays 60 Hz published (fb_hz=120 escape), ringer guard kept
  (left alone/inert). Bundle 22887296 bytes sha256
  222b5ab50af68e98d46cbbca3aa42b5b661fd2332d24fcc48ca1b6c7e1f3d281,
  iconpool 51344 bytes sha256
  cf0d7331115614bddcee26541322d53cb5371f4f1ed6ef18ee906cf8672c9030,
  gate v110 rename only. Small image 28246016 bytes sha256
  8e32eaec99fa82463a500d118dbdcc7695868868f44684e28e5aa22b7397ba10
  (193 files, only bundle + iconpool changed, lossless verified).
  Kernel 20113616 bytes sha256
  9b4c0d02b14eed94666ecd261be632f7c7b626cc67630ec057e89b06920f0d96,
  build exit 0, strings 29 gate v110 / 0 gate v109, v110-build.log.
- Package infiniti-ramboot-probe-v110-patch-PRIVATE.zip (25238634
  bytes, sha256
  18ef400b79efdda3f0810198deb83d669ff998d535b236141b9b5eedc7c125fa);
  SHA256SUMS 19/19, zip integrity + extraction verified,
  replaceable v109 hashes dry-checked, apply hash-verifies incl
  9 chunks + bootargs 337, prints "Patch applied OK: folder is
  now v110", banner v110, RAM-only, no auto reboot.
- Screen expectation: lock -> Home + touch + blur most likely,
  FPS overlay back toward ~61/61, clock steady; 20 fps/black may
  return if the reserve does not land -- not guaranteed. Sound
  grey, Wi-Fi/Bluetooth off, panel 120 Hz, UI clock 60 Hz.
  Proof: banner v110, gate v110 reserve kept 2/2, gate v110
  display published refresh 60, fb-state refreshHz 60 + panelHz
  120, swapsShown v106 range, surface fail count low, gate v110
  hidden/iconpool, only backboardd device, draws, PRESSED.
  Device result pending; no flash/wipe.
- GitHub: not updated - v110 unproven on device, not a proven big
  change; push only on a proven big change.

## Probe v110 result (2026-12-22)
- v110 on device (owner report + logs probe-log-d3b5f297 /
  log-2cb21012): FPS overlay max 61/61; clock top-left,
  battery top-right; many widgets white, some loaded with
  blur; Settings > Sounds & Haptics volume slider moves
  left/right; ring mode from Notification Center no longer
  shows the spinner; About page opens; Control Center opens;
  action-button single press goes directly to the Home
  Screen; power menu opens with Power+Volume Up and
  Power+Volume Down.
- Still broken: Wi-Fi not fixed; Bluetooth Settings does
  not open and Settings hangs (closing from Recents and
  reopening recovers); no Camera app; volume panel does
  not appear on Volume Up/Down alone; sound still broken.
  Full GPU/UI acceleration and 165 Hz remain unproven.
  RAM-only; no flash/wipe.
- GitHub: status/docs updated to v110 at owner request;
  only safe code/docs published, no firmware/metallib/
  private package/binary/log.

## Probe v111 patch + result (2026-12-22)
- v111 (small private patch into v76-full at v110, 30762202 bytes,
  sha256 4a98dadb514cb87563323b0f34ba323e6d9ee6a7b336c450580d3673fe24928c;
  banner v111, bootargs 337 bytes unchanged, RAM-only, no auto
  reboot): Bluetooth GENI SE18 UART wiring (pins 24-27, sw-ctrl 18,
  BT_EN ppid 0x98d, clocks/supplies), brhbtfw20.tlv/brhbtnv20.bin
  in small image fw/, default bt=2; MPSImage default.metallib
  (18.3 MB) staged in share/mps/ only, Metal-hidden baseline
  unchanged (lookup redirect not done, no fake fully-GPU).
  Small image 33890304 bytes, 196 files; SHA256SUMS 19/19.
- v111 on device (owner: touch on lock screen -> spinner,
  lock>spinner twice, then spinner stuck; capture 20/20, logs
  probe-log-b7128dd8/log-30dee4d9): swapsShown 5868, SpringBoard
  signal 10 x3 (176 signal 10 total, dyld cache page unmapped);
  v110 had signal 10 zero, swapsShown 15597. Bluetooth proven not
  the cause: bt-uart found no owned enable GPIO channel for PPID
  0x98d and finished, controller never powered, no HCI. Metallib
  unused (no gate v111 mps line) but staged size grew RAM-resident
  small image 28.2 -> 33.9 MB under chronic memory pressure.
- GitHub: not updated - regression, no proven big change.

## Probe v112 patch (2026-12-22)
- v112 (small private patch into v76-full at v111, 25443800 bytes,
  sha256 6a1456b77355d78a128866e096370e0e147e56e5f740e77d2b24529c427852e7;
  banner v112, bootargs 337 bytes unchanged, RAM-only, no auto
  reboot): only the staged share/mps/MPSImage-default.metallib
  removed; small image 33890304 -> 28553216 bytes, 196 -> 195
  files, all other files verified identical. Bluetooth wiring and
  brh firmware kept, v110 baseline unchanged, gate renamed v112.
  SHA256SUMS 19/19, zip integrity + extraction hash verified.
- Screen expectation: lock -> Home + touch, FPS ~61/61, no spinner;
  Bluetooth still will not open (enable GPIO channel gate pending),
  widgets may stay white, Wi-Fi/sound unchanged. Not guaranteed;
  per-boot dyld race not fully excluded, v112 log is the proof.
  Device result pending; no flash/wipe.
- GitHub: not updated - unproven on device, not a proven big change.

## Probe v112 result + v113 baseline-restore patch (2026-12-22)
- v112 on device twice: colour bars stuck both runs (owner photo),
  logs probe-log-118e3c7d/log-4b458094: banner/gate v112 ran,
  swapsShown 0, SpringBoard signal 6 x13 same pc-unslid
  0x23cbf41fc every life, gate hidden line for SpringBoard absent
  (v110 had it, swapsShown 15597, FPS 61/61, zero SB crash).
  Metallib removal did not restore baseline; v111 bundle as a
  whole (BT kernel wiring + brh firmware in small image) regressed.
  BT never powered (no owned enable GPIO channel PPID 0x98d).
- v113 (small private patch into v76-full at v112, 25237969 bytes,
  sha256 150675e81e64e81b7d726364261d97d03a836270797a0f828cab487d5cddb7c7;
  banner v113, bootargs 337 bytes unchanged, RAM-only, no auto
  reboot): exact proven v110 kernel + small image restored, gate
  v110->v113 same-length rename only (kernel 43, bundle/iconpool),
  193 files, only bundle+iconpool changed vs v110, SHA256SUMS 19/19,
  zip integrity + extraction verified. BT deferred to next gate.
- Screen expectation: lock -> Home + touch, FPS ~61/61, widgets may
  stay white, Wi-Fi/sound/BT unchanged. Not guaranteed.
  Proof: banner v113, gate v113 hidden SpringBoard, swapsShown v110
  range, no SpringBoard signal 6/10. Device result pending.
- GitHub: not updated - regression restore, no proven big change.

## Probe v113 result + v114 exact-bytes patch (2026-12-22)
- v113 on device: colour bars, boot did not reach lock/Home
  (owner photo, logs probe-log-a0849ab0/log-9b9fb742, capture
  sent at 8/20): banner/gate v113 ran, swapsShown 0,
  SpringBoard signal 6 x14 same pc-unslid 0x23cbf41fc,
  gate hidden line only for cameracaptured, absent for
  SpringBoard. v113 was exact v110 content with same-length
  gate v110->v113 string rename in kernel/bundle/iconpool.
- v114 (small private patch into v76-full at v113, 25238169
  bytes, sha256 90dfb34d9077a459be3ffe8a4441b717b1e856ace8f38ff20dab7938437a96d5;
  banner v114, bootargs 337 bytes unchanged, RAM-only, no
  auto reboot): exact proven v110 kernel + small image bytes
  restored with NO rename (gate lines say v110), isolating
  whether the string rename / rebuilt image broke the
  baseline or this is per-boot variance. SHA256SUMS 19/19,
  zip integrity verified.
- Screen expectation: lock -> Home + touch, FPS ~61/61 if
  rename was the cause; colour bars may return if per-boot
  race. Not guaranteed. Proof: banner v114, gate v110
  hidden SpringBoard, swapsShown v110 range, no SB signal.
  Device result pending; no flash/wipe.
- GitHub: not updated - regression restore, no proven big change.

## Probe v114 result + v115 trim patch (2026-12-22)
- v114 on device (owner: unlock swipe -> spinner; logs
  probe-log-ecb23abb/log-40e02a02): banner v114, gate v110 lines,
  lock reached, swapsShown 3146, gate v110 hidden SpringBoard
  present, reserve kept 2/2, FPS up to ~58 then 24/s spinner.
  SpringBoard[32] signal 10 x1 (pc-unslid 0x1c3456260, far 0,
  abort), freeMB 24-42. Exact proven v110 bytes also failed, so
  the v113 gate rename was NOT the cause; per-boot variance under
  chronic memory pressure is proven. Same log crash-loopers:
  installcoordinationd signal 6 x12, adid signal 11 x12,
  calaccessd signal 6 x7 (launchd respawn churn).
- v115 (small private patch into v76-full at v114, 25237930 bytes,
  sha256 0887be0fddf6e2c44d1fd84d06754f32d749ae95c86ccbb47ae996e800d54d7f;
  banner v115, bootargs 337 bytes unchanged, RAM-only, no auto
  reboot): exact v110 kernel; small image 28246016 bytes, 193
  files, identical except libhakios-iconpool.dylib rebuilt
  (51904 bytes) with gate v115 trim: SpringBoard-injected thread
  SIGSTOPs only installcoordinationd/calaccessd/adid (proven
  crash-loopers; SIGKILL would respawn), 10 rounds, plus gate
  v115 memory free/wired/active/inactive/compressor log before/
  after/final. Iconpool + ringer guards kept, gate v115 rename in
  dylib only. SHA256SUMS 19/19, zip integrity + extraction verified,
  replaceable v114 hashes dry-checked.
- Screen expectation: lock -> Home + touch most likely, FPS
  ~61/61, widgets may stay white, Wi-Fi/sound/BT unchanged. Not
  guaranteed. Proof: banner v115, gate v115 trim stopped lines,
  gate v115 memory, gate v110 hidden SpringBoard, swapsShown
  v110 range, no SpringBoard signal. Device result pending.
- GitHub: not updated - unproven, no proven big change.

## Probe v115 result + v116 trim patch (2026-12-22)
- v115 on device (owner video/photos + logs probe-log-10e3cb81/
  log-b7577793): Home, Phone keypad, Control Center (blur, 67%
  charging), Settings/About (iOS 27.2, iPhone 11 profile) reached;
  widgets white (Notes/Photos), FPS overlay 0/61 idle to ~50/60 in
  Settings, app-switcher Safari card white. Then spinner again:
  swapsShown 13170, SpringBoard[32] signal 10 (pcRead err 14, dyld
  page unmapped), freeMB 23-55, wire ~5.1 GB. Trim only stopped
  calaccessd/adid every round; installcoordinationd never matched
  (p_comm truncates long names) -- our defect. hybridsearchd
  signal 5 x3 crash-loop; iconservicesagent abort writing (disk
  full CoreData errors) in same log.
- v116 (small private patch into v76-full at v115, 25238271 bytes,
  sha256 4efab2815c841c6f9f74081201509d6e02cdd3bbf361abea00d9eee7e6672bc5;
  banner v116, bootargs 337 bytes unchanged, RAM-only, no auto
  reboot): exact v110 kernel; small image 28246016 bytes, 193
  files, identical except iconpool dylib rebuilt (51952 bytes):
  gate v116 trim prefix-matches crash-loopers (installcoordinationd/
  calaccessd/adid/hybridsearchd) + account/store/location daemons
  (itunesstored/akd/searchd/geod/carkitd/siriactionsd/duetexpertd/
  medialibraryd), SIGSTOP only, starts 2 s, rounds every 10 s x30,
  gate v116 memory log. SHA256SUMS 19/19, zip integrity verified,
  replaceable v115 hashes dry-checked.
- Screen expectation: lock -> Home + touch most likely, FPS ~61/61,
  widgets may stay white, Wi-Fi/sound/BT unchanged. Not guaranteed.
  Proof: banner v116, gate v116 trim/memory, gate v110 hidden
  SpringBoard, swapsShown v110 range, no SpringBoard signal.
  Device result pending; no flash/wipe.
- GitHub: not updated - unproven, no proven big change.

## Probe v116 result + v117 bsinit guard patch (2026-12-23)
- v116 on device (owner: spinner stuck; logs probe-log-927df31d/
  log-6a1d9dcc, capture 20/20): banner v116, swapsShown only 1556,
  SpringBoard signal 10 in all 16 lives at same pc-unslid
  0x180429bf4, symbolicated (ipsw dyld a2s, local 27.2 cache) to
  libobjc iteratePropertyAttributes under property_copyAttributeValue
  under +[BSAbstractDefaultDomain initialize] (frame unslid
  0x18fdd93c4, IMP start 0x18fdd9198) under SBSystemAppMain. Died
  before gate v110 hidden SpringBoard (absent; only cameracaptured)
  and before trim ever ran (trim installed x16, memory/round lines
  zero), freeMB 1347-1553 -- not the low-free road. Same boot mass
  daemon signal-10 translation faults: 195 crashes total
  (PosterBoard x58, backboardd/wifianalyticsd/symptomsd/rapportd/
  accessoryd/sharingd x15 each) vs 12 in v110 good boot. Per-boot
  dyld-cache fault road; SB-visible gate is that initialize.
- v117 (small private patch into v76-full at v116, 25239131 bytes,
  sha256 7bf12beddf6ca1c4eb86904effac76d466a3886843704008cc8fe3e0831e1c8f;
  banner v117, bootargs 337 bytes unchanged, RAM-only, no auto
  reboot): exact v110 kernel; small image 28246016 bytes, 193 files,
  identical except iconpool dylib rebuilt (52000 bytes): gate v117
  bsinit refuses +[BSAbstractDefaultDomain initialize] only on exact
  IMP unslid 0x18fdd9198 match (dladdr+slide, void check, left-alone
  log otherwise), sb-constructor memory log; trim/iconpool/ringer
  unchanged. SHA256SUMS 19/19, zip integrity + extraction verified,
  replaceable v116 hashes dry-checked.
- Screen expectation: lock -> Home + touch, FPS ~61 if guard passes
  the gate; spinner may stay/move later if defaults missing, widget
  may stay white, Wi-Fi/sound/BT unchanged. Not guaranteed.
  Proof: banner v117, gate v117 bsinit installed/refused, gate v117
  trim/memory, gate v110 hidden SpringBoard, swapsShown v110 range,
  no SpringBoard signal. Device result pending; no flash/wipe.
- GitHub: not updated - unproven, no proven big change.

## Probe v117 result + v118 WirelessRadioManager job removal (2026-12-23)
- v117 on device: colour bars stuck (owner photo), logs
  probe-log-b3f5efbe/log-006e216e, capture sent 7/20, log size
  constant 209532 after panic. Kernel PANIC: userspace panic
  unexpected exec of non-platform binary
  /usr/sbin/WirelessRadioManagerd [80], ~2 s after launchd,
  before any frame/fb-state/gate v117 line (zero gate v117 lines;
  backboardd signal 10 early, SpringBoard started, no frame).
  Binary in rootfs is adhoc signed (CD flags 0x2), no team id, so
  miniamfi should mark it platform; marking failed that boot
  (per-boot fault road; first such panic in all logs).
- v118 (small private patch into v76-full at v117, 25239347 bytes,
  sha256 ea759e2f3edd286da3ff4f0e9ba17d5e940c7c674a2f64274c01367f1115ef60;
  banner v118, bootargs 337 bytes unchanged, RAM-only, no auto
  reboot): exact v110 kernel; small image 28246016 bytes, 193
  files, identical except iconpool dylib rebuilt (52000 bytes,
  gate v118 bsinit/trim/memory, same guards) and
  jobcache/launchd.plist with com.apple.WirelessRadioManager job
  removed (489 -> 488 jobs; launchd takes jobs from this cache,
  radio coex not needed while Wi-Fi/BT broken). SHA256SUMS 19/19,
  zip integrity + extraction verified, replaceable v117 hashes
  dry-checked, final APFS job count/absence verified.
- Screen expectation: lock -> Home + touch most likely, FPS ~61;
  spinner/colour bars may return on another per-boot fault, widget
  may stay white, Wi-Fi/sound/BT unchanged. Not guaranteed.
  Proof: banner v118, no WirelessRadioManager panic, gate v118
  bsinit/trim/memory, gate v110 hidden SpringBoard, swapsShown
  v110 range, no SpringBoard signal. Device result pending.
- GitHub: not updated - unproven, no proven big change.

## Probe v118 result + v119 bsinit fault-guard patch (2026-12-23)
- v118 on device (owner: logo stuck, no FPS; logs
  probe-log-6b79b940/log-77b2123a, capture 6/20): swapsShown 2,
  SpringBoard signal 6 x13 same pc-unslid 0x23cbf41fc. Proven
  cause: gate v118 bsinit refused +[BSAbstractDefaultDomain
  initialize] and subclasses, then uncaught
  NSInternalInconsistencyException "Class metadata map is
  expected to have been initialized before using
  SBMiscellaneousDefaults" every life. Refusing was our defect.
- v119 (small private patch into v76-full at v118, 25240178
  bytes, sha256 510ffca2271a4d7bfb8868c9b606055bc9ce465a13272be1a9b18bee06ddb43e;
  banner v119, bootargs 337 bytes unchanged, RAM-only, no auto
  reboot): exact v110 kernel; small image 28246016 bytes, 193
  files, identical except iconpool dylib rebuilt (68800 bytes):
  bsinit calls ORIGINAL initialize under SIGBUS/SIGSEGV guard,
  retry x3 on per-boot dyld fault. WirelessRadioManager job
  removal + trim kept. SHA256SUMS 19/19, zip integrity +
  extraction verified, replaceable v118 hashes dry-checked.
- Screen expectation: lock -> Home + touch most likely, FPS ~61;
  spinner/logo may return on another per-boot fault, widget may
  stay white, Wi-Fi/sound/BT unchanged. Not guaranteed. Proof:
  banner v119, gate v119 bsinit original ran, no metadata
  exception, gate v110 hidden SpringBoard, swapsShown v110 range.
  Device result pending; no flash/wipe.
- GitHub: not updated - unproven, no proven big change.

## Probe v119 result + v120 trim-extended patch (2026-12-23)
- v119 on device (owner: lockscreen unlock -> spinner; logs
  probe-log-42fd72c9/log-304bdcd4, capture 20/20): banner v119,
  bsinit original ran x4, gate v110 hidden SpringBoard present,
  swapsShown 13215, fps ~60, freeMB 469, SpringBoard alive whole
  capture (no SB signal). 138 daemon crashes; worst crash-loopers
  chronod x17, symptomsd x15, CallHistorySyncHelper x15,
  iconservicesagent x15 -- none in trim list. SB burning CPU,
  main-queue ticks stalled (mq 29).
- v120 (small private patch into v76-full at v119, 25240157 bytes,
  sha256 fc5c5fa4e8f00d1df6375aaeec7b2babc3a3ac83ec5fdbfee91e5a365a9973eb;
  banner v120, bootargs 337 bytes unchanged, RAM-only, no auto
  reboot): exact v110 kernel; small image 28246016 bytes, 193 files,
  identical except iconpool dylib rebuilt (68800 bytes): trim also
  SIGSTOPs chronod/symptomsd/CallHistorySyncHelper/mobileassetd/
  linkd/HeuristicInterpreter (iconservicesagent left alone, icons
  need it). bsinit fault-guard + WirelessRadioManager removal kept.
  SHA256SUMS 19/19, zip integrity + extraction verified, replaceable
  v119 hashes dry-checked.
- Screen expectation: lock -> Home + touch most likely, FPS ~61;
  spinner may return on another per-boot fault, widget may stay
  white, Wi-Fi/sound/BT unchanged. Not guaranteed. Proof: banner
  v120, gate v120 trim SIGSTOP chronod/symptomsd, gate v120 bsinit
  original ran, gate v110 hidden SpringBoard, swapsShown v110 range.
  Device result pending; no flash/wipe.
- GitHub: not updated - unproven, no proven big change.

## Probe v120 result + v121 chronod-unfreeze patch (2026-12-23)
- v120 on device (owner: Apple logo stuck, FPS 1/2; logs
  probe-log-d67aa46e/log-400a06c6, capture 6/20): banner v120,
  swapsShown 5, layers 1, bsinit original ran x4, gate v110 hidden
  SpringBoard present, freeMB 626-912, SpringBoard alive whole
  capture, no SB crash -- but main-queue/runloop ticks 0 throughout
  (gate68/gate64 mq 0 rl 0), no window/frame. Of the v120 trim
  additions only chronod[113] actually froze (symptomsd[97] and
  mobileassetd[75] SIGSTOP refused every round; CallHistorySyncHelper
  and HeuristicInterpreter never matched); linkd also froze. v119
  with chronod unfrozen reached lock, swapsShown 13215. Early
  chronod freeze is the one effective change correlating with SB
  never ticking.
- v121 (small private patch into v76-full at v120, 25240430 bytes,
  sha256 dc005476672d166594b0512d5509a53da2794dbfaf6f1931680de5a9ddac91d4;
  banner v121, bootargs 337 bytes unchanged, RAM-only, no auto
  reboot): exact v110 kernel; small image 28246016 bytes, 193 files,
  identical except iconpool dylib rebuilt (68848 bytes): chronod
  left alone again, ineffective additions (symptomsd/
  CallHistorySyncHelper/mobileassetd/HeuristicInterpreter) dropped,
  linkd kept, refused log now carries errno. bsinit fault-guard +
  WirelessRadioManager job removal kept. SHA256SUMS 19/19, zip
  integrity + extraction verified, replaceable v120 hashes
  dry-checked.
- Screen expectation: lock -> Home + touch most likely, FPS ~61;
  spinner/logo may return on another per-boot fault, widget may
  stay white, Wi-Fi/sound/BT unchanged. Not guaranteed. Proof:
  banner v121, gate v121 trim with NO chronod SIGSTOP line, gate
  v121 bsinit original ran, gate v110 hidden SpringBoard, mq ticks
  rising, swapsShown v110 range, no SpringBoard signal. Device
  result pending; no flash/wipe.
- GitHub: not updated - unproven, no proven big change.

## Probe v121 result + v122 miniamfi adhoc-gate patch (2026-12-23)
- v121 on device (owner: colour bars again; logs
  probe-log-9fd9021f/log-a1caaa82, capture 8/20, log constant
  151890 bytes): banner v121 ran. Kernel PANIC early:
  userspace panic unexpected exec of non-platform binary
  /System/Library/CoreServices/SpringBoard.app/SpringBoard [32],
  proc 32 load code signature error 5, before any frame/gate
  line. Same road as v117 WirelessRadioManagerd panic.
  Cause: miniamfi_vnode_check_signature marked platform only
  when CS_ADHOC bit set (tbz w8,#1 before team-id check); bit
  missing that boot though SpringBoard is Apple's own signed
  no-team binary.
- v122 (small private patch into v76-full at v121, 25240619
  bytes, sha256 af8d82dbdb94f87b5eb038da2c59a44e111adf8db372b1bfa493ae4869f70dbd;
  banner v122, bootargs 337 bytes unchanged, RAM-only, no auto
  reboot): v110 kernel with ONE instruction nop at file offset
  0xa58940 (adhoc tbz -> nop; team-id check kept, third-party
  binaries still not platform; binary diff vs v110 kernel is
  exactly those 4 bytes, same size 20113616). Small image
  28246016 bytes, 193 files, identical except iconpool dylib
  gate v122 rename (68848 bytes); trim/bsinit fault-guard +
  WirelessRadioManager job removal kept. SHA256SUMS 19/19, zip
  integrity + extraction verified, replaceable v121 hashes
  dry-checked. Kernel source kern_minimac.c aligned (no-team =>
  platform regardless of adhoc bit).
- Screen expectation: lock -> Home + touch most likely, FPS
  ~61; spinner/logo/colour bars may return on another per-boot
  fault, widget may stay white, Wi-Fi/sound/BT unchanged. Not
  guaranteed. Proof: banner v122, no non-platform panic, gate
  v122 bsinit original ran, gate v110 hidden SpringBoard,
  swapsShown v110 range, no SpringBoard signal. Device result
  pending; no flash/wipe.
- GitHub: not updated - unproven, no proven big change.

## Probe v122 result + v123 Bluetooth bus-1 gate patch (2026-12-23)
- v122 on device: baseline stable (owner: unlock/Home/notification/
  About/all buttons/ring ok, FPS max 61, widget white, sound none,
  volume panel grey, Wi-Fi will not turn on, Settings Bluetooth page
  does not open; logs probe-log-b86c3ec4/log-7c4132f1, capture 20/20,
  swapsShown 15007, no SpringBoard signal, gate v122 bsinit/trim ran).
- Bluetooth cause proven from DTB: BT_EN is pmh0104@9 gpio5
  (ppid 0x98d) under spmi@c437000 = spmi1_bus, the arbiter SECOND
  bus; v111 bt_uart searched only bus 0, and spmi.h bus-1 accessors
  lacked the first-channel offset (channel_map/observer/write read
  bus 0 entries again -- same defect kept vbat from finding the
  charger USB input, "no channel" in v122 log).
- v123 (small private patch into v76-full at v122, 25449162 bytes,
  sha256 6eb146178ddd87d8751130a4f756b5e2d2fb6186828db6038d6ce3028d647eb0;
  banner v123, bootargs 337 bytes unchanged, RAM-only, no auto
  reboot): kernel rebuilt from source (BUILD_EXIT=0, 20113632 bytes,
  sha256 30ecb56f9351582fb2e28f7ebf17e96028bce38698b3392f6a283264a7e8a779)
  with bt-uart searching bus 1 too (gate v123 bt-uart bus/channel/
  owner log), spmi.h bus-1 offset fixed, miniamfi source fix kept;
  small image 28553216 bytes, 195 files: iconpool gate v123,
  WirelessRadioManager job removed, phone's own brhbtfw20.tlv +
  brhbtnv20.bin back in fw/ (private). SHA256SUMS 19/19, zip
  integrity + extraction verified, replaceable v122 hashes dry-checked.
- Screen expectation: lock -> Home + touch FPS ~61; Settings
  Bluetooth page may open/toggle answer if HCI + firmware taken;
  widget white, Wi-Fi/sound unchanged. Not guaranteed. Proof:
  banner v123, gate v123 bt-uart bus 1 channel/owner, bt-uart
  supply/sw-ctrl/HCI/firmware taken/controller handed to Darwin,
  swapsShown v110 range, no SpringBoard signal. Device result
  pending; no flash/wipe.
- GitHub: not updated - unproven, no proven big change.

## Probe v123 result + v124 BT_EN PPID fix (2026-12-23)
- v123 on device: baseline stable (owner unlock/Home/notification/
  About/buttons/ring ok, FPS max 61, widget white, sound none,
  volume panel grey, Bluetooth page does not open; logs
  probe-log-36c9d417/log-db60c70d, capture 20/20, swapsShown 15620).
  BT_EN channel found bus 1 ch187, supplies/RF clock on, UART
  loopback 5/5, but sw-ctrl low, CTS 1 RX 0, HCI_Reset no answer
  all 4 sampling/flow ways, bring-up stopped, power down.
- Cause proven from DTB: BT_EN is pmh0104@9 gpio5, peripheral
  0x88+(5-1)=0x8c, PPID 0x98c. v123 drove 0x98d = gpio6, the FMD
  clock-request INPUT pin, as output; real BT_EN stayed low, chip
  in reset. Off-by-one in board config (our defect).
- v124 (small private patch into v76-full at v123, 25448794 bytes,
  sha256 9b67c67070785f35fead0009b4c2f63e18ae2c5bd23cc5f69e72724b96457730;
  banner v124, bootargs 337 bytes unchanged, RAM-only, no auto
  reboot): kernel rebuilt (BUILD_EXIT=0, 20113664 bytes, sha256
  db7d98e0953006312bae00dfcbd199885001e9d52b21f8c2b33606d00e22c60c)
  enable_ppid 0x98c, BT_EN DTB state complete (VIN1/no-pull/drive/
  low/output/enable then high) with register readback log, sw-ctrl
  input pull-down, gate v124; small image 28553216 bytes, 195 files,
  iconpool gate v124, brh firmware in fw/, WirelessRadioManager job
  removed. SHA256SUMS 19/19, zip integrity + extraction verified,
  replaceable v123 hashes dry-checked.
- Screen expectation: lock -> Home FPS ~61; Bluetooth page may
  open/toggle answer if HCI+firmware taken; widget white, Wi-Fi/
  sound unchanged. Not guaranteed. Proof: banner v124, PPID 0x98c
  bus 1 channel 186, BT_EN readback high, sw-ctrl high, HCI answer,
  firmware taken, controller handed to Darwin, swapsShown v110
  range, no SpringBoard signal. Device result pending; no flash/wipe.
- GitHub: not updated - unproven, no proven big change.

## Probe v124 result + v125 BT delay patch (2026-12-23)
- v124 on device: colour bars, logs probe-log-1aea484c/log-c931f2c8,
  capture 4/20 log constant 132693. BT_EN PPID 0x98c bus1 ch186,
  readback high, sw-ctrl high, HCI_Reset sent; then launchd.darwin
  abort Library not loaded libSystem.B.dylib, initproc panic before
  Home. Concurrent BT bring-up raced launchd dyld load.
- v125 (small private patch into v76-full at v124, 25448817 bytes,
  sha256 4d8b599e8d1a236aee00709288ad42548adcf7a67e5a3896b571212b0ea8e403;
  banner v125, bootargs 337 unchanged, RAM-only, no auto reboot):
  kernel rebuilt BUILD_EXIT=0, infiniti BT bring-up waits 45 s first
  (was 0), gate v125; PPID/supplies/UART/firmware/trim/bsinit kept.
  SHA256SUMS 19/19, zip integrity verified, replaceable v124 dry-check.
- Screen: lock/Home FPS ~61 first; Bluetooth page may open after
  45 s wait. Widget white, Wi-Fi/sound unchanged. Not guaranteed.
  Proof: banner v125, gate v125 bt-uart waiting 45, BT_EN high,
  sw-ctrl high, HCI/firmware taken, swapsShown v110 range.
- GitHub: not updated - unproven.

## Probe v125 result + v126 BT UART OE patch (2026-12-23)
- v125 on device: baseline stable (owner: Home/FPS as before),
  capture 20/20, swapsShown 15,864, Bluetooth page does not open.
  Logs probe-log-5c553828/log-d7b1637e. BT bring-up after 45 s,
  PPID 0x98c bus 1 channel 186, supplies/RF clock on, BT_EN readback
  high, sw-ctrl high, UART loopback 5/5, but HCI_Reset unanswered on
  all sampling/flow paths, then power down; bluetoothd got no
  controller.
- Cause proven from source+DTB: UART pins configured after BT_EN
  with OE=0 and all pull-none, vs DTB active pulls
  none/down/up/none (gpio24-27). Loopback is internal to GENI and
  bypasses pins, so TX/RTS never reached the chip. Same OE gate
  class as touch v84-v87.
- v126 (small private patch into v76-full at v125, 25449652 bytes,
  sha256 9b998af2990a994feef06e00a59bc3aaf6b6c230f49dcba1af3fed72dbb5a045;
  banner v126, bootargs 337 unchanged, RAM-only, no auto reboot):
  UART pins active before BT_EN with OE=1, DTB pulls exact, drive 2;
  BT_EN low 50 ms, 150 ms after high; pin cfg/level, wl-reset
  gpio16 and sw-ctrl cfg/level logged. 45 s delay, PPID, supplies,
  UART 115200, brh firmware, trim/bsinit, baseline kept.
  SHA256SUMS 19/19, zip integrity + extraction hash verified.
- Screen: lock/Home FPS ~61 expected; after 45 s Bluetooth page may
  open/toggle/list devices if HCI+firmware taken. Widget white,
  Wi-Fi/sound unchanged. Not guaranteed. Proof: banner v126, pin OE
  cfg, BT_EN/sw-ctrl high, HCI answer, firmware taken, controller
  handed to Darwin, swapsShown v110 range, no SpringBoard signal.
  Device result pending; no flash/wipe. GitHub not updated.

## Probe v126 result + v127 cnss sw-ctrl/wlan-en patch (2026-12-23)
- v126 on device: baseline ok, Bluetooth click FPS 0/61, page does
  not open, widget white; logs probe-log-9784b963/log-52ced7ed,
  capture 20/20. BT_EN PPID 0x98c bus1 ch186 readback high, sw-ctrl
  high, UART pins cfg 0x204/0x205/0x207/0x204 levels 0111, loopback
  5/5, HCI_Reset unanswered all 4 sampling/flow ways, power down.
- Cause proven from DTB + pinctrl-kaanapali: wlan-en gpio16 active
  state output-high/pull-up/16mA (cnss_wlan_en_active) but log cfg
  0x1 level 0; sw-ctrl gpio18 mux wcn_sw_ctrl function 1
  (PINGROUP(18,wcn_sw_ctrl,qup3_se3,...)) but v126 set function 0
  pull-down input after BT_EN; gpio19 wcn_sw function 1 untouched.
  UART pins 24 CTS/25 RTS/26 TX/27 RX function 1 correct.
- v127 (small private patch into v76-full at v126, 25450276 bytes,
  sha256 1b00a8d23552d0524cb64d2aabfd2e4d2fe88a5328e1a36f090df3c07f26d82b;
  banner v127, bootargs 337 unchanged, RAM-only, no auto reboot):
  kernel rebuilt BUILD_EXIT=0 (20113760 bytes, sha256
  849e116ffc411074b15d0ecf7512b5bd22d5d6ec18d686c6ee1ffc710e7ca699);
  before supplies/BT_EN gpio16 output-high, gpio18 fn1, gpio19 fn1,
  cfg/level log, cleanup restores gpio16/19 (infiniti only);
  small image 28553216 bytes 195 files, iconpool gate v127, brh
  firmware, WirelessRadioManager job removed. SHA256SUMS 19/19,
  zip integrity + extraction hash verified, replaceable v126 dry-check.
- Screen: lock/Home FPS ~61 expected; after 45 s Bluetooth page may
  open/toggle/list if HCI+firmware taken. Widget white, Wi-Fi/sound
  unchanged. Not guaranteed. Proof: banner v127, wlan-en level 1,
  sw-ctrl fn1 cfg, HCI answer, firmware taken, handed to Darwin.
  Device result pending; no flash/wipe. GitHub not updated.

## Probe v127 result + v128 SOL/wakeup/retry patch (2026-12-23)
- v127 on device: capture 20/20, logs probe-log-b819ab5c/log-38d905f9.
  gpio16 cfg 0x3c3 level 1, gpio18/19 fn1 cfg 0x204, BT_EN PPID 0x98c
  bus1 ch186 readback high, sw-ctrl high, UART OE/pull cfg
  0x204/0x205/0x207/0x204, loopback 5/5, HCI_Reset unanswered all
  4 sampling/flow ways, power down. swapsShown 7636, SpringBoard
  signal 10 x3 that boot (baseline weaker; per-boot unknown).
- DTB rechecked: supplies and UART pulls exact. Remaining gates:
  cnss sol_default host-SOL gpio204 pull-down untouched, dev-SOL
  gpio205 unknown, UART qcom,wakeup-byte 0xfd never sent, settle
  150 ms, only 1 retry round. Which is real is unproven.
- v128 (small private patch into v76-full at v127, 25449630 bytes,
  sha256 9d8e44ce7265fec1edf1d40ef137df9d0694c3eb4b5b769980fc57dd2658923c;
  banner v128, bootargs 337 unchanged, RAM-only, no auto reboot):
  kernel rebuilt BUILD_EXIT=0 (20113824 bytes, sha256
  d259175f8b11a07cff085eca93cf59ebd71ce32ec2a082bd55b2f81d3f15021f);
  gpio204 pull-down + gpio205 log, wakeup 0xfd before HCI_Reset,
  settle 500 ms, 6 rounds 10 s apart, cleanup restores gpio204;
  small image 28553216 bytes 195 files, iconpool gate v128, brh
  firmware, WirelessRadioManager job removed. SHA256SUMS 19/19,
  zip integrity + extraction hash verified, replaceable v127 dry-check.
- Screen: lock/Home FPS ~61 expected; after 45 s Bluetooth page may
  open/toggle/list if HCI+firmware taken. Widget white, Wi-Fi/sound
  unchanged. Not guaranteed. Proof: banner v128, sol/wakeup log,
  HCI answer, firmware taken, handed to Darwin. Device result
  pending; no flash/wipe. GitHub not updated.

## Probe v128 result + v129 BT-retry-revert/cameracaptured-trim patch (2026-12-23)
- v128 on device: lockscreen then spinner alone; logs
  probe-log-7be4b106/log-755f2c83, capture 20/20, swapsShown 7422
  (stable ~15000), panel 120 Hz refresh 60, touch reports 48/posted 27,
  freeMB ~380-400. SpringBoard signal 10 in 3 lives, chronod x17 and
  cameracaptured x16 crash-loop. Bluetooth: sol204 pull-down, wakeup
  0xfd, settle 500 ms, 6 rounds/24 HCI_Reset, no answer, power down.
- Cause: SB crash + crash-loop daemon churn; SB crash during prolonged
  BT retry, and 6 rounds proved no HCI benefit. chronod not frozen
  (v120 early freeze stalled main queue).
- v129 (small private patch into v76-full at v128, 25449819 bytes,
  sha256 e7231a9677051a700e59781b372ea3c8663839fc11b707d3a4620d91a9647100;
  banner v129, bootargs 337 unchanged, RAM-only, no auto reboot):
  kernel rebuilt BUILD_EXIT=0 (20113824 bytes, sha256
  ea7143ce983aa7c9c6d2de80d3080e4d61d3d9b748d6933e55609873240b9b34)
  BT retry 6->1 round, gate v129; small image 28553216 bytes 195 files,
  iconpool gate v129 trim adds cameracaptured SIGSTOP, brh firmware,
  WirelessRadioManager job removed. SHA256SUMS 19/19, zip integrity +
  extraction hash verified, replaceable v128 dry-check.
- Screen: lock/Home FPS ~61, spinner should not return; Bluetooth may
  open after 45 s. Widget white, Wi-Fi/sound unchanged. Not guaranteed.
  Proof: banner v129, trim cameracaptured, HCI 1 round, swapsShown
  v110 range, no SB signal. Device result pending; no flash/wipe.
  GitHub not updated.

## Probe v129 result + v130 FMD/ant-share patch (2026-12-23)
- v129 on device: baseline stable (owner: others ok, Bluetooth click
  FPS 0/60 hang, page does not open, widget white); logs
  probe-log-9d914b6e/log-07dc8f9d, capture 13/20 partial but decisive,
  swapsShown 12609, vsyncDelivered 15126, panel 120 Hz refresh 60,
  FPS 60, touch reports 1574/posted 1138, battery 94.0%, no SB signal.
  BT: BT_EN/sw-ctrl/gpio16/18/19/UART OE/loopback/sol/wakeup all proven,
  HCI_Reset unanswered 4 ways, RX FIFO 0, power down; Preferences
  bluetoothd never answers, signal 9 0x8badf00d.
- DTB gates never applied v111-v129: wcn786x pinctrl-2 bt_fmd_clk_en
  pmh0104 gpio6 (ppid 0x98d) input state, and cnss vdd-wlan-ant-share
  L8B_E0 2.5 V supply never voted. Which is real is unproven.
- v130 (small private patch into v76-full at v129, 25450629 bytes,
  sha256 0ccf20d352616f4261c59cde53e3301d66a5df245d5a5aa1aa6cf6cb725212ac;
  banner v130, bootargs 337 unchanged, RAM-only, no auto reboot):
  kernel rebuilt BUILD_EXIT=0 (20113904 bytes, sha256
  308a676113f27d73b72262fe4a71aa043f1aa37b3d3d4fbafb3ad5b697894765);
  FMD channel search + DTB input state before BT_EN + status log,
  7th supply L8B_E0 2500 mV; small image 28553216 bytes 195 files,
  iconpool gate v130, brh firmware, WirelessRadioManager job removed.
  SHA256SUMS 19/19, zip integrity + extraction hash verified,
  replaceable v129 dry-check. REPORT-v130.txt 7-section detailed.
- Screen: lock/Home FPS ~60 expected; after 45 s Bluetooth page may
  open/toggle/list if HCI+firmware taken. Widget white, Wi-Fi/sound
  unchanged. Not guaranteed. Proof: banner v130, FMD channel/status,
  L8B_E0 supply, HCI answer, firmware taken, handed to Darwin.
  Device result pending; no flash/wipe. GitHub not updated.

## Probe v130 result + v131 baud-sweep/repulse patch (2026-12-23)
- v130 on device: capture 20/20, swapsShown 15398, panel 120 Hz
  refresh 60, FPS 61, touch reports 426/posted 338, battery 87.7%,
  freeMB 30-78, baseline stable. BT: FMD status 1, L8B_E0 2500 mV,
  BT_EN high, sw-ctrl high, UART cfg 204/205/207/204 levels 0111,
  loopback 5/5, HCI_Reset 4 ways timeout, RX FIFO 0, status 41000,
  CTS 0 TX 1 RX 1, power down; page hang FPS 0/60, widget white.
  Chip alive but silent at 115200; FMD/ant-share were not the cause.
- v131 (small private patch into v76-full at v130, 25452092 bytes,
  sha256 b7677015e246dfa9ec1b4967c5c4a26f25add1ed9c78b03157c2fafda432b24a;
  banner v131, bootargs 337 unchanged, RAM-only, no auto reboot):
  kernel rebuilt BUILD_EXIT=0 (20114288 bytes, sha256
  c57ca31fc7893c693b1553a71e9898cb1ef0088b08d5468a6ec942a896d9a08f);
  infiniti 115200-only 4 ways replaced by baud sweep
  115200/460800/921600/1000000/2000000/3000000 sampling 16 (7.3728 MHz
  div4/div1, then RCG source 14.7456/16/32/48 MHz M/N div1, RX stopped
  first), per baud pre-drain + wakeup 0xfd + HCI_Reset + EDL getver,
  300 ms raw RX hex log each, RX-error read restart; phase A ascending,
  one BT_EN repulse 500 ms low/1000 ms settle, phase B descending;
  answered baud kept for getver/firmware/hand-over. Worst ~9 s in BT
  thread after 45 s delay, baseline untouched, no long retry.
  Small image 28553216 bytes 195 files, iconpool gate v131, brh
  firmware, WirelessRadioManager job removed. SHA256SUMS 19/19,
  zip integrity + extraction hash verified, replaceable v130 dry-check.
  REPORT-v131.txt 7-section detailed.
- Screen: lock/Home FPS ~61 expected; after ~60 s Bluetooth page may
  open/toggle/list if a baud answers and firmware taken. Widget white,
  Wi-Fi/sound unchanged. Not guaranteed. Proof: banner v131, per-baud
  raw RX lines, repulse line, ANSWERED baud, firmware taken, handed
  to Darwin, swapsShown baseline, no SpringBoard signal.
  Device result pending; no flash/wipe. GitHub not updated.

## Probe v131 result + v132 v130-kernel-restore patch (2026-12-23)
- v131 on device: logo stuck, no FPS overlay; logs
  probe-log-836b38db/log-749e3fa2, capture 6/20 partial but decisive,
  swapsShown 2 (fb-state #1-#6), vsyncDelivered 701->5221, panel
  120 Hz refresh 60, touch reports 145/posted 93, freeMB 868-890.
  SpringBoard 12 lives signal 10 crash-loop (pc 2505bdae8 far 0
  esr 56000080, pc-unslid 23cbe9ae8; gate64 mqTicks 0 rlTicks 0),
  bsinit original ran, trim ran. Per-boot dyld fault; crash began
  before BT bring-up, sweep not proven cause.
- Bluetooth baud sweep complete and silent: 115200/460800/921600/
  1000000/2000000/3000000 both phases + BT_EN repulse, every
  pre-drain/HCI_Reset/EDL-getver raw 0 bytes RXFIFO 0, answered 0.
  ROM baud ruled out. Chip alive (sw high, RX idle, CTS toggled on
  repulse), TX-path/SE18 routing/clock gates remain unproven.
- v132 (small private patch into v76-full at v131, 25450911 bytes,
  sha256 bfe0571b7774124d8fe63ce8ad0fef31e33563212627dcddd7a5bb50c6699e6c;
  banner v132, bootargs 337 unchanged, RAM-only, no auto reboot):
  exact proven v130 kernel restored (20113904 bytes, sha256
  308a676113f27d73b72262fe4a71aa043f1aa37b3d3d4fbafb3ad5b697894765),
  sweep removed; small image 28553216 bytes 195 files, iconpool
  gate v132 rename only, brh firmware, WirelessRadioManager job
  removed. SHA256SUMS 19/19, zip integrity + extraction hash
  verified, replaceable v131 dry-check. REPORT-v132.txt 7-section.
- Screen: lock/Home FPS ~61 expected; Bluetooth page hang expected
  again (no BT fix in this patch), widget white, Wi-Fi/sound
  unchanged. Not guaranteed. Proof: banner v132, gate v130 bt-uart,
  gate v132 bsinit, swapsShown baseline range, no SB signal.
  Device result pending; no flash/wipe. GitHub not updated.

## Probe v131 second boot + v133 RFR/TX-pad/OE patch (2026-12-23)
- v131 second boot: baseline stable, logs probe-log-fb093051/
  log-12e652c5, capture 17/20, swapsShown 12002, vsyncDelivered
  15124, panel 120 Hz refresh 60, touch reports 456/posted 297,
  battery 87.9%, freeMB 107, SpringBoard signal 10 x0. Same v131
  kernel as logo-stuck first boot: per-boot dyld fault confirmed.
- Bluetooth: baud sweep silent both phases again (36 raw-0 lines,
  RXFIFO 0, CTS 0 RFR 0 TX 1 RX 1 sw 1), page does not open.
  ROM baud ruled out twice. Remaining gates: RTS level 1
  deasserted (manual RFR never set), TX pad toggling unproven
  (loopback internal), UART pins OE=1 vs working wcn6750 OE=0.
- v133 (small private patch into v76-full at v131 or v132,
  25452073 bytes, sha256
  de788abb4c078b7e0690451f782fc439f6b22abecddabfa753feb8b3ec82a4e3;
  banner v133, bootargs 337 unchanged, RAM-only, no auto reboot):
  kernel rebuilt BUILD_EXIT=0 (20114248 bytes, sha256
  01ea23b47660800df18c2ee996ef6d6383c333eebaf071f37ea3dc4564bc3eef);
  sweep removed; wrapper dump, manual RFR ready (SE 0x2ac bit31),
  TX pad sample at 2400 baud, HCI raw, OE=0 pins retry, repulse
  sampling32 getver; small image 28553216 bytes 195 files,
  iconpool gate v133, brh firmware, WirelessRadioManager job
  removed. SHA256SUMS 19/19, zip integrity + extraction hash
  verified, replaceable v131+v132 hashes dry-checked.
  REPORT-v133.txt 7-section detailed.
- Screen: lock/Home FPS ~61 expected; after 45 s Bluetooth page
  may open/toggle/list if HCI answers. Widget white, Wi-Fi/sound
  unchanged. Not guaranteed. Proof: banner v133, manual RFR RTS
  level, TX pad transitions, HCI answer, firmware taken, handed
  to Darwin. Device result pending; no flash/wipe. GitHub not updated.

## Probe v133 result + v134 GPU widget/MPS patch (2026-12-23)
- Owner: Bluetooth later, GPU first. v133 log probe-log-62f11820/
  log-fea09e06, fb-state #14 swapsShown 10026 vsyncDelivered 12410
  panelHz 120 refreshHz 60 freeMB 162; Bluetooth page still does
  not open, widget white.
- v134 (small private patch into v76-full at v133, 25810874 bytes,
  sha256 a325c2b7b1a086f39a49d4b4eb44fa04d13b696038823f1f6386ea49e54a7930;
  banner v134, bootargs 337 unchanged, RAM-only, no auto reboot):
  proven v130 kernel restored; WidgetRenderer_Default unhidden
  (hidden Spotlight,SpringBoard,iconservicesagent only); MPSImage
  default.metallib 18328388 bytes staged share/mps, gate v134 mps
  NSBundle redirect in HakiosMetal; dead fw/qca6750+fw/gen71100
  removed, small image 20578304 bytes (v133 28553216, delta
  -7974912) memory-neutral; iconpool gate v134. SHA256SUMS 19/19,
  zip integrity + extraction hash verified, replaceable v133
  dry-check. REPORT-v134.txt 7-section detailed.
- Screen: lock/Home FPS ~61 expected; widget may render content/
  blur. Bluetooth/Wi-Fi/sound/camera unchanged, 120Hz not in patch.
  Proof: banner v134, gate v134 mps redirect, swapsShown baseline,
  no SpringBoard signal. Device result pending; no flash/wipe.
  GitHub not updated.

## Probe v134 result + v135 MPS resourcePath/bundlePath patch (2026-12-23)
- v134 on device: capture 20/20, swapsShown 13750, vsyncDelivered
  17775, panel 120 Hz refresh 60, touch reports 3039/posted 2263,
  battery ~79.9%, no SpringBoard signal/panic. Widget white + blink.
  WidgetRenderer_Default signal 6 x498 same pc 24d01c1fc esr 56000080
  after device line; gate v134 mps redirect installed x499 but zero
  redirect hits: MPS does not look up default.metallib via NSBundle
  pathForResource/URLForResource, so staged metallib never reached it.
- v135 (small private patch into v76-full at v134, 25812719 bytes,
  sha256 785a00acefe4217ba9e8ebee18f189c936d1023602a5866229f5e21bcf314563;
  banner v135, bootargs 337 unchanged, RAM-only, no auto reboot):
  MPSImage resourcePath/bundlePath hooks return /hakios/share/mps,
  share/mps/default.metallib symlink added, any default.metallib
  lookup logged gate v135; small image 20578304 bytes unchanged size,
  proven v130 kernel, iconpool gate v135. SHA256SUMS 19/19, zip
  integrity + extraction hash verified, replaceable v134 dry-check.
  REPORT-v135.txt 7-section detailed.
- Screen: lock/Home FPS ~61 expected; widget may render content/blur.
  Bluetooth/Wi-Fi/sound/camera unchanged. Proof: banner v135, gate
  v135 mps lookup/resourcePath, no WidgetRenderer signal 6.
  Device result pending; no flash/wipe. GitHub not updated.
- v135 FULL zip (owner asked full zip 2026-12-23):
  infiniti-ramboot-probe-v135-full-PRIVATE.zip, 4552075042 bytes,
  sha256 88ff6c0f07187fe6cd363aec97994dcedb762ff75fea8daaf8c1be4f691d5712;
  consolidated v135 (v76-full base + v77 board.dts + v135 kernel/
  small/probe.ps1/SHA256SUMS + REPORT-v135.txt + নির্দেশ.txt),
  banner v135, bootargs 337, RAM-only, no auto reboot, private.
  Staging SHA256SUMS 19/19 OK, zip integrity (unzip -t) OK,
  extracted small-file hashes match. Run: extract to fresh folder,
  fastboot, 1-probe.cmd, capture 20/20. Device result pending;
  no flash/wipe. GitHub not updated.

## Probe v135 result + v136 RenderBox metallib patch (2026-12-23)
- v135 on device (full zip): capture 17/20, swapsShown 12971,
  vsync 15125, panel 120 Hz refresh 60, touch reports 2876/posted
  2221, battery 66.9%, freeMB 130, no SpringBoard signal. Video:
  Home, Weather/Calendar widget white, FPS 23/61 then 5/60.
- Root cause proven: WidgetRenderer_Default signal 6 x464 same pc
  2500281fc esr 56000080; gate v135 lookup bundle com.apple.RenderBox
  x930, but redirect only answered MPSImage, RenderBox metallib
  stripped in image. MPSImage lookup never came.
- v136 (small private patch into v76-full at v135, 27076153 bytes,
  sha256 ea08c0a7115bdfe6970a36132b7b309cd0e53df7272395abc30d9cd75cff7609;
  banner v136, bootargs 337 unchanged, RAM-only, no auto reboot):
  RenderBox default+archive metallib staged share/renderbox
  (1948604+833040 bytes, 27.2 rootfs hashes verified), redirect +
  resourcePath/bundlePath for com.apple.RenderBox, MPSImage kept;
  small image 21848064 bytes (v133 28553216, still smaller);
  proven v130 kernel, iconpool gate v136. SHA256SUMS 19/19, zip
  integrity + extraction hash verified, replaceable v135 dry-check.
  REPORT-v136.txt 7-section detailed.
- Screen: lock/Home FPS ~61 expected; widget may render content/blur.
  Bluetooth/Wi-Fi/sound/camera unchanged. Proof: banner v136, gate
  v136 renderbox, no WidgetRenderer signal 6. Device result pending;
  no flash/wipe. GitHub not updated.

## Probe v136 result + v137 trim-interval patch (2026-12-23)
- v136 on device: unlock spinner; logs probe-log-cbfcac70/
  log-079a7806, capture 8/20 partial decisive, swapsShown 3476,
  vsync 6986, panel 120 Hz refresh 60, touch reports 155/posted 135,
  freeMB 44-219. RenderBox redirect HIT (default.metallib ->
  share/renderbox), WidgetRenderer signal 6 x0 (was x464 v135) --
  RenderBox gate passed. But SpringBoard signal 10 pc-unslid
  18041aac8 far 0 esr 56000080, WidgetRenderer signal 10 x2,
  several widget/Spotlight signal 10 esr 82/92000007: per-boot
  memory/dyld fault pattern (cf v131 first boot). installcoordinationd
  signal 6 x12 crash-loop inside 10 s trim-round gap, never frozen.
- v137 (small private patch into v76-full at v136, 27076290 bytes,
  sha256 7b40b11aae4bfb86439a9db689924fd919e4174c343cd6ab2e4942e89a5a8252;
  banner v137, bootargs 337 unchanged, RAM-only, no auto reboot):
  trim rounds every 2 s for first 15 rounds then 10 s; RenderBox+MPS
  metallib, WidgetRenderer unhide, proven v130 kernel, small image
  21848064 bytes unchanged size; gate v137 rename both dylibs rebuilt.
  SHA256SUMS 19/19, zip integrity + extraction hash verified,
  replaceable v136 dry-check. REPORT-v137.txt 7-section detailed.
- Screen: lock/Home FPS ~61 expected; widget may render content/blur.
  Bluetooth/Wi-Fi/sound/camera unchanged. Proof: banner v137, gate
  v137 trim installcoordinationd SIGSTOP, renderbox redirect, no SB
  signal, swapsShown baseline. Device result pending; no flash/wipe.
  GitHub not updated.

## Probe v137 result + v138 iconservicesagent-unhide patch (2026-12-23)
- v137 on device: capture 20/20, swapsShown 15787, vsyncDelivered
  17741, panel 120 Hz refresh 60, touch reports 1872/posted 1387,
  battery 3828 mV 63.3% -> 3765 mV 57.4%, freeMB 26-166 (#20 113),
  buttons power/volume/action PRESSED, no SpringBoard/WidgetRenderer
  signal, no panic. WidgetRenderer_Default[232] RenderBox redirect
  hit default+archive, Metal device Adreno 840, turnip 43 buffers
  124 MB, m2v c192 FAIL f11. Baseline stable, widget gate proven.
  iconservicesagent[85] still hidden, one abort namespace 18 code
  0x5 file-write. Bluetooth bluetoothd never answers, unchanged.
- v138 (small private patch into v76-full/v135-full at v137,
  27076169 bytes, sha256
  db076dbaef9293b24557dbcb829f0113802ab2a0d3af3cc8a87f5ce3d648f387;
  banner v138, bootargs 337 unchanged, RAM-only, no auto reboot):
  HM_HIDDEN Spotlight,SpringBoard,iconservicesagent ->
  Spotlight,SpringBoard (iconservicesagent shown device, one process;
  RenderBox/MPS metallib staged + redirect proven in v137);
  small image 21848064 bytes unchanged size, proven v130 kernel,
  gate v138 both dylibs rebuilt. SHA256SUMS 19/19, zip integrity +
  extraction hash verified, replaceable v137 dry-check.
  REPORT-v138.txt 7-section detailed.
- Screen: lock/Home FPS ~61 expected; icons may render GPU path,
  widget as v137. Bluetooth/Wi-Fi/sound/camera/120Hz unchanged.
  Proof: banner v138, hidden list without iconservicesagent,
  iconservicesagent device line, mps lookup bundle, no signal,
  swapsShown baseline. Device result pending; no flash/wipe.
  GitHub not updated.

## Probe v138 result + v139 CoreImage/IconRendering metallib patch (2026-12-23)
- v138 on device: capture 20/20, swapsShown 15723, vsyncDelivered
  17841, panel 120 Hz refresh 60, touch reports 1982/posted 1439,
  battery 3824 mV 62.9% -> 3758 mV 56.9%, freeMB #20 303, no
  SpringBoard signal. Video: Home icons coloured, FPS 39-59/61,
  Safari/Phone/Settings open; Weather/Calendar widget white/grey,
  Settings icon row blank grey squares, FPS dips 5-6/61.
- iconservicesagent unhide proven: device Adreno 840, RenderBox
  redirect hit. But signal 11 crash-loop pid 84/262/265/324, same
  pc 1a8c8a82c far 0x28 esr 92000045 x1 0, immediately after
  Failed to load ci_stdlib/ci_filters/ci_raw_stitchable Metal
  library (24 ci load fails). IconRendering default.metallib
  lookup x2, no redirect hit (only RenderBox x16). WidgetRenderer
  same pid, no signal, FAIL f16 pipeline archive miss, widget white.
- v139 (small private patch into v76-full/v135-full at v138,
  23737992 bytes, sha256
  7e51e8978c1ded5071e28bb8758d97e6f88cdc35687347809bad7da533ccf36b;
  banner v139, bootargs 337 unchanged, RAM-only, no auto reboot):
  CoreImage ci_stdlib/ci_filters/ci_raw_stitchable staged
  share/coreimage + com.apple.CoreImage redirect, IconRendering
  default+binary staged share/iconrendering + redirect/resourcePath;
  hook logs every metallib lookup; MPSImage staged removed (no
  MPSImage lookup v134-v138), small image 21848064 -> 18219008
  bytes memory-neutral; proven v130 kernel, gate v139 both dylibs
  rebuilt. SHA256SUMS 19/19, zip integrity + extraction hash
  verified, replaceable v138 dry-check. REPORT-v139.txt 7-section.
- Screen: lock/Home FPS ~61 expected; Settings icons may render,
  widget content unproven. Bluetooth/Wi-Fi/sound/camera/120Hz
  unchanged. Proof: banner v139, gate v139 ci/IconRendering lookup
  + redirect hit, no Failed to load ci, no iconservicesagent
  signal 11, swapsShown baseline. Device result pending; no
  flash/wipe. GitHub not updated.

## Probe v139 result + v140 variance-retest patch (2026-12-23)
- v139 on device: probe-log-a54ecb4a capture 6/20 partial decisive,
  log-ed168f50 swapsShown 11, panel 120 Hz refresh 60, touch reports
  869/posted 506, logo stuck. SpringBoard signal 10 x3 lives pc
  19d8c1288 pc-unslid 18521d288 far 0 esr 56000080. freeMB
  919->90->76->206.
- v139 GPU gate passed: iconservicesagent signal 11 x0, Failed to
  load ci x0, IconRendering default+binary redirect hit, RenderBox
  hit. Baseline per-boot dyld/memory fault regression (cf v131/v136);
  one boot one sample, no proven v139 config defect.
- v140 (small private patch into v76-full/v135-full at v139,
  23738188 bytes, sha256
  364af1162b78c7e9d239dbbe1cfe4daa170c9a5c65773b4564ff9fdbf57b28a4;
  banner v140, bootargs 337 unchanged, RAM-only, no auto reboot):
  only gate/banner rename v139->v140 in both dylibs (rebuilt,
  HakiosMetal 22888000, iconpool 68848, same sizes); no new feature,
  no guessed fix, variance retest on proven v139 config.
  RenderBox+IconRendering+CoreImage metallib staged, MPS not staged,
  proven v130 kernel, small image 18219008 bytes same size.
  SHA256SUMS 19/19, zip integrity + extraction hash verified,
  replaceable v139 dry-check. REPORT-v140.txt 7-section detailed.
- Screen: Home FPS ~61 expected if variance boot passes; logo/spinner
  may repeat, not guaranteed. Bluetooth/Wi-Fi/sound/camera/120Hz
  unchanged. Proof: banner v140, gate v140, swapsShown baseline,
  no SpringBoard signal 10, iconservicesagent signal 11 / Failed ci
  stay x0. Device result pending; no flash/wipe. GitHub not updated.

## Probe v139 second boot + v141 SpringBoard-unhide/MPS patch (2026-12-23)
- v139 second boot: Home reached, widget white, no log (owner report;
  capture/swaps/FPS unknown for that boot). v140 retest not needed.
- v141 (small private patch into v76-full/v135-full at v139 or v140,
  29058120 bytes, sha256
  85090609d446879051ae73c055f7c4b5c6b9badf59e50a47426fbaadc7b04450;
  banner v141, bootargs 337 unchanged, RAM-only, no auto reboot):
  HM_HIDDEN Spotlight,SpringBoard -> Spotlight only (SpringBoard shown
  device, one process); MPSImage default.metallib 18328388 bytes staged
  share/mps + default.metallib symlink + redirect (v102 signal-6 cause);
  RenderBox/IconRendering/CoreImage staged as v139; small image
  18219008 -> 23851008 bytes (still below v133 28553216, memory-neutral);
  proven v130 kernel, gate v141 both dylibs rebuilt. SHA256SUMS 19/19,
  zip integrity + extraction hash verified, replaceable v139+v140
  dry-check. REPORT-v141.txt 7-section detailed.
- Screen: Home FPS ~61 expected; widget content/blur may come, not
  guaranteed; spinner/logo may repeat. Bluetooth/Wi-Fi/sound/camera/
  120Hz unchanged. Proof: banner v141, gate v141 redirect installed,
  SpringBoard device line, MPSImage lookup hit, no SpringBoard signal,
  swapsShown baseline. Device result pending; no flash/wipe.
  GitHub not updated.

## Probe v141 result + v142 HM_SHOWN SpringBoard patch (2026-12-23)
- v141 on device: capture 7/20 partial decisive, logs
  probe-log-1d367605/log-c7ed55e2, swapsShown 4, vsyncDelivered 767,
  panel 120 Hz refresh 60, freeMB 906, SpringBoard[32] alive cpuMs
  551->3733, signal 10/11 x0, panic x0, touch reports 0. No
  HakiosMetal[SpringBoard] device line, no MPSImage lookup; lookups
  only backboardd QuartzCore/HDRProcessing. Stall shape cf v104 boot2.
- Root cause proven, our defect: v141 removed SpringBoard from
  HM_HIDDEN, but restricted road hm_shown() only shows backboardd +
  HM_SHOWN + non-Apple apps, and SpringBoard was not in HM_SHOWN.
  The v141 GPU change never took effect.
- v142 (small private patch into v76-full/v135-full at v141,
  29058093 bytes, sha256
  1cec268e98f4c67fdc706a832353370adf38d48da59522baaf60ed7a109acc77;
  banner v142, bootargs 337 unchanged, RAM-only, no auto reboot):
  HM_SHOWN ...MediaRemoteUI -> ...MediaRemoteUI,SpringBoard;
  HM_HIDDEN Spotlight unchanged; MPS+RenderBox+IconRendering+CoreImage
  staged as v141; small image 23851008 bytes same size; proven v130
  kernel; gate v142 both dylibs rebuilt, HM_SHOWN string verified in
  binary. SHA256SUMS 19/19, zip integrity + extraction hash verified,
  replaceable v141 dry-check. REPORT-v142.txt 7-section detailed.
- Screen: Home FPS ~61 expected; widget content/blur may come, not
  guaranteed; spinner/logo may repeat. Bluetooth/Wi-Fi/sound/camera/
  120Hz unchanged. Proof: banner v142, HakiosMetal[SpringBoard] device
  line, MPSImage lookup hit, no SpringBoard signal, swapsShown baseline.
  Device result pending; no flash/wipe. GitHub not updated.

## Probe v142 result + v143 baseline-restore patch (2026-12-23)
- v142 on device: logo then black screen FPS 1/2; logs
  probe-log-284e474e/log-ad175529, capture 7/20 partial decisive,
  swapsShown 4 (fb-state #1-#7), vsyncDelivered 616 frozen, panel
  120 Hz refresh 60, freeMB 950-1006, battery 3775 mV 57.5%,
  SpringBoard[32] alive cpuMs 546->3639, signal 10/11 x0, panic x0,
  touch reports 0. No HakiosMetal[SpringBoard] device line, no
  MPSImage lookup; lookups only backboardd QuartzCore/HDRProcessing.
  Same stall as v141 (swapsShown 4); SpringBoard-shown change never
  exercised either boot.
- v143 (small private patch into v76-full/v135-full at v142,
  23737953 bytes, sha256
  81ba07c0bd7ff3bafcb716a225911b5a53a7e1da3e18a505c070524ae804b8ea;
  banner v143, bootargs 337 unchanged, RAM-only, no auto reboot):
  exact v139 config restore -- HM_HIDDEN Spotlight,SpringBoard,
  HM_SHOWN without SpringBoard, MPSImage not staged, small image
  23851008 -> 18219008 bytes (v139 size, delta 0);
  RenderBox+IconRendering+CoreImage staged kept, proven v130 kernel,
  gate v143 both dylibs rebuilt, binary strings verified.
  SHA256SUMS 19/19, zip integrity + extraction hash verified,
  replaceable v142 dry-check. REPORT-v143.txt 7-section detailed.
- Screen: Home FPS ~61 expected, widget white expected, icons
  coloured; spinner/logo/black may repeat, not guaranteed.
  Bluetooth/Wi-Fi/sound/camera/120Hz unchanged. Proof: banner v143,
  gate v143 redirect, swapsShown baseline, no SpringBoard signal.
  Device result pending; no flash/wipe. GitHub not updated.

## Probe v143 result + v144 widget-extension trim patch (2026-12-23)
- v143 on device: logo blink then stuck, FPS 0/3; logs
  probe-log-427c84ca/log-7d35a8e3, capture 7/20 partial decisive,
  swapsShown 2->8->17->20 frozen (fb-state #4-#7 lastSwapAgeMs
  10453->55456), vsyncDelivered 701->5994, panel 120 Hz refresh 60,
  touch reports 8/posted 6, battery 3755 mV 55.0% -> 3696 mV,
  freeMB 911->259->385, panic x0. SpringBoard signal 10 x14
  (pid 32 pc-unslid 1a9b47d3c far 0 esr 56000080, then 197/236/275/
  293/328/363, then 369-384 esr 92000047 far 1f0733340) -- logo
  blink is the SB crash-loop. Total crash lines 137, widget-name
  crashes 60, iconservicesagent signal 10 x6, dmd x9, chronod x4,
  accountsd x3. Trim rounds only ever stopped searchd/carkitd/
  cameracaptured; widget extensions were not in the trim list.
  v139 config restore did not restore baseline: churn + per-boot
  dyld variance is the main suspect, not one config change.
- v144 (small private patch into v76-full/v135-full at v143,
  23738182 bytes, sha256
  9ebc144854aaa670407ab18f17a259520e1a1b654944d56c7882327ddb0c0887;
  banner v144, bootargs 337 unchanged, RAM-only, no auto reboot):
  trim adds accountsd+dmd and SIGSTOPs any process with "Widget"
  in p_comm except WidgetRenderer (never SB/backboardd/
  iconservicesagent/chronod); v139 config otherwise exact --
  HM_HIDDEN Spotlight,SpringBoard, MPS not staged,
  RenderBox+IconRendering+CoreImage staged, small image 18219008
  bytes delta 0, proven v130 kernel, gate v144 both dylibs rebuilt
  (HakiosMetal 22888000, iconpool 68880), binary strings verified.
  SHA256SUMS 19/19, zip integrity + extraction hash verified,
  replaceable v143 dry-check. REPORT-v144.txt 7-section detailed.
- Screen: Home FPS ~61 expected if churn was the gate, widget
  white expected (extensions frozen), logo/spinner may repeat,
  not guaranteed. Bluetooth/Wi-Fi/sound/camera/120Hz unchanged.
  Proof: banner v144, gate v144 trim widget-extension SIGSTOP
  count, swapsShown baseline, no SpringBoard signal 10.
  Device result pending; no flash/wipe. GitHub not updated.

## Probe v144 FULL package (2026-12-24)
- Consolidated full package built on owner request ("last er ta
  full file dao"): `infiniti-ramboot-probe-v144-full-PRIVATE.zip`,
  4550004125 bytes, sha256
  `c6e1eb7489669073efc70efd5be44557b0ce31e06a371647b488f14c58b572ab`.
  Fresh separate folder `infiniti-ramboot-probe-v144-full/` inside
  the zip (22 files + 2 dirs, uncompressed 4680286804 bytes):
  system-0..8.chunk, v144 kernel/small image/probe.ps1 exactly as
  the v144 patch, board, bootargs 337, loader.efi,
  probe-loader.img, 1-probe.cmd, SHA256SUMS.txt, REPORT-v144.txt,
  নির্দেশ.txt. Banner v144, RAM-only, no flash/wipe, no auto
  reboot, private. No patch apply step.
- Verified: staging folder SHA256SUMS 19/19 OK; `unzip -t`
  integrity OK; fresh extraction SHA256SUMS 19/19 OK again.
- Device result still pending; GitHub not updated (owner: push
  after seeing v144 result).

## Probe v145 extra crash-looper trim + GPU census patch (2026-12-25)
- Owner asked new build ("tumi notun build dao") before v144 device
  result. v145 (small private patch into v76-full/v135-full/v144-full
  at v144, 23739270 bytes, sha256
  1e79490e47f67888b7d56d23efbf19cd99435d056aa2b7a4076f3b9cfd8451c0;
  banner v145, bootargs 337 unchanged, RAM-only, no auto reboot):
  v144 config exact (HM_HIDDEN Spotlight,SpringBoard, MPS not staged,
  RenderBox/IconRendering/CoreImage staged, proven v130 kernel, small
  image 18219008 bytes delta 0). Changes in libhakios-iconpool only
  (68880 -> 68976 bytes; HakiosMetal rebuilt gate v145, same 22888000):
  trim adds v143-proven crash-loopers not covered by v144 Widget
  substring/list -- symptomsd (x4; v119 x15, v120 SIGSTOP refused),
  NewsTag x4, NewsToday2 x3, LauncherControlE x2 (prefix match);
  com.apple.mobile x5 + AccessibilityCon x5 left alone (truncated
  identity unknown), chronod/iconservicesagent never frozen.
  Instrumentation (UniXNU-iceland audit GPU step 1): per-round
  "gate v145 census" (procs/widgetExt/widgetExtStopped/trimList/
  trimStopped/WidgetRenderer+icon+chronod p_stat, 4=SSTOP) before
  that round's freezes, plus one-time SpringBoard
  "gate v145 metallib-visibility" stat/access of 7 staged metallibs.
  No SpringBoard unhide (v141/v142 regression road), no BT/Wi-Fi.
  SHA256SUMS 19/19, zip integrity + extraction hash verified,
  replaceable v144 dry-check. REPORT-v145.txt 7-section detailed.
- Screen: Home FPS ~61 expected if churn was the gate, widget white
  expected, logo/spinner may repeat, not guaranteed.
  Bluetooth/Wi-Fi/sound/camera/120Hz unchanged. Proof: banner v145,
  census + metallib-visibility lines, new trim SIGSTOP count,
  swapsShown baseline, no SpringBoard signal 10. Device result
  pending; no flash/wipe. GitHub not updated.

## Probe v145 result + v146 bsinit no-retry patch (2026-12-25)
- v145 on device (owner: logo then spinner before lock, FPS 0/25;
  logs patch-log-c07e7477/probe-log-742dc257/loader-log-06ee34f9/
  log-2c19580e, capture 20/20, patch applied OK from v135-full):
  swapsShown 1691 frozen, lastSwapAgeMs 117558, panel 120 refresh 60,
  freeMB ~1394, panic 0. SpringBoard signal 9 x59, every life right
  after "gate v145 bsinit: +[PTDefaults initialize] fault caught
  attempt 1/3, retrying" (pc-unslid 0x18c82340c esr f200b001 brk,
  exit ns19 code1); attempt 2/3 never printed. PTDefaults fault in no
  earlier log (v137 baseline bsinit x5 PTDefaults x0 SB signal x0
  swaps15787). cmdline metal=0 gpu=0 gl=0 overridden by gate v111
  metal default-on, same as baseline -- not the cause. Metallib
  visibility 7/7 readable x59. Census/trim rounds never ran (trim
  installed x59, round lines 0): SB died before trim sleep(2) every
  life. backboardd signal10 x15 + daemon mass crash = per-boot dyld
  fault road.
- Root cause: bsinit retry re-enters half-initialized PTDefaults and
  aborts; caught fault became certain death x59.
- v146 (small private patch, any v76-v145 folder, 23739373 bytes,
  sha256 3057c05fa5a8eb92c781c71e7aed2de39685060a35658641c04b2a8f7566a655;
  banner v146, bootargs 337, RAM-only, no auto reboot): v145 config
  exact. Binary patch on proven v145 iconpool (toolchain src deleted
  2026-12-25 cleanup; source change also in v146/inject_iconpool-v146.c):
  cmp attempt #3->#1 at 0x65fc+0x6628 (fault -> giving up, no retry),
  trim sleep(2) call nop at 0x67d8 (census round0 immediate),
  v145->v146 strings both binaries, ldid re-sign, sizes unchanged
  (iconpool 68976, HakiosMetal 22888000). APFS rebuilt from v145 image
  via refs/hakios-sunfish-tools tools/apfs, only 2 binaries changed,
  small image 18219008 delta 0. SHA256SUMS 19/19, zip integrity +
  extraction verified, replaceable v145 dry-check. REPORT-v146.txt.
  Drive Muse/OnePlus 15 iOS subfolder (1bu02csS4EF26Hd32ey5wLCbNCUGtx4Wz):
  patch 1lxSx9U3-uPuYmw009TGl76_QK2eKGJIX, report 1yKktuGrWeRL4BX5t9R_zwoRSaTWpGTPw.
- Screen: lock/Home FPS~61 expected if PTDefaults gate passes, widget
  white expected, spinner/logo may repeat (per-boot fault), not
  guaranteed. BT/Wi-Fi/sound/camera/120Hz unchanged. Proof: banner
  v146, census round0, bsinit giving up without SB signal9, swaps
  baseline. Device result pending; no flash/wipe. GitHub not updated.

## Probe v146 result + v147 accountsd-unfreeze patch (2026-12-25)
- v146 on device (owner: logo ~0.5s then black; logs
  patch-log-9c5332e3/probe-log-b60d7834/log-de09fb6f, capture >=6/20):
  census round 0-20, sbPid 32 alive whole capture, SpringBoard crash 0
  (v145 signal9 x59 cured), bsinit x1 four defaults ok, PTDefaults 0.
  backboardd[37] signal10 x1 before trim, respawn [111]. swap-present
  #1/#2 surface, #3/#4 clear, vsync callback cleared x1, swapsShown 4
  layers 0x0 lastSwapAgeMs 72559, panel 120 refresh 60. gate68 mq/rl 0,
  sbprobe mqTicks 0 x30: SB main thread synchronous wait, stack #20+
  frozen (180b18e34/180afd9e4/1a49784bc, no symbols in log).
  Display clear sequence also in v137 baseline, then present resumed;
  v146 no present after clear.
- Suspect: immediate trim froze accountsd[67] round 0 before bsinit/
  any swap; v137 never froze accountsd (trim after bsinit, only
  searchd/carkitd/cameracaptured). Same class as v120 chronod freeze
  (SB alive, ticks 0, logo). dmd/linkd froze round5, after black
  already -- not primary. backboardd early crash = per-boot variance
  candidate. accountsd cause hypothesis, not proven (no symbols).
- v147 (small private patch, any v76-v146 folder, 23739545 bytes,
  sha256 ac5a403f5ecde3d12e0426ea7a7a01cdae3f6cdcb46421150af22da0e3b259de;
  banner v147, bootargs 337, RAM-only, no auto reboot): v146 config
  exact, bsinit no-retry + immediate census kept, dmd still frozen.
  Only change: trim string accountsd->noaccount in iconpool binary
  (same size 68976, ldid re-sign), gate v147 strings both binaries.
  APFS rebuilt from v146, only 2 binaries changed, small image
  18219008 delta 0. SHA256SUMS 19/19, zip integrity + extraction
  verified, replaceable v146 dry-check. REPORT-v147.txt.
- Screen: lock/Home FPS~61 expected if accountsd gate, widget white
  expected, black/logo/spinner may repeat, not guaranteed.
  BT/Wi-Fi/sound/camera/120Hz unchanged. Proof: banner v147, census
  round0, NO SIGSTOP accountsd, mqTicks rising, swaps baseline.
  Device result pending; no flash/wipe. GitHub not updated.

## Probe v155 result + v156 global refresh word patch (2026-12-25)
- v155 on device (logs probe-log-7d560fd5/log-ebb551f9, capture 8/20
  partial): banner v155, published refresh 60 line, refreshHz 60,
  swapsShown 1256 frozen lastSwapAgeMs 48108, chronod signal10 x3,
  SpringBoard signal10 x2 then respawn crash-loop far 0x2079466b8,
  alloc fail 0. v154 baseline swaps 15485.
- Root cause own patch defect: 8 mov w12,#120 sites are the real
  publish path (publishModes/stateLog/present/show/armVSync x2/vsync/
  swapNotifications, disasm verified), but csel picks global display
  config refresh word when 1..240; word was 60 at kernel file
  0x27a300 (VA 0x727e300), so default 120 never won. Crash not from
  120 (never published, no alloc fail), per-boot variance class.
- v156 (small private patch, any v76-v155 folder, 23740809 bytes,
  sha256 a960feca28f2b90960fa3e7c912c675cd65646ed1c7c28e2d6b71f777a2f0ad1;
  banner v156, bootargs 337, RAM-only, no auto reboot): only change
  global refresh word 60->120, 8 default sites kept, fb_hz still
  overrides. Kernel sha256 20b4045218fe3e3637f5e48fd601791ae40ee0c224da730b107d94e04485a415.
  APFS from v155, 2 binaries gate v156, delta 0. SHA256SUMS 19/19,
  zip integrity + extraction verified. REPORT-v156.txt.
  Drive Muse/OnePlus 15 iOS subfolder (1bu02csS4EF26Hd32ey5wLCbNCUGtx4Wz):
  patch 1MK5LE4jV-dVJYarCyKbOgwliMQRcvxdp, report 1fqSmwuBmST98rDwvu1tiFz3NDuImtRjT.
- Screen: lock/Home/Settings, swipe FPS may pass 61 toward 120,
  widget white expected, alloc-fail black/spinner possible now that
  120 really publishes, not guaranteed. BT/Wi-Fi/sound unchanged.
  Proof: published refresh 120 line, refreshHz 120, vsync ~1800/15s,
  alloc fail count, swaps baseline. Device result pending; no
  flash/wipe. GitHub not updated.

## Probe v156 result + v157 baseline restore (2026-12-25)
- v156 on device: unlock/Home, FPS overlay 61, then spinner from Home.
  Log log-d4bff68a capture 20/20: published refresh 120, refreshHz 120,
  panelHz 120, vsyncDelivered 35667 (~1808/15s), swapsShown 7391,
  alloc fail 1. Present capped exactly 60.2 fps (61 frames/1011ms),
  spinner period 23.9 fps. v154 baseline swaps 15485.
- FPS cap: kernel publish correct (mode refresh 120<<16, vsync payload
  duration 199999 ticks), backboardd/CA presents every 2nd vsync
  (divider 2), likely iPhone12,1 60Hz profile / ProMotion capability;
  exact property unproven.
- Spinner chain: Spotlight signal10 x5 crash-loop, then SpringBoard
  signal10 x2 (esr 56000080), chronod x1, powerexceptionsd x12 after
  (trim-listed but spawned after census stopped, never SIGSTOP).
  120 not proven crash cause, alloc fail ~0, but zero gain + below
  baseline, so revert per stability gate.
- v157 (small private patch, any v76-v156 folder, 23740985 bytes,
  sha256 a2d4a0c4f7aae9a589679ad44b5d4e6f7a8eee252e1e31d089f927aa800cdca4;
  banner v157, bootargs 337, RAM-only, no auto reboot): exact v154
  baseline kernel restored (sha256 308a6761...), APFS from v156 with
  2 gate-v157 binaries, delta 0. SHA256SUMS 19/19, zip integrity +
  extraction verified. REPORT-v157.txt. Drive Muse/OnePlus 15 iOS:
  patch 10dIBElXKe2g267ROHmkXzDcj6Ro6QyKW, report 1lYi109s1e28oNN7ZTRiAsYmPbHLKEDAo.
- Screen: lock/Home/Settings, FPS ~61, widget white expected.
  Proof: published refresh 60, refreshHz 60, swaps baseline, crash count.
  Device result pending; no flash/wipe. GitHub not updated.

## Probe v157 result + v158 lsd trim patch (2026-12-25)
- v157 on device: logo stuck. Log log-f0f2d404 (1925 lines, capture
  4/20 partial): census round 0-17, sbPid 32 alive, SpringBoard crash 0,
  swapsShown 2 layers 0x1 lastSwapAgeMs 56401, refreshHz 60 panelHz 120,
  freeMB min 28. Crash xpcproxy signal10 x10, lsd signal10 x4,
  backboardd signal10 x1. Same v154 baseline config (swaps 15485) --
  per-boot variance is now the main gate.
- Divergence after census round 5 (rounds 0-5 identical to v154):
  lsd[64] signal10 pc 20fbe660c esr 92000007, respawn lsd[127/128/129]
  same pc; SpringBoard cpuMs 1823 threads 7 main-wait (v154: 10990,
  threads 50). xpcproxy x10 after backboardd death, generic launcher,
  never frozen. Census stops round 30 (v156 powerexceptionsd spawned
  after stop, never SIGSTOP).
- v158 (small private patch, any v76-v157 folder, 23741048 bytes,
  sha256 839775ab3f800a0c91a397f568a8872a25aca0bee74c98d84cde9199a53ef687;
  banner v158, bootargs 337, RAM-only, no auto reboot): trim slot
  installcoordinationd (0 SIGSTOP in all logs, offset 0x7c54) -> lsd;
  census rounds 30->90 (cmp w20,#0x1e->#0x5a at 0x697c, disasm verified);
  gate v158 strings both binaries, ldid re-sign, sizes unchanged.
  Kernel exact v154/v157, refresh 60, archive gate open, widgets frozen,
  accountsd/chronod untouched, bsinit no-retry. APFS delta 0.
  SHA256SUMS 19/19, zip integrity + extraction verified. REPORT-v158.txt.
  Drive Muse/OnePlus 15 iOS: patch 1dT-auH3ifd8I8qnJr8Vnqy0oiw1UlUfR,
  report 1LChbgS0KjJA9jn3gpkM6eSYUUEBXovl7 (private, size verified).
- Screen: lock/Home/Settings FPS~61 expected if lsd churn was the gate,
  widget white expected, logo/spinner may repeat (lsd freeze wait risk /
  variance), not guaranteed. Proof: SIGSTOP lsd, census round>29,
  swaps baseline, crash count. Device result pending; no flash/wipe.
  GitHub not updated.

## v159 GPU Spotlight unhide (2026-12-25, result pending)
- User order: GPU first, Bluetooth later. v158 untested; its lsd trim +
  census 90 kept in v159.
- HakiosMetal hidden "Spotlight,SpringBoard" -> "SpringBoard" only;
  shown last slot MediaRemoteUI -> Spotlight. Same-size binary patch,
  ldid re-signed, memory-neutral (small image 18219008 delta 0),
  archive-miss gate open, SpringBoard still hidden (v141-143 regression),
  widgets frozen, refresh 60 baseline kernel 308a6761.
- Bluetooth deferred to next version: kernel source/toolchain deleted in
  2026-12-25 cleanup; iceland-exact BT sequence needs source rebuild,
  not a binary patch. Firmware stays private.
- Patch 23741201 bytes sha256
  8b7a0ab0c68767d6e0a74a39fb890cc4c52cf08b943e297447902a2273e1b7d3,
  SHA256SUMS 19/19, zip integrity + extraction verified. RAM-only.

## v159 result + v160 lsd trim revert (2026-12-25)
- v159 logo stuck, swapsShown 2, crash 0, census round 26, SIGSTOP
  lsd[64] x27, SpringBoard cpuMs 2904 thread 7 wait. Spotlight never
  spawned (no HakiosMetal[Spotlight] line) — GPU unhide untested, not
  the cause. lsd freeze = synchronous-wait deadlock (accountsd/chronod
  pattern); v157 second boot reached Home without lsd freeze.
- v160: trim slot lsd -> nolsd only; Spotlight GPU unhide + census 90
  kept, refresh 60, widgets frozen. Patch 23741288 bytes sha256
  f24c99193c6790c871bb7d1cd713cea143b85910cf66f5c2f0143d4faaba56d6,
  SHA256SUMS 19/19, zip integrity + extraction verified. RAM-only.


- v160 result (2026-12-26): Home stable, icons colored, FPS ~61,
  Search/Spotlight blur/Siri Suggestions/keyboard, Control Center,
  Settings opens with no spinner, widgets white. Log capture 20/20,
  swapsShown 15306, layers 0x1, refreshHz 60, panelHz 120,
  freeMB 158. Spotlight Metal (metal_m2v default-on, Adreno 840
  device) proven; no Spotlight/SpringBoard crash. Baseline stable
  on that boot; per-boot variance remains the main gate.
