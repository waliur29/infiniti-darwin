# OnePlus 15 RAM boot probe v31 — PRIVATE

## v30 result (proven)
- Video (37.0 s, frame-checked) + clear photo: full stripes,
  early-DXE row 5 white blocks, bottom band **green+3**
  (StartImage), loader stage **6 white blocks** (USB started),
  cyan USB sub-stage **2**, magenta small blocks **16 (cap)** —
  handle_event returned at least 32768 times — red exception
  line(s), **no yellow event row** (NoEvent only). Cyan 3
  (host connected) never appeared.
- probe-log: hash OK, product `canoe`, unlocked yes,
  `Booting OKAY`; no fastboot/adb on the PC to t+130s (log ends
  there, poll incomplete). xnuloader fastboot did **not** appear.
- Comparison: recovered from v29 (LoadImage failed, loader never
  ran) back to the v26 position (green+3, stage 6, cyan 2,
  magenta 16 cap); AcpiTableDxe dispatch did not break LoadImage
  and did not fix enumeration either. Same place as v26.

## v31 fix
- Depex trace: `UsbfnDwc3Dxe`'s depex includes the Security arch
  protocol (`a46423e3-4617-49f1-b9ff-d1bfa9115839`), which no
  dispatched driver installed in v13-v30, so the DWC3 function
  driver likely never dispatched. Restoring stock
  `SecurityStubDxe` (v29) broke LoadImage instead: its Security2
  `Defer3rdPartyImageLoad` defers an image loaded from a NULL
  device path, which is how KingMark7 loads the loader.
- v31: KingDiagDxe (third in APRIORI, before UsbfnDwc3Dxe)
  installs an **allow-all Security arch protocol** (no
  Security2), satisfying the depex without the deferral.
  KingMark7 paints **white+8** (instead of white+7) while
  connecting USB handles if that protocol is present.
- Loader unchanged from v26-v30 (sha256
  `d137436ad12b90556e81e62fe3bcc6673a31c9622b0169f861709f1ffa5acc90`).
- All previous fixes together: BootShim literal-pool fix, identity
  page-table, watchdog, UFS/OplusStorage/DDRInfo/Ocdt/
  OplusS4Reset/ClockDxe dispatch skipped, host-side USB dispatch
  skipped, AcpiTableDxe before UsbConfigDxe, synchronous launch,
  loader fb-base, 64 MB XNU Payload reservation, UsbInitDxe
  dispatch, USB-only non-recursive connect, compatibility check.
- img sha256 `7b274b35ae35b3e7270c0cf9dc0a6b7b70fb68f7564d1011ab255c6be5e886eb`, header v3.

## Marker meanings
- Bottom band: white+7 connecting USB handles (Security arch
  protocol missing), **white+8 connecting (protocol present)**,
  cyan+1 searching, yellow+2 LoadImage, green+3 StartImage,
  magenta+4 loader returned, magenta+5 loader not found,
  magenta+6 LoadImage SECURITY_VIOLATION, magenta+7 LoadImage
  ACCESS_DENIED, magenta+8 other LoadImage error.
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
   `probe-log.txt`. White+8, stage 6 + cyan 3 / yellow 10 +
   xnuloader in the poll = USB enumeration works.
4. If stuck, hold Power to force-restart back to Android. Do not
   rerun after a failure.
