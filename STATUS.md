# OnePlus 15 iOS RAM boot — অবস্থা

## Firmware যাচাই (2026-12-17)
- ফাইল: `oneplus15-firmware-20261217-0903.rar`, 18 MB, SHA256 মিলেছে (মূল ফাইলগুলো OK; soc0-র path-এ Windows backslash থাকায় সেগুলো আলাদা যাচাই)
- model=CPH2747 (global software), device=OP611FL1, build CPH2747_17.0.1.201(EX01), Android 17
- Hardware ব্যবহারকারীর কথা অনুযায়ী PLK110 (China), global convert
- SoC: soc_id 660, machine CANOE, family Snapdragon, revision 2.0 — SM8850 Snapdragon 8 Elite Gen 5 (canoe)
- DTB model: "Qualcomm Technologies, Inc. Canoe MTP,infiniti", board-id 8
- verifiedbootstate=orange → bootloader unlock প্রমাণিত (getprop-এর flash.locked=1 সম্ভবত stale)
- Display panel (bootargs): AD296_P_3_A0020_dsc_cmd, BOE
- Touch: Synaptics S3910 (synaptics-s3910:boe), SPI
- GPU: Adreno 840 v2, chipid 0x44050a01, gen80200/gen80000/gen80900 firmware + zap আছে
- GICv3: distributor 0x17000000, redistributor 0x17080000 size 2MB stride 256KB (Turbo 3-র মতোই কাঠামো)
- firmware.tar: 194 ফাইল, ADSP/CDSP/GPU/WLAN firmware আছে

## Board package প্রস্তুতি
- DTB extract হয়েছে `firmware/oneplus15-firmware-20261217-0903/fdt.dtb` (1.8MB)
- পরের ধাপ: peridot board package-এর কাঠামোয় infiniti package — panel AD296, touch S3910, clocks, DSI, TLMM, SPMI, SMMU, Adreno 840, UFS (1d84000.ufshc), ৮ core
- RAM boot: flash/wipe ছাড়া, private package আলাদা ফোল্ডারে

## সতর্কতা
- Firmware private, public upload নয়
- ছবি/ভিডিও upload বা flash/wipe-এর আগে অনুমতি লাগবে

## Board package + probe (2026-12-17)
- infiniti board package তৈরি (boards.py new --dts, panel AD296 ঠিক, GIC 0x17000000/0x17080000 size 2MB stride 256KB, Adreno 840, UFS 1d84000, touch S3910 spi@1a80000 irq158 reset159 নোট), boards.py check পাস, loader.efi build সফল।
- Consolidated private probe: infiniti-ramboot-probe-PRIVATE.zip sha256 ecea7b5866caf48ba96e9379308f3bbec480848c3ba7afe812d21f1a6fb39aa4, আলাদা ফোল্ডার, SHA256SUMS যাচাই OK।
- বাধা unknown: canoe UEFI image ও fb-base নেই, probe-loader.img তৈরি হয়নি, script hash যাচাই করে নিজে থামে, ফোনে কিছু পাঠায় না। Flash/wipe হয়নি।

## UEFI / fb / profile (2026-12-17)
- Project-Aloha mu_aloha_platforms-এ oneplus-plk110 target আছে (SM8850/KaanapaliPkg, 1272x2772, PLK110)।
- FD base 0xFF300000, size 0x400000, boot header v3 (build_cfg/sm8850.json)।
- Framebuffer candidate: extracted DTB cont_splash_region reg 0xFC800000 size 0x2b00000; board.dts loader fb-base-এ বসানো, ফোনে loader print দিয়ে যাচাই বাকি (unknown)।
- UEFI build সম্পূর্ণ হয়নি: clone/submodule-এর content execution-risk check-এ আটকেছে, তাই build/run করা হয়নি — ব্যবহারকারীর অনুমতি লাগবে।
- iPhone19,7 profile: iOS 27.2-এর iPhone19,7 DeviceTree/IPSW identity এখনো হাতে নেই (আছে iPhone12,1), তাই identity বসানো হয়নি; probe package-এ ভুয়া identity নেই।
