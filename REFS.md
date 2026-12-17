# OnePlus 15 iOS RAM boot — প্রস্তুতি

- Codename: infiniti (postmarketOS: oneplus-infiniti), SoC platform kaanapali
- Chip: Qualcomm SM8850-AC Snapdragon 8 Elite Gen 5, 2x Oryon V3 Phoenix L 4.6GHz + 6x Phoenix M 3.62GHz
- GPU: Adreno 840
- Display: 6.78" LTPO AMOLED 1272x2772, 165Hz, panel AA601 (global; china variant আলাদা panel হতে পারে)
- Touch: Synaptics S3910 (TOUCHSCREEN_SYNAPTICS_TCM_SPI) — extract-এ নিশ্চিত করতে হবে
- RAM: 12/16GB LPDDR5X, UFS 4.1
- Bootloader: ব্যবহারকারীর unit unlocked (2026-12-17 জানানো)

## বিদ্যমান port
- OnePlus 15-এর জন্য HackiOS/UniXNU port পাওয়া যায়নি (2026-12-17 search)।
- কাছের reference: UniXNU-Pagani SM8750 (OnePlus 13T, Adreno 830), HackiOS OnePlus 8 (instantnoodle), ios-guacamole OnePlus 7 Pro iOS 27.2।
- Mu-Silicium/U-Boot: OnePlus 15-এ U-Boot fastboot boot (RAM only) প্রমাণিত বলে report আছে (srx-nixos-hardware) — loader পথের জন্য ভালো সংকেত, নিজে যাচাই বাকি।

## পথ
Turbo 3-র মতো: firmware extract → DTB থেকে board package → UEFI/loader probe (fastboot boot, flash নয়) → kernel → RAM boot system image। Private package, public upload নয়।
