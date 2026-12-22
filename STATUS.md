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
