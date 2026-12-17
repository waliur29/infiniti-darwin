# OnePlus 15 RAM boot probe v27 — PRIVATE

## v26 result (proven)
- Photos (2026-12-18 00:21, crop-checked, two photos): green band
  + 3 (StartImage); early-DXE row 5 white blocks; loader stage row
  **6 white blocks** (USB started); cyan USB sub-stage **2 blocks**
  (loop entered, handle_event returned); magenta small blocks
  **14, then 16** (the cap: handle_event returned at least 32768
  times); **no yellow event row** (handle_event only ever said
  NoEvent); red exception line. Cyan 3 (host connected) never
  appeared.
- probe-log: hash OK, product `canoe`, unlocked yes,
  `Booting OKAY`; no fastboot/adb on the PC for the full 240 s poll.
- Compared with v25 (cyan 2, magenta 8 cap, red line): same place.
  Removing host-side USB dispatch (v26) did not change the outcome;
  the loop spins on NoEvent and the host never enumerates. Exact
  faulting call unknown. Our package defect.

## v27 fix
- ClockDxe APRIORI dispatch restored in its stock position (after
  Calibration/Vcs, before checkpoint 2). It was skipped from v13
  because v12 went black at ~28 s with checkpoint 2 unseen —
  ClockDxe hanging vs killing display clocks was never separated.
  Without it, no clock protocol exists when the USB drivers and
  the loader's start_ex run, so the DWC3/PHY likely never gets its
  clocks/power and the pull-up never appears. The oneplus-salami
  reference dispatches (patched) ClockDxe at this position; no
  patched ClockDxe exists for PLK110, so the stock binary is used.
- The screen may go black if ClockDxe gates display clocks. That
  alone is not failure: the script's 240 s PC poll is the evidence.
  xnuloader appearing in `fastboot devices` means enumeration
  works. If ClockDxe hangs instead, the watchdog reboot shows in
  the probe log / on screen.
- Loader unchanged from v26 (sha256
  `d137436ad12b90556e81e62fe3bcc6673a31c9622b0169f861709f1ffa5acc90`).
- All previous fixes together: BootShim literal-pool fix, identity
  page-table, watchdog, UFS/OplusStorage/DDRInfo/Ocdt/
  OplusS4Reset dispatch skipped, host-side USB dispatch skipped,
  synchronous launch, loader fb-base, 64 MB XNU Payload
  reservation, UsbInitDxe dispatch, USB-only non-recursive
  connect, compatibility check.

## Marker meanings
- Bottom band: white+7 connecting USB handles, cyan+1 searching,
  yellow+2 LoadImage, green+3 StartImage, magenta+4 failed/returned,
  magenta+5 loader not found. (May be invisible if the display
  clocks are gated by ClockDxe.)
- Top white blocks: 1 entry, 2 GOP/platform, 3 watchdog,
  4 payload parsed, 5 USB start attempted, 6 USB started
  (xnuloader fastboot should appear on the PC), 7 USB unavailable,
  8 kernel payload. Red line through the row = exception/fault.
- Cyan blocks: USB sub-stages 1 loop, 2 handle_event returned,
  3 host connected, 4 first command.
- Magenta small blocks: 1 USB protocol found, 2 start_ex OK, then
  1+log2 of handle_event returns (capped at 16).
- Yellow small blocks: last USB event (2 state-change, 3 transfer,
  4 OEM, 10 connected, 11 disconnected; none = NoEvent only).

## Compatibility
- OnePlus 15 only (PLK110 / product `canoe`), bootloader unlocked.
  The script checks this and sends nothing on mismatch.

## Run
1. Extract the zip into a **fresh folder**; never mix old files.
2. Put the phone in fastboot mode, connect USB, run `1-probe.cmd`.
3. Video/photo the full 240 s and send `probe-log.txt`, even if
   the screen goes black. At stage 6 + cyan 3 a fastboot device
   should appear on the PC; the script log records it either way.

## Safety
- RAM-only: no flash, wipe or partition change. If stuck, hold
  Power to force-restart back to Android. If it fails, do not rerun.
- Do not share this private package.
