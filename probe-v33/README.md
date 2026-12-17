# OnePlus 15 RAM boot probe v33 — PRIVATE

## v32 result (proven)
- Video (11.2 s, frame-checked): full stripes, early-DXE row
  5 white blocks; bottom band white 2 at ~7.5 s, then **white 5**
  (KingMark5 checkpoint) from ~8.5 s, unchanged to the end of
  the video. KingMark6/7, the middle diagnostic rows and the
  loader launch bands never appeared; the loader never ran.
- probe-log: hash OK, product `canoe`, unlocked yes,
  `Booting OKAY`; no fastboot/adb on the PC to t+90s (log ends
  there, poll incomplete). xnuloader fastboot did **not** appear.
- Comparison: regressed versus v31 (green+3, loader stage 6,
  cyan 2, magenta 16 cap). The only v32 change was installing a
  stub no-op Clock protocol at KingMark5, before
  SPIDxe/HSUartDxe/PmicGlink/UsbPwrCtrl/OplusSecurity/
  UsbfnDwc3/AcpiTable/UsbConfig/Buttons/DisplayDxe. Binary
  check: SPIDxe, HSUartDxe and DisplayDxe also reference the
  Clock protocol GUID and previously took the
  LocateProtocol-failed path; a stub returning EFI_SUCCESS with
  untouched out-parameters can hang the first consumer. Exact
  hanging driver unknown. Our package defect.

## v33 fix
- Stub Clock protocol now installs at **KingMark6** (after
  DisplayDxe/SimpleFbDxe), and `UsbConfigDxe` dispatch moves to
  right after KingMark6, so only the USB config chain sees the
  stub. `CPRDxe` dispatch is skipped (its binary also references
  the Clock protocol; not needed for RAM boot).
- New orange sub-checkpoint row between KingMark5 and KingMark6:
  1 = SPI/HSUart/PmicGlink done, 2 = UsbPwrCtrl/OplusSecurity/
  UsbfnDwc3 done, 3 = AcpiTable/Buttons/Display/SimpleFb done
  (bottom band stays white 5). If it still stops before
  KingMark6, the orange count names the group.
- KingMark7 middle diagnostic rows unchanged: blue =
  EFI_USBFN_IO handles, yellow = Qcom USB device handles, white
  1/0 = USB config protocol (`e722b03f`) present, green 1/0 =
  Clock protocol present.
- Loader unchanged from v26-v32 (sha256
  `d137436ad12b90556e81e62fe3bcc6673a31c9622b0169f861709f1ffa5acc90`).
- All previous fixes together: BootShim literal-pool fix, identity
  page-table, watchdog, UFS/OplusStorage/DDRInfo/Ocdt/
  OplusS4Reset/ClockDxe dispatch skipped, host-side USB dispatch
  skipped, AcpiTableDxe dispatch, allow-all Security arch
  protocol, synchronous launch, loader fb-base, 64 MB XNU
  Payload reservation, UsbInitDxe dispatch, USB-only
  non-recursive connect, compatibility check.
- img sha256 `c172019d4dc85df7b33f42030e69c8a9c5b13244cfdc60eea359aa342c27ef05`, header v3, 140 images verified.

## Marker meanings
- Bottom band: white+7 connecting USB handles (Security arch
  protocol missing), **white+8 connecting (protocol present)**,
  cyan+1 searching, yellow+2 LoadImage, green+3 StartImage,
  magenta+4 loader returned, magenta+5 loader not found,
  magenta+6 LoadImage SECURITY_VIOLATION, magenta+7 LoadImage
  ACCESS_DENIED, magenta+8 other LoadImage error.
- **Orange blocks (v33, row above the bottom band):** sub-checkpoints
  between KingMark5 and KingMark6 — 1 SPI/HSUart/PmicGlink done,
  2 UsbPwrCtrl/OplusSecurity/UsbfnDwc3 done, 3 AcpiTable/Buttons/
  Display/SimpleFb done. Bottom band white 5 + orange N = stopped
  in the next group; white 6 = KingMark6 reached.
- **Middle diagnostic rows (v32, black strips in the stripes):**
  blue blocks = EFI_USBFN_IO handle count, yellow blocks = Qcom
  USB device protocol handle count, white 1/0 = Qcom USB config
  protocol (`e722b03f`) present, green 1/0 = Clock protocol
  present (cap 16). The black strip proves the row was painted.
- Top white blocks: 1 entry, 2 GOP/platform, 3 watchdog,
  4 payload parsed, 5 USB start attempted, 6 USB started
  (xnuloader fastboot should appear on the PC), 7 USB unavailable,
  8 kernel payload. Red line through the row = exception/fault.
- Cyan blocks: USB sub-stages 1 loop, 2 handle_event returned,
  3 host connected, 4 first command.
- Magenta small blocks: 1 USB protocol found, 2 start_ex OK, then
  1+log2 of handle_event returns (capped at 16).
- Yellow small blocks: last USB event (2 state-change, 3 transfer,
  4 OEM, 10 connected, 11 disconnected; none = NoEvent only).

## Compatibility
- OnePlus 15 only (PLK110 / product `canoe`), bootloader unlocked.
  The script checks product + unlocked and sends nothing on
  mismatch. RAM-only: no flash, no wipe, no repartition.

## Run
1. Extract into a **new, separate folder**; do not mix old files.
2. Phone in fastboot mode, USB connected, run `1-probe.cmd`.
3. Wait the **full 240 s poll**. Video/photo the screen (include
   the middle blue/yellow/white/green diagnostic rows) and send
   `probe-log.txt`. Stage 6 + cyan 3 / yellow 10 + xnuloader in
   the poll = USB enumeration works.
4. If stuck, hold Power to force-restart back to Android. Do not
   rerun after a failure.
