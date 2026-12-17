# OnePlus 15 RAM boot probe v32 — PRIVATE

## v31 result (proven)
- Photo (01:29, crop-checked): full stripes, early-DXE row 5 white
  blocks, bottom band **green+3** (StartImage), loader stage
  **6 white blocks** (USB started), cyan USB sub-stage **2**,
  magenta small blocks **16 (cap)** — handle_event returned at
  least 32768 times — red exception line(s), **no yellow event
  row** (NoEvent only). Cyan 3 (host connected) never appeared.
- probe-log: hash OK, product `canoe`, unlocked yes,
  `Booting OKAY`; no fastboot/adb on the PC to t+120s (log ends
  there, poll incomplete). xnuloader fastboot did **not** appear.
- Comparison: identical to v26/v30. Same place; the allow-all
  Security arch protocol neither regressed nor fixed enumeration,
  so that depex was not (the only) blocker.

## v32 fix
- Binary/depex trace: `UsbConfigDxe.efi` references the Clock
  protocol GUID (`241afae6-885f-4f6c-a7ea-c28eab79c3e5`) and
  installs the Qcom USB config protocol (`e722b03f`), which is
  `UsbInitDxe`'s only depex; `UsbfnDwc3Dxe.efi` also references
  `e722b03f`. Stock ClockDxe hangs or gates the display in both
  APRIORI positions tried (v27/v28) and no patched ClockDxe
  exists for PLK110, so nothing dispatched installs the Clock
  protocol. If UsbConfigDxe's entry fails without it, `e722b03f`
  never appears and UsbInitDxe never dispatches.
- v32: KingMark5 (after BdsDxe, before UsbPwrCtrlDxe/
  UsbfnDwc3Dxe/UsbConfigDxe) installs a **stub Clock protocol**
  (Revision + 63 no-op slots, all EFI_SUCCESS; out-parameters
  untouched). ABL fastboot had USB enumerated before this image
  booted, so DWC3 clocks/power are likely still on.
- KingMark7 paints persistent diagnostic rows in the middle
  stripes before connecting USB handles (see markers below).
- Loader unchanged from v26-v31 (sha256
  `d137436ad12b90556e81e62fe3bcc6673a31c9622b0169f861709f1ffa5acc90`).
- All previous fixes together: BootShim literal-pool fix, identity
  page-table, watchdog, UFS/OplusStorage/DDRInfo/Ocdt/
  OplusS4Reset/ClockDxe dispatch skipped, host-side USB dispatch
  skipped, AcpiTableDxe before UsbConfigDxe, allow-all Security
  arch protocol, synchronous launch, loader fb-base, 64 MB XNU
  Payload reservation, UsbInitDxe dispatch, USB-only
  non-recursive connect, compatibility check.
- img sha256 `63692ed288dac209bdbb763b4f1422241a4f68ebefa420f03f396c98b5f6e1c8`, header v3.

## Marker meanings
- Bottom band: white+7 connecting USB handles (Security arch
  protocol missing), **white+8 connecting (protocol present)**,
  cyan+1 searching, yellow+2 LoadImage, green+3 StartImage,
  magenta+4 loader returned, magenta+5 loader not found,
  magenta+6 LoadImage SECURITY_VIOLATION, magenta+7 LoadImage
  ACCESS_DENIED, magenta+8 other LoadImage error.
- **Middle diagnostic rows (v32, black strips in the stripes):**
  blue blocks = EFI_USBFN_IO handle count, yellow blocks = Qcom
  USB device protocol handle count, white 1/0 = Qcom USB config
  protocol (`e722b03f`) present, green 1/0 = Clock protocol
  present (cap 16). The black strip proves the row was painted.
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
3. Wait the **full 240 s poll**. Video/photo the screen (include
   the middle blue/yellow/white/green diagnostic rows) and send
   `probe-log.txt`. Stage 6 + cyan 3 / yellow 10 + xnuloader in
   the poll = USB enumeration works.
4. If stuck, hold Power to force-restart back to Android. Do not
   rerun after a failure.
