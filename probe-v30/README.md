# OnePlus 15 RAM boot probe v30 — PRIVATE

## v29 result (proven)
- Video (32.6 s, frame-checked): full stripes, early-DXE row 5 white
  blocks, bottom band white+7 (connecting USB handles) at ~13 s,
  cyan+1 at ~16 s, yellow+2 at ~19 s, then **magenta+4** from
  ~22 s to the end. Green+3 (StartImage) never appeared; each band
  stalls 3 s, so it would have been sampled — **LoadImage failed
  and the loader never ran**. No loader stage row, no cyan 3.
- probe-log: hash OK, product `canoe`, unlocked yes,
  `Booting OKAY`; no fastboot/adb on the PC to t+80s (log ends
  there, poll incomplete). xnuloader fastboot did **not** appear.
- Compared with v26 (green+3, loader stage 6, cyan 2, magenta 16
  cap, full 240 s poll): v29 **regressed** — it never reached the
  loader. The only APRIORI changes from v26 were SecurityStubDxe
  dispatch restored and AcpiTableDxe dispatch added. Which of the
  two breaks LoadImage is unknown; the exact EFI_STATUS was not
  recorded. Our package defect.

## v30 fix
- `SecurityStubDxe` dispatch skipped again (as in v13–v26, when
  LoadImage/StartImage worked); `AcpiTableDxe` dispatch **kept**
  before `UsbConfigDxe`, so the UsbConfig/UsbInit depex chain
  (ACPI SDT protocol) still dispatches. If the loader launches and
  enumeration works, SecurityStubDxe was the v29 culprit and the
  depex fix was right. If LoadImage still fails, the new marker
  below names the error and the AcpiTable/UsbConfig chain is next.
- KingMark7 now encodes a LoadImage failure: **magenta+6** =
  EFI_SECURITY_VIOLATION, **magenta+7** = EFI_ACCESS_DENIED,
  **magenta+8** = any other error. Magenta+4 now means only
  "loader returned after green+3".
- Loader unchanged from v26–v29 (sha256
  `d137436ad12b90556e81e62fe3bcc6673a31c9622b0169f861709f1ffa5acc90`).
- All previous fixes together: BootShim literal-pool fix, identity
  page-table, watchdog, UFS/OplusStorage/DDRInfo/Ocdt/
  OplusS4Reset/ClockDxe dispatch skipped, host-side USB dispatch
  skipped, synchronous launch, loader fb-base, 64 MB XNU Payload
  reservation, UsbInitDxe dispatch, USB-only non-recursive
  connect, compatibility check.
- img sha256 `be0d1454f1d700e8a3529624bc8046aeaeb3097ec17b91255297bc36fe86293e`, header v3.

## Marker meanings
- Bottom band: white+7 connecting USB handles, cyan+1 searching,
  yellow+2 LoadImage, green+3 StartImage, magenta+4 loader
  returned, magenta+5 loader not found, magenta+6 LoadImage
  SECURITY_VIOLATION, magenta+7 LoadImage ACCESS_DENIED,
  magenta+8 other LoadImage error.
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
