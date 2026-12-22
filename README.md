# OnePlus 15 iOS RAM Boot

Experimental RAM-only porting work to boot iOS on the OnePlus 15
(hardware **PLK110**, codename **`infiniti`**, Snapdragon 8 Elite
Gen 5 **SM8850 / canoe**) via UEFI and the HackiOS loader — no
flashing, no wipe, Android stays untouched.

> **⚠️ Experimental — Home Screen reached (2026-12-22, owner video): the phone unlocked past the lock screen to the Home Screen with working touch; Settings/General, Phone and Safari open. This is still a RAM-only research port, not a daily-driver iOS install: Bluetooth, Wi-Fi and sound are still broken; full GPU/UI acceleration is not proven, and per-boot crash-race boots (logo blink/stuck) still occur.**

> **2026-12-20 root-cause review:** v42–v46 stop at the same Apple logo (v46 log verified: SpringBoard crash loop cured, frame still not presented). Logs prove surfaces are created but no swap/present call is ever made, v47 kernel recognised the infiniti board but cmdpanel did nothing (panel not in command mode) and the SpringBoard crash loop returned; v48 removed panel_autorefresh and the crash loop cleared (zero signal 10, log verified), so autorefresh caused the v47 regression; the rebuilt infiniti kernel is cleared. Frame still not presented. v49 enabled display-scan (SM8850/Kaanapali clock offsets from mainline gcc-kaanapali.c/dispcc-kaanapali.c); on device the logo stayed, capture 20/20, zero signal 10, frame still not presented, and the log proves display-scan start ran (gcc/dispcc/intf1 mapped) but not which step failed — silent returns — while display_clocks never ran behind the gpu-a660 gate. v50 proved display-scan step by step on device: clocks on, GDSC powered, scan OK — but timing_engine_en 0 and every timing register 0 (frame 59296, line 1), no panel-scan calibration, no swap/present call, logo stayed. INTF register offsets verified exact against mainline dpu_hw_intf.c, but the panel INTF base is unproven (mainline intf_1 0x18e000 vs DSI ctrl0 mdp_intf_base 0x998f000); v51 proved the panel INTF is MDSS+0x18f000, command-mode TE autorefresh scanning at ~120 Hz (frame 164243->164255 in 100 ms, tear_autorefresh 0x80000001); the display pipeline is alive and timing registers reading 0 is expected for command mode. The blocker is userspace never swapping/presenting, and vsync notification type 9 (requested by backboardd, type 5 never requested) was refused by our kernel's 8-type cap. v52 proved the type-9 vsync fix on device (types 7+9 accepted, vsync delivered at 60 Hz) but only 2 swaps were ever made and the logo stayed; the panel scan model never set (continuous ~120 Hz readout rejected as implausible, outcome lines lost as printf) and wait-state never armed (it sat behind the GPU gate infiniti lacks — our defect). v53 was an all-in-one patch (wait-state armed from the framebuffer start, panel scan calibration logging, extended fb-state, first-swap detail); on device the logo stayed, capture 20/20, wait-state ran (backboardd/SpringBoard pids stable, main threads waiting, CPU still rising) but only 2 swaps were ever made. Its panel scan calibration failed with `last frame 0 line 0` while the same INTF counter moves at ~120 Hz: scanCalibrate() sets its 100 ms deadline before hakios_display_scan_start(), whose intf-probe sleeps 100 ms, so the calibration loop never ran and the continuous panel model was never tested (our defect). v54 reset that deadline after scan start and on device the panel scan passed (121 Hz, modelOk 1, phase-aligned vsync, vsyncDelivered 17946) yet only 2 swaps were ever made and the logo stayed. Disassembling the Darwin 27 IOMobileFramebuffer.framework then found the real defect (ours, since v52): notification type 9 is ReqDCPReset, not vsync (vsync is type 5, NeedSwap 6, Relbufinfo 7, FrameInfo 3), so the kernel had been telling CoreAnimation to reset the display 60 times a second; IsMainDisplay also answered 0, GetDisplayArea 0x0 and SupportedFrameInfo 0 tags. v55 never sends type 9, drives vsync type 5 with NeedSwap on the refresh timer, sends Relbufinfo/FrameInfo after each swap and fixes those selector answers; on device (2026-12-20) the DCP-reset spam was cured (power selector 1, swapWait 5, vs v54 ~35903/35895), FrameInfo was armed and delivered twice (fiMask 0x7e), capture 20/20, log 546933 bytes, platform infiniti, no panic, zero signal 10, CoreData disk-full 0 — but swap stayed 2, vsync/needSwap/relbuf stayed 0 (notifyMask 0x288, callbackMask 0x208) and the Apple logo stayed with no lock/Home Screen. Disassembling the Darwin 27 QuartzCore then found the next blocker: `ca_vbl`/`CA_FORCE_TIMER` is dead in Darwin 27, the AccelServer constructor clears the VBL flag bit (`this+0x61f` bit 1) and no code path sets it, so CoreAnimation always takes its own timer road and never calls EnableVSync; NeedSwap is not even imported, and the Relbuf port has no callback. v56 adds a libhakios Darwin 27 address-guarded hook (gated by `ca_vbl=1`) that sets the VBL bit in `add_vsync_source`/`set_vsync_enabled`, plus kernel relbuf port-refCon delivery with the real SWAP_ID, a SupportedFrameInfo output-count bug fix, zeroed setter outputs, VRR fixed at 60 Hz and selector/GetBlock IOLog diagnostics; small hash-verified patch into the v55 folder, RAM-only, no auto reboot. On device the hook fired, the VSync callback was set and swaps rose 2 -> 15 (relbuf/frameInfo 15 each), but every backboardd crashed after its first swap (signal 11, pc 0) and vsyncDelivered stayed 0: our relbuf delivery put the zero port refCon in the async callout slot, and VSync had a callback but no port of its own. v57 (kernel-only patch into the v56 folder) never sends a zero-callout notification (relbuf suppressed and counted) and delivers VSync/NeedSwap on the shared registered port; on device the crash was cured (zero signal 11/10) and vsyncDelivered reached 17937 (60 Hz), but swap stayed 2, relbufSuppressed was 2 and callbackMask was 0x228 (no type-7 relbuf callback) with the logo stuck. Two root causes, both ours: the kernel never published the SupportRelbufInfoCb property, so the framework's relbuf API answered "unsupported", CoreAnimation never set the relbuf callback and the double-buffer pool's 2 buffers were never released; and the vsync payload's second value (presentation time) was `now` instead of `now+period`, so CoreAnimation's deadline gate held the commit. v58 fixes both together (SupportRelbufInfoCb=1 OSNumber before registerService, presentation time now+period, SwapWait writes out[0], libhakios stub preserves x16/x17); on device the relbuf callback was set (callbackMask 0x2a8, relbuf delivered 2, vsyncDelivered 17940) but swap stayed 2 with the logo stuck. The symbolicated CA stack (vsync_callback -> wait_for_relbuf_info -> render_for_time/collect) and disassembly then proved the next bug, ours in every version: the vsync payload third value must be the frame duration, and the kernel sent a counter (~0), so the deadline gate (presentation+duration vs server+0x500) took the collect-only path. v59 is an all-gates patch: duration fix, triple buffering (double-buffer env removed), kernel fb-payload + send/drop + per-pid counters, and libhakios gate59 hooks on wait_for_relbuf_info/render_for_time/collect plus set_vsync_enabled caller LR, so one run either commits frames or proves the exact blocking gate; small hash-verified patch into the v58 folder, RAM-only, no auto reboot. On device v59 REGRESSED (swap 0, vsyncDelivered 0, callbackMask 0x288, power 0, gate59 render only 5, add_vsync_source never called): disassembly proved the gate59 stub selector in caller-saved w17 was clobbered by gate59_fields across the C call, dispatch fell through to reloc0 and render_for_time's body never ran (our defect; kernel duration fix innocent). v60 saves the selector to [sp,#88] across the call (verified in the built dylib), keeps gate59 hooks and the duration fix, and restores CA_FORCE_DOUBLE_BUFFERING=1; small hash-verified patch into the v59 folder, RAM-only, no auto reboot; On device v60 recovered the logo and swap 2, but vsync delivered only 8 times before CoreAnimation cleared the type-5 callback: disassembly proves normal CA idle shutdown (srv+0x618 countdown 3->0 while srv+0x500=inf; v58's 17940 vsyncs were the wrong-duration deadline never expiring), so nobody schedules new frames and SpringBoard/PosterBoard create no surfaces. v61 restores triple buffering and adds gate61 hooks on CA schedule/disable to prove whether schedule is called and where it stops; small hash-verified patch into the v60 folder, RAM-only, no auto reboot; device result pending. Screen expectation: the Apple logo may stay; lock/Home Screen is possible if the buffer pool was the blocker. v61 on device: logo, swap 2, vsync 8 then idle-disable, schedule only 8 early calls, no surfaces — triple buffering changed nothing. v62 (gate62 hooks, CA_ALWAYS_RENDER=1, soft backlight): dim logo, schedule/render >18k, vsync 17940, but SpringBoard main queue never serviced and no window. v63 proved main queue and runloop both 0 ticks in 30 probes. v64 stack samples symbolicated the block: SpringBoard main thread in a synchronous XPC reply wait (MCProfileConnection waitForMigration... <- BYSetupAssistantNeedsToRun <- SBSetupManager init); ManagedConfiguration never replies. v65 answers MCProfileConnection locally in SpringBoard (HackiOS swizzle pattern reused; UniXNU has no such handling) — **on device 2026-12-21 the Apple logo cleared, the lock screen was passed and a spinner spins on a black screen (owner photo + report).** Frame commit works. The v65 log then proved the spinner was a SpringBoard crash loop (swap 6949, surfaces 6844, vsyncDelivered 17180, 14 windows; `flashlight_check`'s `[[AVFlashlight alloc] init]` threw NSGenericException with no `/dev/hakios-torch`). v66 (gate66 AVFlashlight swizzle + `sb_flashlight=0`) REGRESSED on device: blinking Apple logo, swap 50, 16 signal-10 crashes in the first CoverSheet date-label font — gate66 was not needed, `sb_flashlight=0` alone stopped the flashlight exception. v67 (gate66 removed, only `sb_flashlight=0`) still blinked: SpringBoard restarted 55 times, swap 167, main queue/runloop 0 ticks; first crash symbolicated to `+[SBTestRecipeRegistrar registerAllTestRecipes]`, later lives died silently at ~1 s. v68 (gate68: test-recipe/kill-restart/font paths refused, signal/atexit/stack diagnostics) and v69 (gate69: 100 ms sampler, fatal-signal handlers, terminate paths refused) still blinked (49 and 58 restarts, swap 149/176); v69 proved each later life dies silently at ~1.0 s with no crash/SIGKILL/atexit/signal log — a clean `_exit()`-type death that already existed in v65, and our sampler/mask defects slowed launch. v70 interposed `_exit`/`exit` in SpringBoard (log + refuse) — **on device the lock screen was steady (photo Sun 20 Dec 10:37, "Swipe up to open"), then the spinner returned: swap 6964, surfaces 6856, vsyncDelivered 17111, backboardd pid 37 stable, so frame commit and lock-screen presentation are proven.** But SpringBoard still exec'd 52 times with gate70 REFUSED 0 times: the first life died at 20 s on the AVFlashlight exception despite `sb_flashlight=0`, and later lives died silently at ~1.2 s on the ~5.2 s relaunch cycle with no crash/atexit/signal/SIGKILL log — most likely an external SIGTERM-like kill or syscall-level exit, sender unknown. v71 (gate71 bundle) and v72 (v70 config restored + minimal gate72) both blinked on device (swap 149/155, lock screen never came); v73 (v70 image + reference `sb_delay=5`, bootargs 11 bytes longer) showed no logo at all — kernel panic, launchd could not map the dyld cache (errno 12); v74 (bootargs back to the proven 337 bytes) brought back lock screen -> spinner repeats (swap 7971, touch dead, unlock answer 0, the 4 lock-screen lives all dying at 20 s on the AVFlashlight exception despite `sb_flashlight=0`). v75 (AVFlashlight `-init` no-throw swizzle) stuck at the logo (swap 2). Comparing every version then proved the pattern: every AVFlashlight-swizzle version regressed (v66 swap 50, v71 149, v72 155, v75 2) while swizzle-free versions reached the lock screen (v70 6964, v74 7971), and symbolication proved the 20 s exception comes from `SBUIFlashlightController`'s own async `[[AVFlashlight alloc] init]`, triggered by `flashlight_check`'s `sharedInstance` call. v76 therefore kept the v70 config with no swizzle and a single-instruction no-op of `flashlight_check`; its first run blinked (swap 146), and analysis proved that ret innocent (the patched code never ran — main queue never serviced) and the blink a per-boot state: lock boots pass `registerAllTestRecipes` in nearly every SpringBoard life, blink boots die between the CoverSheet date label and registerAll in every life. The v76 **full** package (same config, complete folder incl. system chunks, hash-verified) then gave a **steady lock screen on device: no spinner, clock updating, "Swipe up to open" glowing, flashlight exception 0, SpringBoard 1 life — but touch/swipe dead** (owner photo + report + log). Touch bring-up followed: v77 added a Synaptics S3910 TCM SPI driver in the kernel (board had no touch feature, kernel had no driver) — logo then black screen, controller silent (supply FAIL, pins at GPIO function 0); v78 deferred bring-up 45 s, set GENI pin function 1 + bitbang fallback and supply enumeration — logo blink, proven not touch-caused (first lives died before bring-up started), controller still silent; elimination then proved blink-boot SpringBoard exits itself via the clean exit syscall (no external kill/crash/SIGKILL log anywhere), so v79 refuses/parks the SpringBoard exit syscall in the kernel and dumps every regulator rail name — **on device the lock screen was steady again (SpringBoard 1 life, gate79 never fired, so the park is still unproven on a blink boot), touch still dead**, and the rail dump proved the 1.8 V rail is named `L4B_E0`, not `ldob4`. v80 votes the proven `L4B_E0` rail — **on device (owner report + photo) the lock screen is steady, no spinner, but touch/swipe still does not work and nothing appears after the lock screen. Home Screen has not been reached and touch is not proven** (AVDD switching was still unproven then.) **Update 2026-12-22: v87 set the TLMM eGPIO enable bit12 (controller answered), v88 touch worked with scrambled coordinates, v89/v90 fixed the report config/verify, and owner video proves unlock to the Home Screen with working touch (Settings/General, Phone, Safari open).**
> On real hardware, UEFI runs, DXE drivers dispatch, the HackiOS
> loader starts and **USB enumeration works**: probe v33 reached
> cyan 3 (host connected) and yellow 10 (connected event), with
> `xnuloader` fastboot on the PC from t+35s (photo + probe-log
> evidence). Probe v34 staged a kernel-only payload to xnuloader
> and ran `oem run` (`cpus=1`): the Darwin kernel entered, then
> early-panicked ("Invalid kernel stack pointer"); no userspace.
> Probe v35 (`cpus=8 bootcpu=7`) regressed diagnostically: core 7
> never started ("PSCI error 2") because the board config's
> core-shift mapping computes an invalid MPIDR for the prime
> cores (DTB cpu@10000/10100). Probe v36 (`cpus=6 bootcpu=5`)
> failed the same way — core 5 also never started (PSCI
> error 2), so secondary-core PSCI start fails generally.
> Probe v37 (`cpus=6 bootcpu=0`) entered the kernel on
> core 0, then hit the same early panic as v34. The fault
> is the kernel's PL011 UART init at phys 0x09000000 — the
> **qemu-virt** profile's UART: the loader matches the GOP
> framebuffer base against the board fb-base (infiniti
> 0xfc800000), apparently got no match, and fell back to
> qemu-virt (wrong GIC/UART/io window). Probe v38's
> loader log proved why: **no display line at all** — the
> GOP protocol itself is missing when the loader starts
> (APRIORI launch before BDS connects controllers), not a
> framebuffer-base mismatch. Probe **v39** rebuilt the
> loader to use the proven splash framebuffer
> (0xfc800000, 1272x2772) and select the infiniti profile
> when no GOP is found — **proven on device**: kernel
> entered, PL011 panic gone, scheduler/IOKit reached,
> cpu 1 online, then panic `[recount_track_cpu_kind]`
> because `cpus=6` takes only the small cores. Probe
> **v40** rebuilt the loader with explicit prime-core
> MPIDRs (0x10000/0x10100) and booted `cpus=8 bootcpu=7` —
> **proven**: prime core started, recount panic cleared,
> all processors running, then panic `Failed to mount root
> device` (no ramdisk staged). Probe **v41** staged a
> resident dsuboot ramdisk (root md0) plus a hakios ramdisk
> (md1): root mounted and `bsd_init` finished, but
> stage0dsu could not mount `/dev/ufs_dsu` (no system
> volume), launchd exited and the kernel halted. Probe
> **v42** staged the full system image resident in
> 9 chunks (root md0) plus hakios-small (md1) — **proven**:
> Apple logo on screen (photo), init/launchd/backboardd/
> SpringBoard ran, backboardd created 828x1792 surfaces,
> but no swap/present/flip/vsync lines and passd
> crash-looped; the logo stayed. Its auto-reboot command
> was ACKed by xnuloader yet the phone stayed on the
> logo, so auto reboot was cancelled by the owner.
> Probe **v43** added the peridot fix11 display/diagnostic
> bootargs; on device the Apple logo returned dimmer
> (soft backlight, auto brightness settled at 0.5),
> swaplog armed but no swap/present calls followed and
> the layers dump never fired. Probe **v44** added
> `ca_vbl=1` (CA frame clock) as a small hash-verified
> patch; on device the bright Apple logo returned and
> capture finished 20/20, ca_vbl took effect, but still
> no swap/present calls and no Home Screen. Probe **v45**
> combined `ca_vbl=1` with the soft-backlight args; on
> device the dim logo stayed and SpringBoard fell into a
> SIGBUS crash loop (16 crashes, signal 10 x176 — absent
> in v42-v44), a regression. Probe **v46** is a small
> hash-verified patch that drops the soft-backlight args
> (back to the bright v44 set) and replaces hakios-small
> with the 489-job fix10 image (peridot-proven stable
> SpringBoard; swaplog/bigstack kept, sb_layers diagnostic
> not in this image), log capture 5 minutes, no auto
> reboot; on device the crash loop cleared (zero
> signal 10) and the logo stayed. Full history is in
> [`STATUS.md`](STATUS.md). Nothing in this repository is a
> finished iOS installer. The Home Screen has been reached on
> video (2026-12-22), but expect an experimental research boot,
> not a usable daily phone.

![Status](https://img.shields.io/badge/status-experimental-orange)
![iOS boot](https://img.shields.io/badge/iOS%20boot-Home%20Screen%20v110%20FPS%2061-green)
![RAM only](https://img.shields.io/badge/RAM--only-no%20flash-blue)
![Device](https://img.shields.io/badge/device-OnePlus%2015%20PLK110-green)

**Order of work:** (1) iOS boot → (2) boot menu → (3) easy
installer for other OnePlus 15 owners.


## Device compatibility

| Item | Value |
|---|---|
| Device | OnePlus 15, hardware **PLK110** (China), software CPH2747 global convert also used for testing |
| Codename | `infiniti`, device `OP611FL1`, fastboot product `canoe` |
| SoC | Snapdragon 8 Elite Gen 5, **SM8850 (canoe)**, soc_id 660 |
| Display | BOE AD296 panel, 1272×2772 |
| Touch | Synaptics S3910 (SPI) |
| GPU | Adreno 840 |
| Bootloader | **Must be unlocked** |
| Host PC | Windows with `C:\platform-tools\fastboot.exe` (or fastboot in PATH) for current probe packages |

Other models/variants are **not** supported. The launcher script
checks fastboot product and unlocked state first and sends nothing
if they do not match.

## What works so far (proven on hardware)

Evidence rule: progress is claimed only from build logs, device
logs, photos or video. Full history with probe-by-probe evidence is
in [`STATUS.md`](STATUS.md); summary in
[`CHANGELOG.md`](CHANGELOG.md).

- ✅ Firmware/board identification: SM8850/canoe, `infiniti`,
  panel/touch/GPU/GIC layout verified from the device's own extract.
- ✅ UEFI build: Project-Aloha `oneplus-plk110` target
  (SM8850/KaanapaliPkg, RELEASE, NoSb) builds; boot image header v3.
- ✅ BootShim → UEFI FD entry → PrePi → early DXE on the phone
  (probe v9–v10, stripe markers + logs).
- ✅ DXE dispatch progress checkpoint-by-checkpoint (v11–v18):
  core/GIC/timer, SPMI/PMIC, storage/variable groups pass after
  skipping drivers that hang in this RAM-boot context
  (ClockDxe, UFSDxe, OplusStorageDxe, DDRInfo, Ocdt, OplusS4Reset).
- ✅ HackiOS `loader.efi` embedded in the UEFI firmware volume and
  launched synchronously from DXE (v20–v21).
- ✅ Loader entry, GOP/platform detection and watchdog stage
  reached on device (v21: green band + 3, loader stage 3).
- ✅ Payload parse and USB start reached on device (v22: loader
  stage 6 after the 64 MB XNU Payload reservation fix).
- ✅ **USB enumeration on the PC** (v33): cyan 3 (host connected),
  yellow 10 (connected event), `xnuloader` fastboot from t+35s.
  The fix was installing the stub Clock protocol at KingMark6 and
  dispatching UsbConfigDxe right after it, so the USB config
  chain could dispatch.
- ✅ Kernel payload staging and `oem run` (v34): payload staged to
  xnuloader, Darwin kernel entered, then early panic
  ("Invalid kernel stack pointer", `cpus=1`); no userspace.
- ✅ Kernel entry on the already-running core 0 (v37,
  `cpus=6 bootcpu=0`), after v35/v36 showed secondary-core
  PSCI start failing ("PSCI error 2" on cores 7 and 5).
  Early panic remains — root cause identified as the
  loader's qemu-virt profile fallback (PL011 UART init at
  0x09000000) because no GOP protocol exists at loader
  start (v38 loader log: no display line). v39 splash-
  framebuffer fix proven: platform infiniti, kernel
  scheduler/IOKit, cpu 1 online, then
  recount_track_cpu_kind panic (only small cores).
- ✅ Prime-core boot (v40): explicit MPIDRs, `cpus=8
  bootcpu=7`, all processors running, recount panic
  cleared; then `Failed to mount root device`.
- ✅ Root mount (v41): resident ramdisk root md0 mounted,
  `bsd_init` done, launchd load attempted; stage0dsu
  then failed to mount `/dev/ufs_dsu` (no system
  volume) and the kernel halted.
- ✅ **Apple logo + userspace (v42)**: full system image
  resident (9 chunks, md0) + hakios-small (md1);
  init/launchd/backboardd/SpringBoard ran (log),
  backboardd created 828x1792 surfaces, Apple logo on
  screen (photo). No frame present lines yet.
- ✅ **Past the Apple logo (v65, 2026-12-21)**: logo cleared,
  lock screen passed, spinner shown (owner photo + report) after
  answering MCProfileConnection locally in SpringBoard; frame
  commit works (log: swap 6949, surfaces 6844,
  vsyncDelivered 17180, 14 windows). Home Screen not proven.
- ✅ **Steady lock screen (v70, 2026-12-21)**: lock screen steady
  (photo Sun 20 Dec 10:37, "Swipe up to open"), then spinner
  again. Log: swap 6964, surfaces 6856, vsyncDelivered 17111,
  backboardd pid 37 stable — frame commit and lock-screen
  presentation proven. SpringBoard still restarted (52 execs).
- ✅ **Steady lock screen, no spinner (v76-full, v79, v80,
  2026-12-21)**: lock screen steady with the clock updating and
  "Swipe up to open" glowing, flashlight exception gone
  (single-instruction `flashlight_check` no-op, no AVFlashlight
  swizzle), SpringBoard 1 life in the v76-full/v79 logs.
  Touch/swipe did not work yet at that stage (superseded by
  v88–v90 below).
- ✅ **Touch input working (v88, 2026-12-21)**: Synaptics S3910
  identified (`S3910VA0A0`) after setting the TLMM eGPIO enable
  bit12; touch reports reached SpringBoard (reports 2428,
  posted 1056) and swipes opened search/keyboard and Control
  Center on video, but coordinates were scrambled (wrong report
  layout).
- ✅ **Home Screen reached (v90, video 2026-12-22)**: v89
  installed a known touch-report config; v90 fixed the
  read-back verify (first 17 bytes; stale 128-byte tail
  ignored) so reports decode with correct coordinates
  (log: verify config OK, reports 1705, undecodable 0,
  posted 1200, steady lock screen, swapsShown 14860).
  Owner video then shows unlock to the **Home Screen** with
  working touch — Settings/General, Phone and Safari open.
  RAM-only; nothing flashed or wiped.
- ✅ **v110 (2026-12-22, owner report + log):** FPS overlay
  reached **61/61**, lock/Home Screen, About page and Control
  Center open, some widgets loaded with blur, the ring button
  in Notification Center no longer brings up the spinner,
  action-button single press goes directly Home, and the
  power menu opens with Power+Volume Up and Power+Volume Down.
  Volume panel still does not appear on Volume Up/Down alone,
  Bluetooth Settings does not open (Settings hangs; closing
  from Recents recovers), there is no Camera app, and
  **Bluetooth, Wi-Fi and sound are still broken**.

## What is still missing

- ❌ Daily-driver completeness: Home Screen + touch are proven
  (v90, video 2026-12-22), but full GPU/UI acceleration, Bluetooth, Wi-Fi, sound,
  sensors, camera, cellular and physical buttons are not
  proven, and some boots still hit the per-boot SpringBoard
  crash race (logo blink/stuck, e.g. v85/v86/v89 runs).
- ❌ iPhone 18 Pro Max (`iPhone19,7`) identity — no DeviceTree/IPSW
  identity for it is available here, so no fake identity is used.
  Current known profile work is based on `iPhone12,1`.
- ❌ Full GPU/UI acceleration (Adreno 840 compositing/blur only so far), Bluetooth, Wi-Fi, sound, sensors, camera and other iOS drivers (touch is proven, v88–v90).
- ❌ Boot menu (Android / iOS / Fastboot / Recovery) — planned
  after iOS boots; if it ever needs flashing, that will be a
  separate, explicitly approved step.
- ❌ One-click public installer — planned after boot works, so
  other OnePlus 15 owners can use it easily.

## Safety: RAM-only, no flash

- Every probe uses `fastboot boot` (RAM only). **No partition is
  flashed, wiped or repartitioned.** Android and user data are not
  touched by these packages.
- **Return to Android:** hold **Power** to force-restart. The RAM
  image is gone after reboot.
- If a probe fails or hangs, do **not** rerun it before saving the
  screen photo/video and `probe-log.txt` — that evidence is how the
  next fix is found.
- Private boot-test packages contain device firmware and are
  **never published**. Only scripts/docs/source in this repo are
  public.

## Easy use (current probe flow)

There is no public release yet. When a probe package is shared with
a tester, the flow is:

1. Extract the package zip into a **fresh folder** — never mix files
   from an older folder (old scripts/bootargs invalidate runs).
   Exception: a small hash-verified patch (current proven: v110) is applied
   into the v76-full folder exactly as its
   instructions say; the apply step hash-verifies every existing
   file and refuses on any mismatch.
2. Put the phone in fastboot mode and connect USB.
3. Run `1-probe.cmd`. It verifies SHA256 hashes, checks product
   (`canoe`) and bootloader unlocked state, and only then RAM-boots.
   If anything mismatches, it stops and sends nothing.
4. Keep USB connected for the whole run (system upload +
   5 minutes of log capture), record the screen
   (photo/video), and send `probe-log.txt`, `loader-log.txt`
   and `log.txt` with the result. The script does not
   auto-reboot at the end.
5. Stuck screen (including a stuck Apple logo)? Hold Power
   to force-restart back to Android. Nothing was flashed,
   so Android and your data are untouched.
6. Warnings: unlocked bootloader required; do not mix old
   folders; do not rerun a failed probe before saving the
   logs/photo; charge the phone first; private packages
   (with firmware/system image) are never published.

The future public installer will keep this shape: compatibility
check first, one click, clear warnings, and an obvious way back to
Android.

## Full method — starting from zero (no files yet)

This is the complete method for a newcomer who has **none** of the
files. Read this first: this repository contains only code, scripts
and docs. It does **not** contain the iOS system image, the kernel,
the HackiOS loader binary, the UEFI boot image or any firmware —
those are proprietary/private and are never published here. You must
build or lawfully obtain every binary yourself, from your own device
or from the upstream projects. Nothing below is a download link for
proprietary files.

**Current state (v110 proven on device, 2026-12-22):** iOS 27.2 boots
RAM-only to a steady lock screen, touch/swipe works with correct
coordinates, and the **Home Screen has been reached** (owner video
2026-12-22: unlock, Settings/General, Phone and Safari open).
Expect an experimental research boot, not a usable daily phone:
Bluetooth/Wi-Fi/sound are still broken, full GPU/UI acceleration is not proven and some
boots still hit the per-boot crash race (logo blink/stuck).

### Step 0 — What you need

- OnePlus 15, hardware **PLK110**, codename `infiniti`, SoC
  SM8850/canoe, fastboot product `canoe`. Other models are not
  supported.
- **Unlocked bootloader** (the script refuses otherwise).
- Windows PC with `C:\platform-tools\fastboot.exe` (or fastboot in
  PATH), USB cable, charged phone.
- A Linux build machine/VM for the UEFI and loader builds.
- Your own lawful sources for every binary in Step 2. If you cannot
  obtain/build one, stop there — do not use random prebuilt packages
  from strangers.

### Step 1 — Clone this repository

```sh
git clone https://github.com/waliur29/infiniti-darwin.git
cd infiniti-darwin
```

You now have: `README.md`, `STATUS.md` (evidence log),
`CHANGELOG.md`, `REFS.md`, `probe-v110/` (launcher script +
bootargs), `uefi/KingMarkDxe/` (our DXE checkpoint/loader-launch
source), `infiniti-ramboot-probe/board/` (board DTS),
`windows-extract/` (firmware extract scripts for your own device).

### Step 2 — Obtain or build every binary yourself

Create one fresh working folder (never mix files from older probe
folders) and place the files exactly as in this table. The launcher
hash-verifies every file listed in `SHA256SUMS.txt` and stops on any
mismatch, so after assembling the folder you must regenerate
`SHA256SUMS.txt` for **your** files (see Step 3).

| File in folder | What it is | How you get it |
|---|---|---|
| `1-probe.cmd`, `probe.ps1` | Launcher | Copy from `probe-v110/` in this repo |
| `bootargs.txt` | Kernel command line (Step 4) | Copy from `probe-v110/`, keep it byte-identical |
| `board/board.dts`, `board/soc.dtsi`, `board/README.md` | Board config | Copy from `infiniti-ramboot-probe/board/` |
| `probe-loader.img` | UEFI boot image (header v3) with the HackiOS loader embedded | Build it yourself (Step 2a) |
| `loader.efi` | HackiOS loader built for the `infiniti` board | Build from HackiOS upstream with this repo's board files (Step 2b) |
| `kernel` | Darwin/XNU kernel with the infiniti board support | Build from the HackiOS kernel source; not redistributed here |
| `hakios-small.apfs` | Small HackiOS ramdisk (md1, mounted at `/hakios`) | Build/produce with the HackiOS tooling; not redistributed here |
| `system-0.chunk` … `system-8.chunk` | iOS system image split into 9 resident chunks (root md0) | **Optional / bring your own** (Step 2c) |
| `SHA256SUMS.txt` | Hash list the launcher verifies | Generate it yourself (Step 3) |

#### Step 2a — Build the UEFI image (`probe-loader.img`)

Upstream: Project-Aloha `mu_aloha_platforms`, target
`oneplus-plk110` (SM8850/KaanapaliPkg, RELEASE, NoSb), submodules
pinned by that tree. Apply this repo's changes on top: KingMark/
KingSub checkpoint drivers in the APRIORI list, dispatch of the
hanging drivers skipped (ClockDxe, UFSDxe, OplusStorageDxe,
DDRInfo, Ocdt, OplusS4Reset — see "What works so far"), the stub
Clock protocol installed at KingMark6 with UsbConfigDxe dispatched
right after it, the 64 MB XNU Payload memory reservation at
0xF0000000, and your `loader.efi` embedded as a FREEFORM RAW
section. Build:

```sh
# in a mu_aloha_platforms checkout with submodules initialized
PATH=<venv>/bin:/usr/lib/llvm-23/bin:$PATH \
CLANG_BIN=/usr/lib/llvm-23/bin/ \
<venv>/bin/python build_uefi.py -d oneplus-plk110
# output: Build/KaanapaliPkg/oneplus-plk110.img (boot header v3)
```

Rename the output to `probe-loader.img`. Exact driver-by-driver
history is in `STATUS.md` (probes v2–v33).

#### Step 2b — Build the loader, kernel and ramdisk

Use the HackiOS upstream source with this repo's board files
(`board.dts`/`soc.dtsi`: panel AD296 1272×2772, framebuffer
0xFC800000, GIC distributor 0x17000000 / redistributor 0x17080000,
touch Synaptics S3910, explicit core MPIDRs
`0x0 0x100 0x200 0x300 0x400 0x500 0x10000 0x10100`, and
`loader { fb-base = <0xfc800000>; }` so the loader selects the
`infiniti` profile even when no GOP protocol exists). The kernel
must include the infiniti board support used here (display/vsync
path, `flashlight_check` no-op, Synaptics touch bring-up — see
`STATUS.md` v42–v80). UniXNU is reference only, not the main path.

#### Step 2c — System image chunks (optional, bring your own)

The 9 `system-*.chunk` files are the iOS 27.2 system image split
into resident chunks; the launcher stages them via xnuloader
(`oem ramdisk` + `append`) so they become root `md0`
(4,639,444,992 bytes total in the current build; the script checks
the chunk count and total size). **They are optional in this repo
because they are proprietary and are never published here.** You
must produce them yourself from a lawful source you are entitled to
use. Without them you can still verify the early stages (UEFI
stripes, loader stages, xnuloader USB enumeration, kernel entry),
but root mount will fail and you will **not** reach the lock
screen or Home Screen. Do not ask for or redistribute these files.

### Step 3 — Assemble and hash the folder

Final folder layout (one folder, nothing from older probes):

```text
infiniti-ramboot-probe-v110/
  1-probe.cmd
  probe.ps1
  bootargs.txt
  SHA256SUMS.txt
  probe-loader.img
  loader.efi
  kernel
  hakios-small.apfs
  system-0.chunk ... system-8.chunk   (optional, see Step 2c)
  board/
    board.dts
    soc.dtsi
    README.md
```

Generate `SHA256SUMS.txt` over every file above (one
`<sha256>  <relative/path>` line per file, forward slashes for
`board/...`). On Windows PowerShell, from inside the folder:

```powershell
Get-ChildItem -Recurse -File | Where-Object Name -ne 'SHA256SUMS.txt' |
  ForEach-Object {
    $rel = $_.FullName.Substring((Get-Location).Path.Length + 1) -replace '\\','/'
    "{0}  {1}" -f (Get-FileHash $_.FullName -Algorithm SHA256).Hash.ToLower(), $rel
  } | Set-Content SHA256SUMS.txt -Encoding UTF8
```

### Step 4 — Bootargs (keep byte-identical)

`bootargs.txt` is exactly 337 bytes (one line, no trailing changes):

```text
cpus=8 bootcpu=7 launchd_unsecure_cache=1 ca_vbl=1 metal=0 gpu=0 gl=0 caenv=CA_DISABLE_BACKDROP_CACHE=1 caenv=CA_DISABLE_FILTER_MERGING=1 caenv=CA_LOG_TRIPLE_BUFFERING=1 swaplog=1 waitstack=1 waitstack=sb bigstack=1 fb_scan=1 display_clocks=1 caenv=CA_ALWAYS_RENDER=1 backlight=2 bl_backend=soft bl_level=1000 sb_flashlight=0 sb_delay=5
```

Do not lengthen it casually: an 11-byte-longer bootargs (v73)
panicked before the logo (dyld cache map failure), and the proven
337-byte form is what v74/v76-full/v79/v80/v87/v88 ran. The launcher appends
`epoch=<unix time + 30>` itself; do not add it by hand.

### Step 5 — Run the probe (RAM-only)

1. Charge the phone. Put it in fastboot mode (Power + Volume Down),
   connect USB, keep it connected for the whole run.
2. Run `1-probe.cmd`. In order, the script: verifies every SHA-256
   in `SHA256SUMS.txt`; checks `getvar product` is `canoe` and
   `getvar unlocked` is `yes` (stops and sends nothing otherwise);
   `fastboot boot probe-loader.img` (**RAM only — nothing is
   flashed, wiped or repartitioned**); waits up to 120 s for the
   `xnuloader` fastboot device on USB (proven at t+35 s); reads the
   loader log and **stops before running the kernel unless the
   loader platform is `infiniti`**; stages the 9 system chunks
   resident (root md0); builds the kernel payload
   (kernel + `hakios-small.apfs` ramdisk + cmdline + usb=1, limit
   63 MB) and stages it; runs `oem run`; then captures `log.txt`
   every 15 s, 20 times (5 minutes). There is **no auto reboot**.
3. Watch/photograph the screen. Expected current result: Apple logo,
   then a steady lock screen (date/time, "Swipe up to open", clock
   updating, no spinner). After ~1 minute try touch/swipe — it does
   not work yet; that is the known open gate, not your mistake.
4. Wait for `20/20 captures complete` before unplugging or closing
   the window.
5. Stuck anywhere? Hold **Power** to force-restart back to Android.
   The RAM image is gone after reboot; Android and your data are
   untouched. Do **not** rerun a failed probe before saving the
   logs and a screen photo/video.

### Step 6 — Read the logs

Three files appear in the folder:

- `probe-log.txt` — launcher log. Healthy lines, in order:
  `hash OK`, `getvar product: ... canoe`, `getvar unlocked: ...
  yes`, `Booting OKAY`, `xnuloader is up`,
  `loader platform: infiniti`, `system image: 9 chunks, ...`,
  `oem run` OKAY, then `log capture 1/20` … `20/20 captures
  complete`. Any `STOP:` line says exactly where it stopped and
  whether anything was sent to the phone.
- `loader-log.txt` — HackiOS loader log. Healthy: a display line
  (`display 1272 x 2772 at fc800000`, possibly preceded by
  `display: no GOP; using splash framebuffer`) and
  `platform infiniti`. `platform qemu-virt` means the board profile
  was not selected — the kernel would panic in PL011 UART init
  (v34/v37); the script stops before `oem run` in that case.
- `log.txt` — kernel/userspace log, refreshed every 15 s. Healthy
  milestones: kernel entry on the prime core, all processors
  running, root mount (md0), `bsd_init`, launchd/backboardd/
  SpringBoard running, frame commit (swap counter in the
  thousands), steady lock screen, flashlight exception absent.
  Known open items to look for: touch controller answers
  (Synaptics S3910 supply/pins/AVDD), unlock answer, Home Screen —
  none proven yet.

Screen colour-stripe markers for the early stages are decoded in
the next section. Claim progress only from these logs plus
photo/video evidence, and mark anything unproven as unknown —
that is this project's evidence rule (see `CONTRIBUTING.md`).

## Screen markers (how to read a probe)

Colour stripes accumulate as boot stages pass. The two marker rows
that matter most in recent probes:

**Bottom band (loader launch):**

| Marker | Meaning |
|---|---|
| cyan + 1 white block | Searching firmware volume for loader |
| yellow + 2 | Loader found / LoadImage |
| green + 3 | StartImage — loader entered |
| magenta + 4 | Loader returned after green + 3 |
| magenta + 5 | Loader not found in firmware volume |
| magenta + 6 | LoadImage failed: EFI_SECURITY_VIOLATION |
| magenta + 7 | LoadImage failed: EFI_ACCESS_DENIED |
| magenta + 8 | LoadImage failed: other error |

**Middle diagnostic rows (v32, black strips in the stripes):**
blue blocks = EFI_USBFN_IO handle count, yellow blocks = Qcom USB
device protocol handle count, white 1/0 = Qcom USB config
protocol present, green 1/0 = Clock protocol present (cap 16).
**Orange blocks (v33+):** sub-checkpoints between KingMark5 and
KingMark6 (1 SPI/HSUart/PmicGlink, 2 UsbPwrCtrl/OplusSecurity/
UsbfnDwc3, 3 AcpiTable/Buttons/Display/SimpleFb done).

**Top white blocks (inside the loader):**

| Blocks | Stage |
|---|---|
| 1 | Loader entry |
| 2 | GOP / platform detected |
| 3 | Watchdog armed |
| 4 | Payload parsed |
| 5 | USB start attempted |
| 6 | USB started (xnuloader fastboot should appear on PC) |
| 7 | USB unavailable, loader holding |
| 8 | Kernel payload launch |
| red top row | Exception / fault |

## Repository layout

```text
README.md            This file
STATUS.md            Evidence-based progress log (proven vs unknown)
CHANGELOG.md         Probe-by-probe summary
CONTRIBUTING.md      Contribution + evidence rules
REFS.md              Hardware / reference notes
.github/             Issue & PR templates, CI checks
probe-v110/           Current probe launcher script + bootargs
                     (scripts only; older probe folders are removed
                     at every update — history is in STATUS/CHANGELOG)
drivers/             Our driver source (touch/synaptics.c) + index
configs/             board.dts, soc.dtsi, bootargs.txt (337 bytes)
patches/             Our changes to upstream trees, as patches only:
                     kernel/, loader/, libhakios/
scripts/libhakios/   Dev scripts for the libhakios images
docs/drivers.md      Per-driver gates, evidence and unknowns
board.toml           Board definition (hardware vs software identity)
uefi/KingMarkDxe/    Our DXE checkpoint / loader-launch driver source
infiniti-ramboot-probe/board/   Board DTS files (same as configs/)
windows-extract/     Firmware extract scripts (run on your own device)
```

Private packages, firmware extracts, binaries and logs are kept out
of this repository on purpose (see below).

## Build (UEFI probe image)

Upstream: Project-Aloha `mu_aloha_platforms`, target
`oneplus-plk110` (SM8850/KaanapaliPkg, RELEASE, NoSb), submodules
pinned by that tree. Our changes on top: KingMark/KingSub checkpoint
drivers in the APRIORI list, dispatch of the hanging drivers listed
above skipped, HackiOS `loader.efi` embedded as a FREEFORM RAW
section (the binary itself is not in this repo), 64 MB XNU Payload
memory reservation.

```sh
# in a mu_aloha_platforms checkout with submodules initialized
PATH=<venv>/bin:/usr/lib/llvm-23/bin:$PATH \
CLANG_BIN=/usr/lib/llvm-23/bin/ \
<venv>/bin/python build_uefi.py -d oneplus-plk110
# output: Build/KaanapaliPkg/oneplus-plk110.img (boot header v3)
```

Board/device config is kept separate (`board/`, `uefi/`) so other
variants can be added without touching the launcher. Device-shipped
code does not use Python; Python is only for small dev/build scripts.

## Fork, update and develop

Forking is welcome — if this succeeds, the goal is that anyone can
use it easily **and** fork it to update/develop it themselves.

```sh
git remote add upstream https://github.com/waliur29/infiniti-darwin.git
git fetch upstream
git merge upstream/main   # or: git rebase upstream/main
```

- Keep device/board config separate from generic launcher code.
- Claim progress only from build logs, device logs, photos or
  video; mark unproven behaviour as unknown.
- Update `STATUS.md` and `CHANGELOG.md` with every probe result.
- Clean up the repository at **every** update: remove duplicate,
  stale or superseded files (old probe doc folders, temporary or
  unused files, build artifacts) in the same push, keeping only
  the current probe docs, needed source, build scripts, CI,
  templates and board config. Never delete needed source/docs on
  suspicion, and keep README/STATUS links working.
- Never commit firmware, IPSW/system images, private packages,
  binaries, tokens, credentials, personal files or probe logs.
- See [`CONTRIBUTING.md`](CONTRIBUTING.md) for the full rules.

## Troubleshooting

| Symptom | Likely meaning / next step |
|---|---|
| Script stops before sending | Compatibility check failed (wrong product or locked bootloader) or hash mismatch — fix that first; nothing was sent to the phone |
| Black screen, no stripes | BootShim/UEFI did not paint; save `probe-log.txt`, force-restart with Power, do not rerun blindly |
| Stripes stop, white blocks stop increasing | Boot hung at that checkpoint — count the blocks, photograph the screen, send log + photo |
| Green band + 3, top blocks = 3 | Loader reached watchdog; payload parse not confirmed (this was v21) |
| Red line through stage row | Loader exception/fault (v23 marker; stage blocks stay visible) |
| Cyan blocks below stage row | USB sub-stages: 1 loop, 2 handle_event, 3 connected, 4 command |
| PC shows `xnuloader` fastboot after stage 6 | USB enumeration works (proven v33) — payload staging is next |
| Phone stuck on stripes | Hold Power to force-restart; Android returns, nothing was flashed |
| Stuck Apple logo (v42–v64) | Userspace/SpringBoard ran but no frame was presented; send logs + photo, force-restart with Power |
| Blinking Apple logo (v66–v69) | SpringBoard restart loop clearing/recreating surfaces; send logs + video, force-restart with Power |
| Steady lock screen, then spinner (v70) | Frame commit + lock-screen presentation proven; SpringBoard still restarting, Home Screen/touch not proven — let log capture finish, send logs + photo |
| Steady lock screen, no spinner, touch dead (v76-full/v79/v80/v87) | Flashlight exception cured; touch bring-up incomplete in those versions — use v110, wait ~1 minute after boot for touch, swipe up to unlock; send logs + photo/video |
| Home Screen reached, apps open (v110) | Proven 2026-12-22 on video; Bluetooth/Wi-Fi/sound still broken; full GPU unproven — send logs + video of what works/fails |

## What is NOT in this repository

No personal firmware, no IPSW/system image, no private boot-test
packages, no loader/FD/boot binaries, no tokens or credentials, no
probe logs, no personal files. Proprietary files needed for a full
build must come from your own device or another lawful source, or be
extracted/built by script (see `windows-extract/`; extract output
stays private). A future public release will follow the same rule:
code and scripts public, proprietary files supplied by each user
from their own device.

## Credits / upstream

- **Project-Aloha** (`mu_aloha_platforms`) — UEFI platform base,
  `oneplus-plk110` target. Its components keep their own
  licenses/attribution; see upstream `LICENSE`.
- **HackiOS** — loader/kernel path used after UEFI. Separate
  upstream project; its binary is not redistributed here.
- **UniXNU** (incl. the fairlady/SM8850 reference) — reference only;
  not the main path and not proven on this hardware.

## License

Upstream components keep their own licenses (above). The license
for this repository's own code/docs is **still pending the owner's
decision** — until then, all rights are reserved by the owner.
Forking on GitHub for personal development is welcome; please do not
redistribute private packages or proprietary files.

## Repository description & topics (for GitHub settings)

- Description: `Experimental RAM-only iOS boot port for OnePlus 15 (PLK110, SM8850/canoe) via UEFI + HackiOS loader — no flash, no wipe. Home Screen v110 FPS 61/61, ring spinner fixed, About/Control Center open; Bluetooth/Wi-Fi/sound still broken.`
- Topics: `oneplus-15`, `ios`, `ram-boot`, `uefi`, `hackios`,
  `xnu`, `snapdragon`, `sm8850`, `canoe`, `infiniti`, `fastboot`,
  `experimental`
