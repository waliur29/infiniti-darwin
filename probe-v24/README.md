# OnePlus 15 RAM boot probe v24 — PRIVATE

## v23 result (proven)
- Photo (2026-12-17 23:42, crop-checked): green band + 3
  (StartImage); early-DXE row 5 white blocks; loader stage row
  **6 white blocks** (USB started); cyan USB sub-stage **2 blocks**
  (command loop entered, `handle_event` returned once); red
  exception line(s) through the marker rows. Cyan 3 (host
  connected) never appeared.
- probe-log: hash OK, product `canoe`, unlocked yes,
  `Booting OKAY`; no fastboot/adb on the PC to at least t+60s
  (log ends there).

## Suspected cause and the v24 fix
- `UsbfnDwc3Dxe` is a driver-binding driver: its entry point only
  registers the binding; the DWC3 function driver starts on
  `ConnectController`, which BDS normally performs. KingMark7
  launches the loader synchronously at the end of APRIORI, before
  BDS connects anything, so the DWC3 driver likely never started
  and `handle_event` faulted before host-connected. This is a
  diagnosis from code + markers, not yet proven on device; exact
  faulting call is unknown. ClockDxe is still skipped (display
  observability), which remains a possible factor.
- v24: KingMark7 connects every controller handle before launching
  the loader (white band+7 = connecting); `UsbMassStorageDxe` and
  `UsbMsdDxe` dispatched in APRIORI (oneplus-salami order); loader
  stalls 1 ms between USB polls so timer/interrupt events are
  serviced; new magenta row = log2 of `handle_event` returns.
- All previous fixes together: BootShim literal-pool fix, identity
  page-table, watchdog, Clock/UFS/OplusStorage/DDRInfo/Ocdt/
  OplusS4Reset dispatch skipped, synchronous launch, loader fb-base,
  64 MB XNU Payload reservation, UsbInitDxe dispatch, compatibility
  check.

## Marker meanings
- Bottom band: white+7 connecting controllers, cyan+1 searching,
  yellow+2 LoadImage, green+3 StartImage, magenta+4 failed/returned,
  magenta+5 loader not found.
- Top white blocks: 1 entry, 2 GOP/platform, 3 watchdog,
  4 payload parsed, 5 USB start attempted, 6 USB started
  (xnuloader fastboot should appear on the PC), 7 USB unavailable,
  8 kernel payload. Red line through the row = exception/fault.
- Cyan blocks: USB sub-stages 1 loop, 2 handle_event returned,
  3 host connected, 4 first command.
- Magenta blocks: log2 of handle_event returns (1=1, 2=2, 3=4,
  4=8, ... capped at 8).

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
