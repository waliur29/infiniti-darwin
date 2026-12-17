# Changelog

## v25 probe (2026-12-18)
- v24 result: green+3, loader stage 6, no cyan USB sub-stage blocks
  (v23 had cyan 2), red exception line; no fastboot/adb to t+165s.
  Connect-everything regressed; exact faulting call unknown.
- v25 connects only USB function/device protocol handles, removes
  UsbMassStorage/UsbMsd APRIORI dispatch, paints cyan 1 before
  stage 6, magenta 1=USB protocol found, 2=start_ex OK. Result on
  device pending.

## v24 probe (2026-12-17)
- v23 result: green+3, loader stage 6, cyan USB sub-stage 2
  (handle_event returned once), red exception line; no fastboot/adb
  to t+60s. Host-connected (cyan 3) never appeared.
- Suspected cause: driver-binding USB drivers (UsbfnDwc3Dxe) never
  started because KingMark7 launches the loader before BDS
  ConnectController. v24 connects all controllers before launch,
  dispatches UsbMassStorage/UsbMsd, stalls between USB polls, adds
  magenta handle_event count blocks. Result on device pending.

## v23 (2026-12-17)
- UsbInitDxe dispatched in APRIORI; red-line fault marker; cyan USB
  sub-stage blocks.

## v22 (2026-12-17)
- 64 MB XNU Payload reservation at 0xF0000000; red exception row.

## v21 (2026-12-17)
- Loader fb-base / infiniti platform; launch bands held 3 s.

## v20 (2026-12-17)
- Synchronous loader launch from KingMark7; compatibility check.
