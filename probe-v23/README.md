# OnePlus 15 RAM boot probe v23 — PRIVATE

## v22 result (proven)
- Video (32.7 s): bottom band cyan+1 (~0–3 s), yellow+2 (~4–5 s),
  green+3 (~6–32 s, StartImage). At ~9 s the loader stage row shows
  **6 white blocks** (USB started) plus a thin **red line**
  (exception handler entered); unchanged to the end of the video.
- probe-log: hash OK, product `canoe`, unlocked yes, `Booting OKAY`;
  no fastboot/adb on the PC up to at least t+115s. So the payload
  reservation fix worked (stage 4/5/6 reached), but the PC never
  saw the xnuloader fastboot device, and a fault followed.

## Root cause and the v23 fix
- `UsbInitDxe` was present in the firmware volume but was **not in
  the APRIORI dispatch list**, so it never ran and the USB
  PHY/controller was never initialised. The loader's `start_ex`
  still returned success (stage 6), but there was no enumeration
  and the USB event loop faulted. This was our package defect.
- v23 adds `UsbInitDxe` to APRIORI right after `UsbDeviceDxe`
  (same order as the oneplus-salami reference).
- Loader diagnostics improved: on a fault only a red **line** is
  painted, so the white stage blocks stay visible (v22's red row
  erased the last stage). The log-partition flush before the USB
  loop is skipped in diagnostic builds (UFS is skipped anyway).
- New cyan sub-stage blocks in a second row: 1 = command loop
  entered, 2 = `handle_event` returned once, 3 = host connected,
  4 = first command received.
- All previous fixes together: BootShim literal-pool fix, identity
  page-table, watchdog, Clock/UFS/OplusStorage/DDRInfo/Ocdt/
  OplusS4Reset dispatch skipped, synchronous launch, loader fb-base,
  64 MB XNU Payload reservation, compatibility check.

## Marker meanings
- Bottom band: cyan+1 searching, yellow+2 LoadImage, green+3
  StartImage, magenta+4 failed/returned, magenta+5 loader not found.
- Top white blocks: 1 entry, 2 GOP/platform, 3 watchdog,
  4 payload parsed, 5 USB start attempted, 6 USB started
  (xnuloader fastboot should appear on the PC), 7 USB unavailable,
  8 kernel payload. Red line through the row = exception/fault.
- Cyan blocks below: USB sub-stages 1–4 as above.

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
