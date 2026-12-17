# OnePlus 15 RAM boot probe v25 — PRIVATE

## v24 result (proven)
- Photo (2026-12-17 23:56, crop-checked): green band + 3
  (StartImage); early-DXE row 5 white blocks; loader stage row
  **6 white blocks** (USB started); **no cyan USB sub-stage
  blocks** (v23 had cyan 2); no magenta row; red exception line.
  Cyan 3 (host connected) never appeared.
- probe-log: hash OK, product `canoe`, unlocked yes,
  `Booting OKAY`; no fastboot/adb on the PC to t+165s.
- So v24 regressed versus v23: connecting every controller (plus
  dispatching host-side UsbMassStorage/UsbMsd) made the fault
  happen earlier or asynchronously. Exact faulting call unknown.

## v25 fix
- KingMark7 connects **only** handles bearing the USB
  function/device protocols (EFI_USBFN_IO, Qcom USB device),
  instead of every handle. White band+7 = connecting USB handles.
- UsbMassStorageDxe/UsbMsdDxe APRIORI dispatch removed again
  (host-side drivers); UsbInitDxe dispatch kept.
- Loader paints cyan 1 **before** stage 6, and magenta
  1 = USB protocol found, 2 = start_ex returned OK, then magenta
  becomes log2 of handle_event returns as in v24.
- All previous fixes together: BootShim literal-pool fix, identity
  page-table, watchdog, Clock/UFS/OplusStorage/DDRInfo/Ocdt/
  OplusS4Reset dispatch skipped, synchronous launch, loader fb-base,
  64 MB XNU Payload reservation, UsbInitDxe dispatch, compatibility
  check.

## Marker meanings
- Bottom band: white+7 connecting USB handles, cyan+1 searching,
  yellow+2 LoadImage, green+3 StartImage, magenta+4 failed/returned,
  magenta+5 loader not found.
- Top white blocks: 1 entry, 2 GOP/platform, 3 watchdog,
  4 payload parsed, 5 USB start attempted, 6 USB started
  (xnuloader fastboot should appear on the PC), 7 USB unavailable,
  8 kernel payload. Red line through the row = exception/fault.
- Cyan blocks: USB sub-stages 1 loop, 2 handle_event returned,
  3 host connected, 4 first command.
- Magenta blocks: 1 USB protocol found, 2 start_ex OK, then log2
  of handle_event returns (capped at 8).

## Compatibility
- OnePlus 15 only (PLK110 / product `canoe`), bootloader unlocked.
  The script checks this and sends nothing on mismatch.

## Run
1. Extract the zip into a **fresh folder**; never mix old files.
2. Put the phone in fastboot mode, connect USB, run `1-probe.cmd`.
3. Video/photo the full 240 s and send `probe-log.txt`. At stage 6
   + cyan 3 a fastboot device should appear on the PC.

## Safety
- RAM-only: no flash, wipe or partition change. If stuck, hold
  Power to force-restart back to Android. If it fails, do not rerun.
- Do not share this private package.
