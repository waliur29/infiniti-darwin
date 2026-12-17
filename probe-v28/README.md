# OnePlus 15 RAM boot probe v28 — PRIVATE

## v27 result (proven)
- Video (7.5 s, frame-checked): full stripes, early-DXE row 5 white
  blocks, cyan sub-stage row **8 blocks** (Calibration/Vcs done),
  bottom white **1** (checkpoint 1); screen black from ~3.5 s to
  the end. Checkpoint 2 (clock done) never appeared and the loader
  never launched.
- probe-log: hash OK, product `canoe`, unlocked yes,
  `Booting OKAY`; no fastboot/adb on the PC to t+55s (log ends
  there, poll incomplete). xnuloader fastboot did **not** appear.
- Diagnosis: stock-position ClockDxe hangs or gates the display
  clocks before anything else can run — the same stop as v12.
  Whether it hangs or only kills the display is unknown, but
  either way the loader never starts, so USB enumeration cannot
  happen. Our package defect.

## v28 fix
- ClockDxe APRIORI dispatch moved to the **very end** of the list,
  immediately before KingMark7 launches the loader — after
  SPMI/PMIC, DisplayDxe and UsbInitDxe have all dispatched. If
  ClockDxe needs those drivers first, it can now complete; if it
  only gates display clocks, the loader still launches right
  after it and the PC poll is the evidence. If it still hangs,
  the last visible markers will be the full white checkpoint rows
  (not the v27 cyan-8 stop), which separates the two cases.
- Loader unchanged from v26/v27 (sha256
  `d137436ad12b90556e81e62fe3bcc6673a31c9622b0169f861709f1ffa5acc90`).
- All previous fixes together: BootShim literal-pool fix, identity
  page-table, watchdog, UFS/OplusStorage/DDRInfo/Ocdt/
  OplusS4Reset dispatch skipped, host-side USB dispatch skipped,
  synchronous launch, loader fb-base, 64 MB XNU Payload
  reservation, UsbInitDxe dispatch, USB-only non-recursive
  connect, compatibility check.
- img sha256 `ea526d7d4030828f1d094c4eca8524e4dbe94003f1aff0b67fcc47b0d4d2210b`, header v3.

## Marker meanings
- Bottom band: white+7 connecting USB handles, cyan+1 searching,
  yellow+2 LoadImage, green+3 StartImage, magenta+4 failed/returned,
  magenta+5 loader not found. (May be invisible if ClockDxe gates
  the display clocks.)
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
  The script checks product + unlocked and sends nothing on
  mismatch. RAM-only: no flash, no wipe, no repartition.

## Run
1. Extract into a **new, separate folder**; do not mix old files.
2. Phone in fastboot mode, USB connected, run `1-probe.cmd`.
3. Wait the **full 240 s poll** even if the screen goes black.
   Video/photo the screen and send `probe-log.txt`. xnuloader in
   the poll = USB enumeration works.
4. If stuck, hold Power to force-restart back to Android. Do not
   rerun after a failure.
