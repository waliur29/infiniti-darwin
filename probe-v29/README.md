# OnePlus 15 RAM boot probe v29 — PRIVATE

## v28 result (proven)
- Video (17.7 s, frame-checked): full stripes, early-DXE row 5 white
  blocks, cyan sub-stage row 8 (Calibration/Vcs done) at ~6 s, then
  bottom black band + white **6** (KingMark6 checkpoint) from ~7 s;
  screen black from ~13.5 s to the end. KingMark7 white+7 and the
  loader launch bands (cyan+1/yellow+2/green+3) never appeared —
  the loader never launched.
- probe-log: hash OK, product `canoe`, unlocked yes,
  `Booting OKAY`; no fastboot/adb on the PC to t+70s (log ends
  there, poll incomplete). xnuloader fastboot did **not** appear.
- Compared with v26 (loader stage 6, cyan 2, magenta 16 cap, no
  yellow row, full 240 s poll, no fastboot) and v27 (cyan 8,
  white 1, black ~3.5 s, loader never launched): v28 got further
  than v27 (checkpoint 6 vs 1) but regressed versus v26, which
  reached the loader. The only APRIORI change from v26 was late
  ClockDxe dispatch, so stock ClockDxe hangs or gates the display
  in both positions; which one is unknown. Our package defect.

## v29 fix
- ClockDxe dispatch skipped again (as in v13–v26).
- Code/depex trace found a likelier root cause for no enumeration:
  `UsbConfigDxe`'s depex needs ChipInfo, CmdDb, SMEM, PlatformInfo
  and the **ACPI SDT protocol** (`eb97088e`). `AcpiTableDxe` (which
  installs it) was in the firmware volume but never dispatched —
  KingMark7 launches the loader at APRIORI end, so non-APRIORI
  drivers never run. So `UsbConfigDxe` likely never dispatched,
  and `UsbInitDxe` (depex = Qcom USB config protocol, installed by
  UsbConfigDxe) never dispatched either, in v23–v28: loader stage 6
  and a spinning NoEvent loop, but no PHY/controller init and no
  host enumeration. v29 dispatches `AcpiTableDxe` in APRIORI right
  before `UsbConfigDxe`.
- `SecurityStubDxe` dispatch restored (oneplus-salami order): it
  installs the Security arch protocol, which is in
  `UsbfnDwc3Dxe`'s depex; it was commented out for PLK110.
- Loader unchanged from v26–v28 (sha256
  `d137436ad12b90556e81e62fe3bcc6673a31c9622b0169f861709f1ffa5acc90`).
- All previous fixes together: BootShim literal-pool fix, identity
  page-table, watchdog, UFS/OplusStorage/DDRInfo/Ocdt/
  OplusS4Reset/ClockDxe dispatch skipped, host-side USB dispatch
  skipped, synchronous launch, loader fb-base, 64 MB XNU Payload
  reservation, UsbInitDxe dispatch, USB-only non-recursive
  connect, compatibility check.
- img sha256 `a5104843bbee56f7da1fcb250b842ecc28f5313656e5bd1d53138aa923f8d148`, header v3.

## Marker meanings
- Bottom band: white+7 connecting USB handles, cyan+1 searching,
  yellow+2 LoadImage, green+3 StartImage, magenta+4 failed/returned,
  magenta+5 loader not found.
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
3. Wait the **full 240 s poll**. Video/photo the screen and send
   `probe-log.txt`. Stage 6 + cyan 3 / yellow 10 + xnuloader in
   the poll = USB enumeration works.
4. If stuck, hold Power to force-restart back to Android. Do not
   rerun after a failure.
