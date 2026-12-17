# Changelog

## v23 probe (2026-12-17)
- v22 result: cyan+1, yellow+2, green+3; loader stage 6 (USB
  started) + red exception line at ~9 s; no fastboot/adb to t+115s.
- Root cause: UsbInitDxe in the FV but not in APRIORI, never
  dispatched, USB PHY/controller never initialised. v23 dispatches
  it after UsbDeviceDxe; fault marker is now a red line that keeps
  stage blocks visible; log flush skipped; cyan USB sub-stages.
  Result on device pending.

## v22 (2026-12-17)
- 64 MB XNU Payload reservation at 0xF0000000 (v21 faulted in
  parse_payload); red exception row marker.

## v21 (2026-12-17)
- Loader source board.dts gains `loader { fb-base }`; infiniti
  platform in loader.efi; launch bands held 3 s; loader stage markers.

## v20 (2026-12-17)
- Synchronous loader launch from KingMark7; repaint timer removed;
  compatibility check.

## v19 (2026-12-17)
- Embed loader.efi in FV, launch at ReadyToBoot with 15 s fallback.
  Result: stayed at white7, no loader screen.
