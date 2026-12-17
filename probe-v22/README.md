# OnePlus 15 RAM boot probe v22 — PRIVATE

## v21 result (proven)
- Photo (20:50): green band + 3 white blocks at the bottom
  (StartImage); loader stage **3** at the top (exception hook +
  watchdog); stage 4 (payload parsed) never appeared.
- probe-log: hash OK, product `canoe`, unlocked yes, `Booting OKAY`;
  no fastboot/adb up to at least t+60s.

## Root cause and the v22 fix
- After stage 3 the loader reads `PAYLOAD_BASE 0xF0000000` in
  `parse_payload()`. The OnePlus UEFI memory map had no region at
  that address (a gap), so the read faulted. This was our package
  defect; the reference redwood memory map has
  `XNU Payload 0xF0000000 0x04000000 Reserv WRITE_BACK_XN`.
- v22 adds the same 64 MB payload reservation.
- On a loader exception the top row turns **red** (stage 9).
- All previous fixes together: BootShim literal-pool fix, identity
  page-table, watchdog, Clock/UFS/OplusStorage/DDRInfo/Ocdt/
  OplusS4Reset dispatch skipped, synchronous launch, loader fb-base,
  compatibility check.

## Marker meanings
- Bottom band: cyan+1 searching, yellow+2 LoadImage, green+3
  StartImage, magenta+4 failed/returned, magenta+5 loader not found.
- Top white blocks: 1 entry, 2 GOP/platform, 3 watchdog,
  4 payload parsed, 5 USB start attempted, 6 USB started
  (xnuloader fastboot should appear on the PC), 7 USB unavailable,
  8 kernel payload. Red top row = exception/fault.

## Compatibility
- OnePlus 15 only (PLK110 / product `canoe`), bootloader unlocked.
  The script checks this and sends nothing on mismatch.

## Run
1. Extract the zip into a **fresh folder**; never mix old files.
2. Put the phone in fastboot mode, connect USB, run `1-probe.cmd`.
3. Video/photo the full 240 s and send `probe-log.txt`. At stage 6
   a fastboot device should appear on the PC.

## Safety
- RAM-only: no flash, wipe or partition change. If stuck, hold
  Power to force-restart back to Android. If it fails, do not rerun.
- Do not share this private package.
