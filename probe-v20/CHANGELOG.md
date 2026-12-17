# Changelog

## v20 (2026-12-17)
- Launch HackiOS loader synchronously from KingMark7 entry instead of
  waiting for ReadyToBoot / 15s timer (v19 never visibly launched).
- Remove 1s band repaint timer that could erase the result band.
- Read loader via FV ReadSection(RAW); band cyan/yellow/green/magenta.
- Launcher stops if bootloader is not unlocked (compatibility check).

## v19 (2026-12-17)
- Embed loader.efi in FV, launch at ReadyToBoot with 15s fallback.
- Result: stayed at white7, no loader screen (video + probe-log).
