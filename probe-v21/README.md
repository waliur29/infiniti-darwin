# OnePlus 15 RAM boot probe v21 — PRIVATE

## v20 result (proven)
- Video frame check: stripes at start; bottom band **cyan** at
  ~4.7–10.3 s; **magenta** at ~10.5 s; full stripe repaint at ~11 s
  with 5 white blocks on top and 2 at the bottom; **green band** at
  ~12–18.3 s; screen fully black from ~18.4 s to the end. No loader
  text. **No yellow band in sampled frames** (a very brief yellow
  remains unknown).
- probe-log: hash OK, product `canoe`, unlocked yes, `Booting OKAY`;
  no fastboot/adb up to at least t+95s. No evidence the loader's
  USB/fastboot came back.
- Root cause found in code: the loader source `board.dts` had no
  `loader { fb-base }` section, so the `infiniti` platform was not
  in loader.efi at all (only in the package copy). The board could
  not be identified by GOP framebuffer.

## Changes in v21
- `loader { fb-base = <0xfc800000>; }` added to the source board and
  the loader rebuilt; the `infiniti` platform is now in the loader
  (verified in the build).
- Each launch band is held for **3 s** with white stage blocks:
  **cyan+1** = searching FV, **yellow+2** = loader found/LoadImage,
  **green+3** = StartImage entered, **magenta+4** = LoadImage failed
  or loader returned, **magenta+5** = loader not found in FV.
- Loader-internal stage markers: white blocks in a black row near
  the top = last stage reached. 1 = entry, 2 = GOP/platform,
  3 = exception hook + watchdog, 4 = payload parsed,
  5 = USB start attempted, 6 = USB started (xnuloader fastboot
  should appear), 7 = USB unavailable, holding in loader,
  8 = kernel payload launch. Console clear is disabled so markers
  are not erased.
- All previous fixes together: BootShim literal-pool fix, identity
  page-table, watchdog, Clock/UFS/OplusStorage/DDRInfo/Ocdt/
  OplusS4Reset dispatch skipped, synchronous launch, compatibility
  check.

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
4. Wait the full 240 s; **video the whole run** and send
   `probe-log.txt`. Report the bottom band colour + blocks and the
   top white block count.

## Safety and returning to Android
- RAM-only: no flash, wipe or partition change.
- If stuck, hold Power to force-restart back to Android.
- If it fails, do not rerun the same package; send log/video first.
- Do not share this private package.
