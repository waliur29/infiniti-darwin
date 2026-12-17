# Changelog

## v22 probe (2026-12-17)
- v21 result: green band+3 (StartImage), loader stage 3 (watchdog),
  no stage 4; no fastboot/adb to t+60s.
- Root cause: UEFI memory map had no XNU Payload region at
  0xF0000000, so parse_payload faulted. v22 adds the 64MB
  reservation (redwood reference) + red exception row marker.
  Result on device pending.

## v21 (2026-12-17)
- Fix: loader source board.dts gains `loader { fb-base }`; infiniti platform now in loader.efi.
- Launch bands held 3s with white stage blocks; loader-internal stage markers (top row).
- v20 result: cyan -> magenta -> repaint white2 -> green -> black ~18.4s; no loader text/USB.


## v20 (2026-12-17)
- Launch HackiOS loader synchronously from KingMark7 entry instead of
  waiting for ReadyToBoot / 15s timer (v19 never visibly launched).
- Remove 1s band repaint timer that could erase the result band.
- Read loader via FV ReadSection(RAW); band cyan/yellow/green/magenta.
- Launcher stops if bootloader is not unlocked (compatibility check).

## v19 (2026-12-17)
- Embed loader.efi in FV, launch at ReadyToBoot with 15s fallback.
- Result: stayed at white7, no loader screen (video + probe-log).
