# OnePlus 15 RAM boot probe v26 — PRIVATE

## v25 result (proven)
- Photo (2026-12-18 00:12, crop-checked): green band + 3
  (StartImage); early-DXE row 5 white blocks; loader stage row
  **6 white blocks** (USB started); cyan USB sub-stage **2 blocks**
  (loop entered, handle_event returned); magenta row **8 blocks**
  (the cap: handle_event returned at least 128 times); red
  exception line. Cyan 3 (host connected) never appeared.
- probe-log: hash OK, product `canoe`, unlocked yes,
  `Booting OKAY`; no fastboot/adb on the PC to t+80s (log ends).
- Compared with v23 (cyan 2, fault) and v24 (cyan row gone,
  regressed): v25 advanced the observability — the USB event loop
  spins returning NoEvent, but the host never connects, and a fault
  still happens afterwards. Exact faulting call unknown.

## v26 fix
- Host-side USB drivers (XhciPciEmulationDxe, XhciDxe, UsbBusDxe,
  UsbMassStorageDxe) are no longer dispatched in APRIORI; they stay
  in the firmware volume. The DWC3 is dual-role, so the host stack
  may claim it before the loader's device-mode start.
- KingMark7 connects the USB function/device handles
  non-recursively (Recursive=FALSE), so child host drivers are not
  connected either.
- Loader paints a yellow row = last real USB event (2 state-change,
  3 transfer, 4 OEM, 10 connected, 11 disconnected; no yellow row
  means handle_event only ever said NoEvent), re-signals the Qcom
  USB init event every ~5 s while no host is connected, and the
  magenta handle_event count row now uses small blocks capped at 16.
- Diagnostic exception handler no longer flushes the log partition
  (a hang suspect in v22–v25); it holds the red marker for the photo.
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
- Magenta small blocks: 1 USB protocol found, 2 start_ex OK, then
  log2 of handle_event returns (capped at 16).
- Yellow small blocks: last USB event (see above).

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
