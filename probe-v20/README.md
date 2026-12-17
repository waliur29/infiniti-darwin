# OnePlus 15 RAM boot probe v20 — PRIVATE

## v19 result (proven)
- Video: full-screen stripes at ~13.2 s, 5 white blocks on the left,
  7 white blocks in the right band; unchanged until 39.6 s. No
  cyan/green/magenta band and no loader screen.
- probe-log: hash OK, product `canoe`, unlocked yes, `Booting OKAY`;
  no fastboot/adb up to at least t+110s.
- Diagnosis: white 7 = end of the APRIORI list (not the end of all
  DXE dispatch). The ReadyToBoot event and 15 s fallback timer never
  visibly launched the loader; exact cause unknown. v19's 1 s
  repaint timer could also erase the result band — a package defect.

## Changes in v20
- Synchronous loader launch directly from the Mark7 entry; no
  ReadyToBoot/timer wait. Repaint timer removed, result band stays.
- Loader read from the FREEFORM file via `ReadSection(RAW)`.
- Bottom band: **cyan** = searching the FV for the loader,
  **yellow** = loader found / LoadImage attempt, **green** =
  StartImage entered, **magenta** = launch failed or loader returned.
- A loader screen / xnuloader fastboot may appear; unknown.

## Compatibility (checked first)
- OnePlus 15 only (hardware PLK110 / product `canoe`), bootloader
  **unlocked**. The script checks product and unlocked state and
  sends nothing if they do not match.
- Windows PC with `C:\platform-tools\fastboot.exe` (or fastboot in PATH).

## Run (one click)
1. Extract the zip into a **fresh folder**; never mix files from an
   older folder.
2. Put the phone in fastboot mode and connect USB.
3. Run `1-probe.cmd`. The script verifies SHA256 hashes first.
4. Wait the full 240 s; send screen video/photo and `probe-log.txt`.
   Report the band colour and whether loader text appeared.

## Safety and returning to Android
- RAM-only: no flash, wipe or partition change.
- If stuck, hold Power to force-restart back to Android.
- If it fails, do not rerun the same package; send log/video first.
- Do not share this private package. A future public version for
  other users will contain no personal firmware/IPSW/private
  binaries — each user supplies proprietary files from their own
  device or a lawful source, or a script extracts/builds them.
