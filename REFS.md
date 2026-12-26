# OnePlus 15 iOS RAM boot — hardware / reference notes

Current proven state: **v160** (2026-12-26) — iOS 27.2 RAM-boots to
the Home Screen with working touch and Spotlight Metal; widgets
white, Bluetooth/Wi-Fi/sound/camera not working. See `README.md`,
`STATUS.md` and `CHANGELOG.md`. All boots are RAM-only
(`fastboot boot`); nothing is flashed, wiped or repartitioned.

## Device (verified from the owner's firmware extract, 2026-12-17)

- Device: OnePlus 15, hardware **PLK110** (China), software CPH2747
  global convert used for testing; codename `infiniti`, device
  `OP611FL1`, fastboot product `canoe`.
- SoC: Qualcomm **SM8850** Snapdragon 8 Elite Gen 5 (canoe,
  soc_id 660), 2 prime cores (cpu@10000/10100) + 6 small cores.
- GPU: **Adreno 840**, chipid `0x44050a01`, gen80200 firmware
  (bring your own; never published here).
- Display: BOE **AD296** panel, 1272×2772, panel scan 120 Hz,
  framebuffer `0xfc800000`, panel INTF MDSS+`0x18f000`.
- Touch: **Synaptics S3910** TCM over SPI (GENI serial engine) —
  proven working with correct coordinates since v90.
- GICv3: distributor `0x17000000`, redistributor `0x17080000`.
- Bootloader: unlocked (required; verified on the test unit).
- Identity: current profile `iPhone12,1` (About shows iPhone 11).
  No `iPhone19,7` DeviceTree/IPSW identity is available here, so no
  fake identity is used.

## Upstream / references

- **Project-Aloha** `mu_aloha_platforms` — UEFI base, `oneplus-plk110`
  target (SM8850/KaanapaliPkg). Main UEFI path.
- **HackiOS** — loader/kernel path after UEFI. Main path.
- **UniXNU** — reference only, not the main path.
- **ios-hyper** (Xiaomi 17 Pro Max, same SM8850/Adreno 840) —
  reference for the Adreno gen8 + Turnip + metal2vulkan GPU path.
- **UniXNU-iceland** (OnePlus Pad 4, same SM8850, macOS) — audited
  as reference for GPU/Bluetooth/Wi-Fi; its NativeMetal source is
  not published and is macOS-only, so iOS stays on
  Turnip + metal2vulkan.

## Known gates after v160 (order of work)

1. GPU completion: SpringBoard Metal (needs MPSImage metallib staged
   memory-neutrally), widget data/timeline/surface-notify gate.
2. Bluetooth: GENI SE18 UART controller bring-up (power sequence,
   firmware download; firmware bring-your-own).
3. Wi-Fi: Peach/WCN7860 driver port (firmware bring-your-own).
4. 120 Hz presentation cap (publish proven, present capped ~60 fps),
   then 165 Hz if a DSI panel mode switch lands.
5. Sound: ADSP/ACDB/amp; volume HUD.
6. Camera last. Boot menu / permanent install only as a separate
   explicitly approved step.
