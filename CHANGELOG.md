# Changelog

## v160 — Spotlight Metal proven, stable baseline (2026-12-26)

- v160 on device (owner video + log): Home stable, icons
  coloured, FPS ~61, Search/Spotlight blur with Siri
  Suggestions and keyboard, Control Center, Settings opens
  with no spinner, widgets white, Shortcuts widget shows
  "No Shortcuts", Settings scroll ghosting remains.
- Log capture 20/20, swapsShown 15306, layers 0x1,
  refreshHz 60, panelHz 120, freeMB 158. Spotlight process
  shows metal_m2v default-on with an Adreno 840 Metal device;
  no Spotlight or SpringBoard crash. **Spotlight GPU proven.**
- Change from v159: lsd trim reverted only (freezing lsd
  deadlocked SpringBoard at the logo, swapsShown 2);
  Spotlight Metal unhide and census 90 kept, SpringBoard
  still hidden, widgets frozen, refresh 60.
- Still broken/unproven: widgets white, SpringBoard Metal
  (full GPU), Bluetooth page, Wi-Fi, sound/volume panel,
  camera, 120 Hz presentation (publish proven at v156,
  presentation capped ~60 fps), 165 Hz. Per-boot variance
  remains the main gate. RAM-only; no flash/wipe. No
  firmware, metallib, private package, binary or log is
  published in this repository.

## v111–v159 — GPU clients, widget gate, variance (2026-12-22–25)

- v111–v121: Bluetooth bring-up attempts (GENI SE18 UART,
  bring-your-own firmware) and memory-pressure regressions;
  synchronous-wait daemons (accountsd/chronod) must never be
  frozen. v122 restored a stable baseline (Home, FPS 61).
- v123–v133: Bluetooth power/pin/baud sequence work; page
  still does not open. Work order set by the owner: GPU
  first, Bluetooth after.
- v134–v140: WidgetRenderer and iconservicesagent given a
  Metal device; Home icons coloured; widget pipeline
  archive-miss gate identified.
- v141–v144: SpringBoard Metal unhide regressed (black
  screen/logo); MPS metallib staging exceeds memory headroom.
- v145–v147: bsinit retry abort fixed (no-retry); accountsd
  freeze deadlock found and reverted; v147 stable baseline.
- v148–v153: widget extension release tests — Weather and
  Calendar extensions churn/crash when released; widgets
  stay frozen and white. Pipeline archive-miss gate opened
  at v151 (archive miss 0, pipeline refused 0, stable).
- v154: exact stable configuration restored and re-proven
  (swapsShown 15485, Settings no spinner, FPS ~61).
- v155–v156: 120 Hz publish proven (refreshHz 120), but
  presentation capped at ~60.2 fps; reverted to 60 Hz.
- v157–v159: per-boot variance characterised (same config,
  logo stuck vs Home); census extended to 90 rounds;
  Spotlight Metal unhide prepared but untested at v159
  because the lsd freeze stalled boot before Spotlight
  spawned.


## v110 — FPS 61/61, ring spinner fixed (2026-12-22)

- v91-v109 brought GPU compositing/blur (backboardd only),
  battery reporting, an FPS overlay, About-page and icon-pool
  crash guards, and a surface reserve after memory-pressure
  surface-allocation failures capped presentation at ~20 fps.
- **v110 on device (owner report + log):** FPS overlay max
  **61/61**; clock/battery status bar, some widgets loaded
  with blur; Settings > Sounds & Haptics volume slider moves;
  ring button from Notification Center no longer shows the
  spinner; About page and Control Center open; action-button
  single press goes directly to the Home Screen; power menu
  opens with Power+Volume Up and Power+Volume Down.
- Still broken/unproven: **Bluetooth** (Settings page does
  not open; Settings hangs, Recents-close recovers), **Wi-Fi**
  (does not turn on), **sound** (no audio; volume panel does
  not appear on Volume Up/Down alone), no Camera app, full
  GPU/UI acceleration and 165 Hz not proven. RAM-only; no
  flash/wipe. No firmware, metallib, private package, binary
  or log is published in this repository.

## Driver source published (2026-12-22)

- Repository restructured in the per-device UniXNU port style:
  `drivers/` (our Synaptics S3910 touch driver source),
  `configs/` (board.dts, soc.dtsi, 337-byte bootargs),
  `patches/` (our kernel, loader/overlay and libhakios changes
  as patches only — no upstream source, firmware, binaries,
  private packages or logs), `scripts/libhakios/`,
  `docs/drivers.md`, `board.toml`, `.gitignore`, and the missing
  `uefi/KingMarkDxe/KingMark7Dxe.inf`.
- No behaviour change; proven state is still v90 Home Screen
  with working touch (video 2026-12-22). GPU/Wi-Fi/audio/
  sensors/camera/buttons remain unproven.

## v90 — Home Screen reached (2026-12-22)

- v89 on device: Apple logo stuck (per-boot SpringBoard crash
  race, swapsShown 50, touch reports 0; touch change proven not
  the cause). Log proved the SET touch config had actually
  succeeded — read-back first 17 bytes matched the default
  config, but our verify compared the controller's fixed
  128-byte buffer including its stale tail, so the parser
  stayed unknown and reports would never post (our bug).
- v90 (small hash-verified patch, kernel + banner only,
  bootargs 337 bytes, RAM-only, no auto reboot): verify OK
  when the first 17 bytes match, stale tail ignored. On
  device: steady lock screen, capture 20/20, swapsShown
  14860, SpringBoard one life, verify config OK, touch
  reports 1705, undecodable 0, posted 1200, correct
  coordinates.
- **Home Screen proven (owner video, 2026-12-22):** unlock
  past the lock screen to the Home Screen with working
  touch; Settings/General, Phone and Safari open. Still
  experimental RAM-only research boot — GPU, Wi-Fi, audio,
  sensors, camera and buttons not proven; per-boot crash
  race (logo blink/stuck) still occurs on some boots.
- v91 is a diagnostic-only follow-up (gesture/queue logging,
  baseline unchanged); it is not required for the Home
  Screen result above.

## v89 — touch working, coordinate fix (2026-12-21)

- v81-v86: AVDD switch proven (subtype 0x15 MV_VIN3_CLK),
  supply/clocks/GENI all OK, yet the controller stayed
  silent; v85/v86 coloured-bar runs proved a per-boot
  SpringBoard dyld-cache crash race, not a touch regression.
- v87: TLMM eGPIO enable bit12 was never set — SPI pins were
  remote-owned, so CLK/MOSI/CS/MISO never reached the pad.
  Setting bit12 made the controller answer (`S3910VA0A0`);
  steady lock screen, no spinner, touch still dead because
  our identify check rejected the code-0x01 answer and sent
  app-info/enable on the dead bitbang transport (our bug).
- v88: identify answer accepted, app-info/enable/polling on
  the same GENI transport. **On device: steady lock screen
  (swapsShown 10642, capture 20/20), touch reports 2428,
  posted 1056 — touch input works and reaches SpringBoard
  (video: swipes open search/keyboard and Control Center),
  but coordinates were scrambled** because the 43-byte
  report layout candidate was wrong (garbage coordinates,
  many phantom fingers). Home Screen not reached.
- v89 (small hash-verified patch into the v76-full folder,
  kernel + banner only, bootargs 337 bytes unchanged,
  RAM-only, no auto reboot): reads the firmware touch-report
  config (GET 0x25), installs the reference default config
  (SET 0x26: foreach active object, index/class 4 bits,
  x/y 16 bits, z 8, widths 12/12), read-back verifies it,
  and parses reports generically from the config (firmware
  config as fallback); invalid frames are never posted.
  Device result pending.

## v80 — steady lock screen, touch bring-up (2026-12-21)

- v71/v72 on device: logo blink (swap 149/155), lock screen
  never came. v73 (v70 image + `sb_delay=5`, bootargs 348
  bytes): no logo — kernel panic, launchd could not map the
  dyld cache (errno 12). v74 (bootargs back to proven 337
  bytes): lock screen -> spinner repeats, swap 7971, touch
  dead; the 4 lock-screen lives all died at 20 s on the
  AVFlashlight exception despite `sb_flashlight=0`.
- v75 (AVFlashlight `-init` no-throw swizzle): stuck at logo,
  swap 2. Pattern proven across versions: every AVFlashlight
  swizzle version regressed (v66 50, v71 149, v72 155, v75 2),
  swizzle-free versions reached the lock screen (v70 6964,
  v74 7971). Symbolication: the 20 s exception is
  `SBUIFlashlightController`'s own async
  `[[AVFlashlight alloc] init]`, triggered by
  `flashlight_check`'s `sharedInstance` call.
- v76: v70 config, no swizzle, single-instruction
  `flashlight_check` no-op. First run blinked (swap 146);
  the ret was proven innocent (patched code never ran) and
  the blink a per-boot state (lock boots pass
  registerAllTestRecipes in nearly every life, blink boots
  die before it in every life). The v76 **full** package
  (complete folder incl. 9 system chunks, 19/19 hashes
  verified, RAM-only) then gave a **steady lock screen on
  device: no spinner, clock updating, "Swipe up to open"
  glowing, flashlight exception 0, SpringBoard 1 life —
  touch/swipe dead, Home Screen not reached.**
- v77: Synaptics S3910 TCM SPI touch driver added to the
  kernel (board had no touch feature, kernel had no driver;
  wiring from DTB, per-gate log markers). On device: logo
  then black screen, controller silent (supply FAIL, pins
  at GPIO function 0, messages 0).
- v78: touch bring-up deferred 45 s, GENI pin function 1 +
  bitbang fallback, supply enumeration, irq-gated polling.
  On device: logo blink, proven not touch-caused (first
  lives died before bring-up started); controller still
  silent. Elimination proved blink-boot SpringBoard exits
  itself via the clean exit syscall (no external
  kill/crash/SIGKILL log).
- v79: kernel refuses/parks the SpringBoard exit syscall
  (caller logged) and dumps every regulator rail name.
  On device: **lock screen steady**, SpringBoard 1 life,
  gate79 never fired (park unproven on a blink boot), touch
  still dead; rail dump proved the 1.8 V rail is `L4B_E0`,
  not `ldob4`.
- v80 (small hash-verified patch into the v76-full folder,
  kernel only, bootargs 337 bytes unchanged, RAM-only, no
  auto reboot): supply vote on the proven `L4B_E0` rail.
  On device (owner report + photo): **lock screen steady,
  no spinner, touch/swipe still does not work, nothing
  after the lock screen. Home Screen not reached; touch
  not proven** (AVDD switching still unproven; device log
  pending when this was written).

## v71 probe prepared — gate71 kill-path refusal (2026-12-21)

- v70 on device: **steady lock screen** (photo Sun 20 Dec 10:37,
  "Swipe up to open"), then spinner again. Capture 20/20,
  RAM-only. swap 6964, surfaces 6856, vsyncDelivered 17111,
  backboardd pid 37 stable — frame commit and lock-screen
  presentation proven. SpringBoard exec'd 52 times, gate70
  armed 52 times, REFUSED 0 times; first two lives reached
  runloop/unlock.
- First life death proven: at 20 s `flashlight_check`'s
  `[[AVFlashlight alloc] init]` threw NSGenericException
  (signal 6) despite `sb_flashlight=0`. Later lives died
  silently at ~1.2 s on the ~5.2 s relaunch cycle, with no
  crash/atexit/signal/gate70 REFUSED/SIGKILL log — most likely
  an external SIGTERM-like kill or syscall-level exit; sender
  unknown. **Home Screen and touch are not proven.**
- v71 (small hash-verified patch into the v70 folder, same
  kernel and 9 system chunks, RAM-only, no auto reboot;
  gate65/68/69/70 and `sb_flashlight=0` kept): gate71 —
  AVFlashlight no-throw swizzle (hasFlashlight/isAvailable NO),
  SIGTERM/SIGHUP/SIGQUIT/SIGUSR1/SIGUSR2 refused with sender
  si_pid logged, `_Exit`/`kill`/`raise` interposed (self-kill
  refused), startup markers. Package
  infiniti-ramboot-probe-v71-patch-PRIVATE.zip (6241418 bytes,
  sha256 ee2b7e985d34813c988b7d52476af9c1a299371c8350fec6abfab2b3746fb25e).
  Device result pending; no flash/wipe.

## v70 probe — steady lock screen (2026-12-21)

- v69 on device: logo blinking, no lock/Home Screen.
  SpringBoard restarted 58 times, swap 176, mqTicks/rlTicks 0.
  606 stack samples proved lives 2–58 each died silently at
  ~1.0 s (clean `_exit()`-type death, already present in v65);
  `sb_flashlight=0` is not the cause. gate69 mask stuck at
  0x46/0x7f and our 100 ms sampler slowed launch (our defect).
- v70: gate70 `_exit`/`exit` interpose in SpringBoard (log
  caller, refuse exit), launch sentinel clear, sampler back to
  500 ms; gate65/68/69 and `sb_flashlight=0` kept, RAM-only,
  no auto reboot. Package
  infiniti-ramboot-probe-v70-patch-PRIVATE.zip (13608122 bytes,
  sha256 896f0c113a7e691208c50626c7a0069ddf41993cf8758b77d0c6180a15fd308d).
  Result: steady lock screen (see v71 entry above).

## v69 probe (2026-12-21)

- v68 on device: logo blinking, no lock screen. gate68 mask
  0x7f/0x7f in all 49 SpringBoard processes, but no
  answered-locally/atexit/signal/crash/SIGKILL line; silent
  death right after the CoverSheet date label, swap 149,
  mqTicks/rlTicks 0. Our sampler slept 10 s on even ticks
  (our defect). Community check found no exact fix for this
  spot in HackiOS/UniXNU/OneiOS references.
- v69: gate69 on gate68 — 100 ms sampler, fatal-signal
  handlers, terminate paths log + no-op, ANE board type
  answered locally, image-cache marker; RAM-only, no auto
  reboot. Package infiniti-ramboot-probe-v69-patch-PRIVATE.zip
  (13645455 bytes, sha256
  d1d4f0aa6fb11de4d64cd5022f6a0e546747f094d867a926940206359add07d7).

## v68 probe (2026-12-21)

- v67 on device: logo blinking, no lock screen. `sb_flashlight=0`
  worked (no flashlight exception), but SpringBoard restarted
  55 times, swap 167, mqTicks/rlTicks 0. First crash
  symbolicated to `+[SBTestRecipeRegistrar
  registerAllTestRecipes]`; later lives died ~1 s after start
  with no crash/SIGKILL log.
- v68: gate68 in SpringBoard — test-recipe registrar no-op,
  kill/restart paths log + no-op, UIFont variant-weight path
  refused, CoverSheet marker, atexit/signal sender logging,
  500 ms stack sampler; RAM-only, no auto reboot. Package
  infiniti-ramboot-probe-v68-patch-PRIVATE.zip (13644923 bytes,
  sha256 954bc462097279fbc8a46f3cf27e1bd36f5c75ee030efe98db38fce4bb436cc7).

## v67 probe (2026-12-21)

- v66 on device: **regression** — Apple logo blinking/stuck, no
  lock screen, swap 50 (v65: 6949), SpringBoard crashed 16
  times (signal 10) creating the first CoverSheet date-label
  font. The gate66 AVFlashlight swizzle was not needed;
  `sb_flashlight=0` alone stops the v65 flashlight crash loop.
- v67: gate66 removed, v65 hakios-small restored exactly, only
  `sb_flashlight=0` kept; RAM-only, no auto reboot. Package
  infiniti-ramboot-probe-v67-patch-PRIVATE.zip (13644072 bytes,
  sha256 59c38a14f88548f4bb61186f708b7509454662f8ac9d9da2bc2b7d4efdff95de).

## v66 probe — AVFlashlight crash loop (2026-12-21)

- v65 log (20/20): swap 6949, surfaces 6844,
  vsyncDelivered 17180, windows 14, mqTicks/rlTicks ticking.
  SpringBoard crash-looped: no `/dev/hakios-torch`, so
  `flashlight_check`'s `[[AVFlashlight alloc] init]` threw
  NSGenericException. The spinner was the respring loop.
- v66: gate66 AVFlashlight swizzles + `sb_flashlight=0`,
  RAM-only, no auto reboot. Package
  infiniti-ramboot-probe-v66-patch-PRIVATE.zip (13644581 bytes,
  sha256 b6dd6133808f482107b4f436ccb040a2f9a5163b527f9fb2b9b69aab7d4b63b9).
  On device it regressed (see v67 entry).

## v65 probe — past the Apple logo (2026-12-21)

- v64 result: dim logo, swap 2, vsyncDelivered 17938, capture
  20/20. gate64 stack samples symbolicated: SpringBoard main
  thread blocked in a synchronous XPC reply wait
  (MCProfileConnection waitForMigration... <-
  activationRecordIndicatesCloudConfigurationIsAvailableAndKeyExists:
  <- BYSetupAssistantNeedsToRun <- SBSetupManager init); the
  ManagedConfiguration daemon never replies, so main queue/runloop
  ticks stayed 0 and no window/surface was created.
- Reference check: HackiOS inject_sb.c forces
  -[SBSetupManager _setSetupRequiredReason:] to 0, but downstream
  of this wait; UniXNU-peridot has no MCProfileConnection handling.
  v65 reuses the method_setImplementation swizzle pattern.
- v65: gate65 libhakios answers MCProfileConnection locally in
  SpringBoard (activationRecordIndicates... NO, both
  waitForMigration variants complete immediately,
  shouldShowCloudConfigurationUI / cloudConfigIndicatesMDM... NO);
  same kernel/chunks, hash-verified patch into v64 folder, no auto
  reboot, RAM-only. Package
  infiniti-ramboot-probe-v65-patch-PRIVATE.zip (13651373 bytes,
  sha256 7a5aa12afe11cd29e1c874bf04aa28dca1f9ba1a2fe07183cd2a6d5bc0d31d28).
- v65 on device (owner photo + report, 2026-12-21): **Apple logo
  cleared, lock screen passed, spinner spinning on black screen.**
  Frame commit is happening. Home Screen / touch not proven;
  the log later proved the spinner was a SpringBoard
  flashlight-exception crash loop (see v66 entry).

## v64 probe (2026-12-21)

- v63 result: logo, swap 2, vsync 17940; SpringBoard main queue
  and runloop probes both 0 ticks in 30 probes.
- v64: gate64 main-thread stack sampler + probe re-queue/runloop
  wake-up attempts + backboardd _impl/context dump; same
  kernel/chunks, hash-verified patch into v63 folder, no auto
  reboot. Package infiniti-ramboot-probe-v64-patch-PRIVATE.zip
  (13644645 bytes, sha256
  a5bb0cf003bef25bf1597869a52656775991958707a93faa273943c465d17138).

## v63 probe (2026-12-21)

- v62 result: dim logo, swap 2, CA_ALWAYS_RENDER worked
  (schedule/render >18k, vsync 17940), SB main queue never
  serviced, no surface/window.
- v63: gate63 context/display counts + ivar dump, SB separate-thread
  main queue/runloop probes, CA_ALWAYS_RENDER kept; same
  kernel/chunks, hash-verified patch into v62 folder, no auto
  reboot. Package infiniti-ramboot-probe-v63-patch-PRIVATE.zip
  (13643639 bytes, sha256
  c91c72dd58b87fd5708e05a5066222dc441ce79c0ad7ccf6d11476f5f3d7f9c4).
  GitHub not updated (not a big change).

## v62 probe (2026-12-21)

- v61 result: logo, swap 2, vsync 8 then CA idle-disable, schedule
  only 8 early calls, SpringBoard/PosterBoard no surface; triple
  buffering changed nothing.
- v62: gate62 _detectDisplays/status/SpringBoard hooks,
  CA_ALWAYS_RENDER=1, soft backlight; same kernel/chunks,
  hash-verified patch into v61 folder, no auto reboot. Package
  infiniti-ramboot-probe-v62-patch-PRIVATE.zip (13650385 bytes,
  sha256 b6c5470f69f3b96812455fa58e418552549d5713fc87dece1c2d13fa6bb583aa).
  GitHub not updated (not a big change).

## v61 probe (2026-12-21)

- v60 result: logo, swap 2, vsync only 8 then CA idle-disabled
  (normal shutdown, disassembly-proven: srv+0x618 countdown with
  srv+0x500=inf); nobody schedules new frames.
- v61: triple buffering + gate61 schedule/disable hooks, same
  kernel/chunks, hash-verified patch into v60 folder, no auto reboot.
  Package infiniti-ramboot-probe-v61-patch-PRIVATE.zip (13650643
  bytes, sha256 0bfb45ffda1345d2032e77189200cc2696da04a6288b68e8ce16e67c79aa328a).

## v60 probe (2026-12-20)

- v59 on device: capture 20/20, REGRESSION - swap 0 (was 2),
  vsyncDelivered 0, callbackMask 0x288, power 0, gate59 render
  only 5, add_vsync_source never called, logo/stripe stuck.
- Root cause (ours, proven by disassembly): gate59 stub selector
  in caller-saved w17 was clobbered by gate59_fields across the
  C call; dispatch fell through to reloc0, render body never ran.
- v60: selector saved to [sp,#88] across the call (verified in
  built dylib), gate59 hooks + kernel duration fix kept,
  CA_FORCE_DOUBLE_BUFFERING=1 restored. Small hash-verified
  patch into the v59 folder, RAM-only, no auto reboot.
  Screen: logo may stay; lock/Home possible if duration was
  the last blocker.

## v58 probe (2026-12-20)

- v57 on device: capture 20/20, Apple logo stuck, no
  lock/Home Screen. The backboardd crash is cured
  (zero signal 11/10), the vsync27 hook fired and
  vsyncDelivered reached 17937 (60 Hz) -- but
  swapBegin/swapEnd stayed 2, only 2 surfaces,
  relbufSuppressed 2, callbackMask 0x228 (no type-7
  Relbufinfo callback), notifyMask 0x288.
- Root cause 1 (ours): the kernel never published
  the SupportRelbufInfoCb property, so the
  framework's IOMobileFramebufferRelbufInfo API
  answered "unsupported", CoreAnimation never set
  the relbuf callback, and the double-buffer pool's
  2 buffers were never released.
- Root cause 2 (ours): the vsync payload was
  [now, now, counter]; the second value is the
  presentation time and must be now+period, or
  CoreAnimation's deadline gate holds the commit.
- v58 (small hash-verified patch into the v57
  folder, same bootargs/system chunks, no auto
  reboot, RAM-only): kernel publishes
  SupportRelbufInfoCb=1 (OSNumber, 32-bit) before
  registerService() (zero-callout suppression kept
  as a safety net; the 5-argument relbuf payload
  was already right); vsync presentation time is
  now+period from refreshHz; SwapWait writes
  mach_absolute_time() to out[0] (it wrote nothing
  before). libhakios vsync27 stub preserves
  x16/x17 (pushed before w17 becomes the stub
  selector, restored before the relocated
  instructions; verified by disassembly). The CA
  vsync-callback/schedule/commit entry-count
  diagnostic was left out: those Darwin 27 entry
  addresses are not proven, and guessing hook
  addresses risks a crash that would waste the run.
  Kernel rebuilt exit 0 (llvm-23 via xnu-clang,
  Mach-O arm64, 19594504 bytes, sha256
  4c356c0fae2e8c211150b76c2e33e0a7f991fb6672489e424df55508144549a1;
  strings prove SupportRelbufInfoCb). libhakios
  135120 bytes, sha256
  1fa14c875be2afe48ce268d2c11f8d4ecc8aab20a810a12f9114bab0ea0992e6;
  hakios-small 22216704 bytes, sha256
  4bee93a6dd3a7344d84a95f33434e9ce9daadfca61f042fa233680ad30021a48
  (489 jobs verified). Package
  infiniti-ramboot-probe-v58-patch-PRIVATE.zip
  (13643052 bytes, sha256
  90fb0b538b166839ff33f42de1d5e113ecac602d6be98cb01831bba022b99757);
  apply script hash-verifies every pre-existing
  file including the 9 system chunks and refuses
  on any mismatch.
- Screen expectation: the Apple logo may stay; if
  relbuf release and the presentation time were the
  blockers, lock/Home Screen may appear. The proof
  to read in fb-state: callbackMask gaining the
  type-7 bit (0x80), relbuf delivered instead of
  suppressed, swap rising past 2. Device result
  pending; no flash/wipe.

## v57 probe (2026-12-20)

- v56 on device: capture 20/20, log 244193 bytes,
  platform infiniti, Apple logo stuck, no lock/Home
  Screen. The vsync27 hook installed and fired
  (flags 0x1->0x3), the VSync callback was set,
  swapBegin/swapEnd rose 2 -> 15, relbuf 15,
  frameInfo 15 -- but every backboardd crashed
  after its first swap (15 restarts, signal 11,
  pc 0) and vsyncDelivered stayed 0.
- Root cause (ours): Relbufinfo has a registered
  port but no callback and its port refCon is 0;
  v56 put that refCon in the async-reference
  callout slot, so backboardd called address 0.
  VSync has a callback but no port of its own
  (ports registered only for types 3/7/9), so
  vsync was never sent.
- v57 (small hash-verified patch into the v56
  folder, kernel only; same hakios-small,
  bootargs and system chunks, no auto reboot,
  RAM-only): the kernel never sends a
  notification with a zero callout (relbuf is
  suppressed and counted as relbufSuppressed in
  fb-state); VSync/NeedSwap are delivered on the
  shared registered notification port. Kernel
  19594504 bytes, sha256
  fbf23327f0f3720cae733977296ee19c4325853f07dd03c39716031fd3213d60.
  Package infiniti-ramboot-probe-v57-patch-PRIVATE.zip
  (13642856 bytes, sha256
  e66253de5a288db547b5e6f02090fb25192e6bd30618b82d4a760f4646f2a598).
- Screen expectation: the Apple logo may stay;
  if the backboardd crash and missing vsync were
  the blockers, lock/Home Screen may appear.
  Device result pending; no flash/wipe.

## v56 probe (2026-12-20)
- v55 result: Apple logo stuck, no lock/Home Screen,
  capture 20/20, log 546933 bytes, platform infiniti,
  no panic, zero signal 10, CoreData disk-full 0.
  DCP-reset spam cured: power selector 1, swapWait 5
  (v54 ~35903/35895). FrameInfo armed and delivered
  (2, fiMask 0x7e), but swapBegin/swapEnd stayed 2,
  vsyncDelivered 0, needSwap 0, relbuf 0,
  notifyMask 0x288, callbackMask 0x208 -- CoreAnimation
  never enabled VSync/NeedSwap.
- Root cause (Darwin 27 QuartzCore disassembly):
  `ca_vbl` / `CA_FORCE_TIMER` is dead in Darwin 27;
  the AccelServer constructor clears the VBL flag bit
  (`this+0x61f` bit 1) and no writer sets it, so CA
  always uses its own CADisplayTimer road and never
  calls EnableVSync; NeedSwap is not imported by
  QuartzCore at all; the Relbuf (7) port has no
  callback wrapper, so relbuf delivery never happened.
- v56 (small hash-verified patch into the v55 folder,
  same bootargs/system chunks, no auto reboot,
  RAM-only): libhakios Darwin 27 address-guarded hook
  gated by `ca_vbl=1` sets the VBL bit in
  `add_vsync_source`/`set_vsync_enabled` (489 jobs
  unchanged; hakios-small sha256
  01e2a3f0ac1334e202940686191b13df720999f2f53d250383d7ae60d2120c13);
  kernel delivers relbuf via the stored port refCon
  with the real SWAP_ID, fixes the SupportedFrameInfo
  output-count bug, zeroes setter outputs, fixes VRR
  at 60 Hz, and IOLogs selector/GetBlock diagnostics
  (kernel 19594400 bytes, sha256
  c6f2bd071c6681e73815c0ed28b505e6a1b839bb0a73779bdc6f84da41a6428b).
  Package infiniti-ramboot-probe-v56-patch-PRIVATE.zip
  (13649217 bytes, sha256
  2278be0912e3cdfd1d4b5cfe90b91705bcd25814c3f50e8820fad9f0b899d497).
  Screen: Apple logo may stay; lock/Home Screen
  possible if the VBL road was the blocker. Result
  pending; no flash/wipe.

## v55 probe (2026-12-18)
- v54 result: Apple logo stuck, capture 20/20, log 568632
  bytes, no panic, zero signal 10, no Home Screen. Panel scan
  calibration finally ran and passed (121 Hz, modelOk 1,
  phase-aligned vsync, vsyncDelivered 17946) and the frame
  still was not committed: swapBegin/swapEnd stayed 2,
  swapWait/power selectors at 120/s, powerAsk 1, backlight
  none, CoreData disk-full x40. Wait-state: backboardd and
  SpringBoard keep taking CPU, PosterBoard idle,
  launchd.darwin matched.
- Root cause found (our defect since v52): notification
  type 9 is ReqDCPReset, not vsync. The Darwin 27
  IOMobileFramebuffer.framework numbers them 0 HotPlug,
  1 Power, 3 FrameInfo, 4 CRC, 5 VSync, 6 NeedSwap,
  7 Relbufinfo, 8 ProxSensing, 9 ReqDCPReset, 10 APTQuanta,
  11 GenlockError. backboardd enabled only type 9 (and a
  type 7 port); the kernel sent type 9 at 60 Hz, so
  CoreAnimation reset the display 60x/s
  (req_dcp_reset_callback -> set_power_state). Also wrong:
  IsMainDisplay (18) answered 0, GetDisplayArea (29) 0x0,
  SupportedFrameInfo (74) 0 tags.
- v55 (small hash-verified patch into the v54 folder, same
  bootargs/system chunks/hakios-small, no auto reboot,
  RAM-only): type 9 never sent; vsync type 5 only, NeedSwap
  on the refresh timer, Relbufinfo + FrameInfo after each
  swap, notifications logged by name, IsMainDisplay=1,
  GetDisplayArea=display size, gamma table stored/returned,
  SupportedFrameInfo lists 7 timestamp tags, ChangeFrameInfo
  mask recorded, fb-state per-type delivered counts. Kernel
  rebuilt exit 0 (Mach-O arm64, 19594288 bytes, sha256
  ae26fad4246f819c10e68a3e3afe76ac799891517e4d9ae5e147bac0b8c7b9bc).
  Screen: Apple logo may stay; lock/Home Screen possible if
  the DCP-reset spam / main-display / frame-info answers
  were the blocker; power/swapWait counts should collapse
  either way. Result pending; no flash/wipe.

## v54 probe (2026-12-18)
- v53 result: Apple logo stuck, capture 20/20, log 624492
  bytes, no panic, no Home Screen. Wait-state ran
  (backboardd/SpringBoard pids stable, main threads waiting,
  CPU rising) but swapBegin/swapEnd stayed 2. Panel scan
  calibration defect (ours): FAIL `last frame 0 line 0` while
  the same INTF counter moves at ~120 Hz, because
  scanCalibrate() set its 100 ms deadline before
  hakios_display_scan_start(), whose intf-probe sleeps
  100 ms -- the calibration loop never ran and the
  continuous-readout model was never tested. launchd was
  reported not-running: it runs as pid 1 named
  `launchd.darwin`, which the exact-name match missed.
- v54 (small hash-verified patch into the v53 folder, same
  bootargs/system chunks/hakios-small, no auto reboot,
  RAM-only): calibration deadline set after display-scan
  start returns (start elapsed logged), so the continuous
  ~120 Hz panel model and phase-aligned 60 Hz vsync are
  finally tested; wait-state matches launchd.darwin;
  fb-state adds VM page counts (free/active/inactive/wire/
  speculative) beside freeMB; all other diagnostics kept.
  Kernel rebuilt exit 0 (Mach-O arm64, 19577456 bytes,
  sha256
  8a3e9ec77faf1f3074ee12a6c1f58f9a10cf222e7fce65ec4058a3767f74365e;
  strings prove the new panel-scan/vmPages lines).
  Screen: Apple logo most likely stays; lock/Home Screen
  possible if phase-aligned vsync was the blocker.
  Result pending; no flash/wipe.

## v53 result (2026-12-18)
- Apple logo stuck, capture 20/20, log 624492 bytes, no panic,
  no Home Screen. Wait-state ran (v52 defect cured):
  backboardd[37] cpuMs 1045 -> 15976, SpringBoard[32] ->
  8612, PosterBoard[100] -> 193, pids stable, main threads
  waiting. launchd reported not-running: it runs as pid 1
  named `launchd.darwin`, which the exact-name match misses
  (diagnostic defect only).
- Frame still not committed: swapBegin/swapEnd stay 2,
  swapsShown 2, swapWait +1800/15 s, vsyncDelivered 60 Hz,
  powerAsk 1 / dispPower 1, backlight none/level 600/shown 0,
  freeMB 1040 -> 27 then flat (26-45 MB).
- Panel scan calibration defect found: FAIL `last frame 0
  line 0` while the same INTF counter moves at ~120 Hz.
  scanCalibrate() sets its 100 ms deadline before
  hakios_display_scan_start(), whose intf-probe sleeps 100 ms,
  so the calibration loop never runs; modelOk stayed 0 and the
  v53 continuous-readout model was never tested. v54 fix:
  deadline after scan start, launchd.darwin match, VM page
  counts beside freeMB. v54 not yet built/packaged; logo most
  likely stays, lock/Home Screen possible if aligned vsync
  was the blocker. CoreData disk-full x73, signal 10 in
  widgets/geod/amsaccountsd only (not SpringBoard).

## v53 all-in-one probe (2026-12-18)
- v52 result: logo stuck, capture 20/20, zero signal 10,
  no panic. Type-9 vsync fix worked (types 7+9 accepted,
  mask 0x280, vsyncDelivered +900/15 s = 60 Hz) but
  swapBegin/swapEnd stayed 2, swapsShown 2, swapWait
  +1800/15 s; frame still not committed. Panel INTF
  counter +1808/15 s (~120 Hz), panelModelOk 0 (scan
  model never set; its printf outcome lines never reached
  the log). No wait-state line: it was armed only behind
  the GPU gate infiniti lacks — our package defect, same
  class as display_clocks before v50. CoreData disk-full
  x282, effect unknown.
- v53 (small patch into v52 folder, hash-verified, no
  auto reboot, RAM-only): wait-state armed unconditionally
  from framebuffer start (backboardd/SpringBoard/launchd/
  PosterBoard pid/CPU/threads/main wait; pid change or
  not-running = crash); panel scan calibration logs every
  outcome via IOLog and accepts a continuous ~120 Hz
  readout (readout ~= period) as the panel model, vsync
  phase-aligned to the panel at the published 60 Hz
  (every other readout); fb-state extended (last swap
  age/pid, selector/power/backlight/free-MB state,
  callback/port pid); first swaps in full via IOLog.
  Screen: logo most likely stays; lock/Home Screen
  possible if aligned vsync was the blocker. Result
  pending.

## v52 all-in-one probe (2026-12-18)
- v51 result: logo stuck, capture 20/20, zero signal 10,
  no swap/present. intf-probe proved panel INTF is
  MDSS+0x18f000 scanning at ~120 Hz in command mode
  (tear_autorefresh 0x80000001); neighbours dead.
  Display pipeline alive; userspace never commits.
- Found: backboardd requested vsync notification
  types 7 and 9 (never 5); our kernel capped types
  at 8 and refused type 9, so no refresh could be
  delivered.
- v52 (small patch into v51 folder, hash-verified,
  no auto reboot, RAM-only): accept types 0-15 and
  drive type 9 as vsync; intf-probe all 4 blocks
  incl. 0x191000; fb-state every 15 s (swap
  begin/end/wait, swaps shown, vsync delivered,
  notify mask, panel frame/line+delta, model
  period); wait-state every 20 s (backboardd/
  SpringBoard/launchd pid/CPU/threads/main
  state+wait_event, pid change = crash); swap and
  notification logging. Result pending.

## v51 probe (2026-12-18)
- v50 result: Apple logo stuck, capture 20/20, zero
  signal 10. display-scan proved step by step: clocks
  on, GDSC powered, scan OK — but timing_engine_en 0,
  every timing register 0 (frame 59296, line 1), no
  panel-scan calibration, no swap/present call, frame
  still not presented. Same place as v46/v48/v49.
- INTF register offsets verified exact against mainline
  dpu_hw_intf.c; base differs (mainline intf_1 0x18e000,
  vendor DTB sde-intf-off 0x18e000/0x18f000/0x190000/
  0x191000, DSI ctrl0 mdp_intf_base 0x998f000). Which
  INTF is the panel is unknown.
- v51 fix (small patch into the v50 folder, hash-verified
  apply, no auto reboot): read-only intf-probe diagnostic
  logs timing/hsync/vsync/config2/status/tear/frame/line
  for MDSS+0x18e000, 0x18f000, 0x190000 with a marker
  before each block and counters re-read after 100 ms.
  No register writes, same bootargs/system chunks.
  Result pending; logo expected to stay.

## v50 result (2026-12-18)
- Apple logo stuck, capture 20/20, zero signal 10.
- display-scan proved step by step: clocks on
  (cbcr 0x8000001), GDSC powered, `display-scan: OK`
  with timing_engine_en 0 and every timing register 0,
  frame 59296 line 1 video 0. Scan start succeeds; the
  panel timing engine is off / no readout timing.
- No panel-scan calibration line, no swap/present call,
  frame still not presented. Same place as v46/v48/v49.
- No v51 patch yet: next is verifying SM8850 INTF
  offsets in mainline msm and/or a wait-state diagnostic
  naming what SpringBoard waits for.

## v50 probe (2026-12-18)
- v49 result: Apple logo stuck, capture 20/20, log
  519433 bytes, zero signal 10, frame still not
  presented (828x1792 surfaces, no swap/present call).
  Kernel knew infiniti + display-scan, cmdline had
  fb_scan=1 display_clocks=1, and gcc/dispcc/intf1
  mapping lines prove display-scan start ran — but its
  silent returns left no line saying which step failed
  or succeeded, and display_clocks never ran because it
  sat behind the gpu-a660 feature gate infiniti lacks.
- v50 fix (small patch into the v49 folder, hash-verified
  apply script, no auto reboot): kernel logs every
  display-scan step with register values (gcc cbcr,
  gdscr, ahb cbcr; named failures; OK line with
  timing/frame/line) and the display_clocks probe runs
  before the GPU gate. Same bootargs/system chunks.
  Kernel rebuilt with llvm-23, exit 0. Result pending.

## v49 probe (2026-12-18)
- v48 result: Apple logo stuck, capture 20/20, crash cured
  (zero signal 10), frame still not presented. Same place
  as v46; v47 regression undone.
- Clock offsets found: SM8850 is upstream Kaanapali, and
  mainline Linux has its gcc/dispcc clock drivers.
  GCC_DISP_AHB_CLK CBCR 0x27004 (gcc-kaanapali.c
  always-on list), disp_cc_mdss_core_gdsc gdscr 0x9000,
  disp_cc_mdss_ahb_clk 0x80c4 (dispcc-kaanapali.c).
- v49 fix (small patch into the v48 folder, hash-verified
  apply script, no auto reboot): infiniti clocks filled
  in, display-scan feature enabled, dispcc mappings
  enlarged to 0x10000 (offsets reach 0x9000), kernel
  rebuilt (exit 0), bootargs fb_scan=1 display_clocks=1.
  Result pending.

## v48 probe (2026-12-18)
- v47 result: Apple logo stuck, capture 20/20. Kernel now
  recognises the board (`board: infiniti ... no features
  listed`), but cmdpanel did nothing (`no pingpong does
  tear checks: the panel was not left in command mode`)
  and the SpringBoard SIGBUS crash loop returned
  (16 crashes, signal 10 x94; v46 had zero). Frame still
  not presented. Regression versus v46.
- v48 fix (small patch into the v47 folder, hash-verified
  apply script, no auto reboot): remove
  panel_autorefresh=1, keep the rebuilt infiniti kernel —
  a bisect of the only two v47 changes. If the crash
  clears, autorefresh caused it; if not, the kernel board
  row did.
- v48 result: capture 20/20, log 518047 bytes. Crash
  cured — zero signal 10 (v47 x94, SpringBoard 16
  crashes), so panel_autorefresh=1 caused the v47 crash
  loop and the rebuilt infiniti kernel is cleared. Frame
  still not presented (same two 828x1792 surfaces, no
  swap/present call), no Home Screen. Same place as v46.
- No v49 patch: display-scan needs canoe clock offsets
  (gcc-disp-ahb, dispcc gdscr/ahb) that no public clock
  driver provides yet and the DTB does not contain;
  nothing invented. Next: vendor kernel source for the
  offsets, or an inject diagnostic whose layers dump
  does not depend on the blocked main queue.

## CI fix (2026-12-18)
- `checks/docs-and-scripts` failed because the workflow
  still parsed `probe-v43/probe.ps1`, which repository
  cleanup had removed. The workflow now finds the current
  `probe-v*/probe.ps1` dynamically, so future probe
  rotations cannot break it again.

## v47 probe (2026-12-18)
- v46 result: white Apple logo stuck, capture 20/20,
  SpringBoard crash loop cured (zero signal 10), frame
  still not presented; kernel did not know the infiniti
  board. Same place on screen as v42-v44.
- v47 fix (small patch into the v46 folder, hash-verified
  apply script, no auto reboot): kernel rebuilt with the
  infiniti board row and SM8850 MDSS display addresses
  from the DTB (pingpong 0x9909000, stride 0x8000, intf
  0x998f000, ctl0 0x9820000); cmdpanel takes the pingpong
  stride from board data; bootargs add
  panel_autorefresh=1 for the command-mode AD296 panel.
  display-scan feature not listed: canoe clock offsets
  are not public and were not invented. Result pending.

## v46 result (2026-12-18, log verified, no v47)
- Capture complete 20/20, white Apple logo stuck. SpringBoard
  SIGBUS loop cured: zero signal 10 (v45: x176). Frame still
  not presented, no Home Screen — same place as v42-v44.
- No v47 patch: adding infiniti to the kernel board table
  with display-scan needs SM8850 MDSS addresses from the DTB
  and a kernel rebuild first.

## Root-cause review (2026-12-18, no v47)
- v42-v46 stop at the same Apple logo (v45 regressed with a
  SpringBoard SIGBUS loop). Log review: surfaces are created
  and swaplog is armed, but no swap/present call is ever made,
  vsync type 5 is never requested, and the sb_layers dump
  never fires. Both hakios-small images (512-job and 489-job)
  were tested, and every ca_vbl/backlight combination, so no
  v47 patch was made. Next: symbolicate the SpringBoard main
  stack, fix the layers diagnostic, add infiniti to the
  kernel board table with display-scan.

## v46 probe (2026-12-18)
- v45 result: dim Apple logo stuck (owner report),
  capture complete 20/20. Regression: SpringBoard
  SIGBUS crash-looped (16 crashes, same pc, signal 10
  x176 across daemons; v42-v44 had zero SpringBoard
  crashes), so no frame could be presented; swaplog
  armed, no swap/present calls, sb_layers never fired.
  The ca_vbl + soft-backlight combination is the only
  change from stable v44.
- v46 fix (small patch into the v45 folder, hash-verified
  apply script, no auto reboot): soft-backlight args
  removed (bright v44 bootargs set) and hakios-small
  replaced with the 489-job fix10 image — peridot proved
  that job set keeps SpringBoard alive (fix6/fix7) while
  the 512-job fix11 image carries the SIGBUS-prone extra
  23 jobs; swaplog/bigstack diagnostics kept, sb_layers
  not in this image. Same kernel/system chunks, 20x15s
  capture. Result pending.

## v45 probe (2026-12-18)
- v44 result: bright Apple logo again (owner report),
  capture complete 20/20. `ca_vbl=1` took effect
  (`hakios: ca_vbl=1` line) and swaplog armed in
  backboardd/SpringBoard, but still no swap/present/
  flip/vsync calls; sb_layers dump never fired;
  SpringBoard/backboardd main threads idle in mach_msg
  (same stack every summary). Kernel reported no
  backlight (`backend none`), CoreBrightness left alone.
  passd/bluetoothd crash-looped. No panic, no Home Screen.
- v45 fix (small patch into the v44 folder, hash-verified
  apply script, no auto reboot): bootargs combine
  `ca_vbl=1` with soft backlight
  (`backlight=2 bl_backend=soft bl_level=1000`) — the two
  were never tested together (v43 backlight without
  ca_vbl, v44 ca_vbl without backlight). Same
  image/kernel/system chunks, 20x15s capture. Result
  pending.

## v44 probe (2026-12-18)
- v43 result: Apple logo again, dimmer than v42 (soft
  backlight + auto brightness settled at 0.5). swaplog
  armed in backboardd/SpringBoard but no swap/present/
  flip/vsync calls; sb_layers dump scheduled but never
  fired; SpringBoard main thread sampled busy throughout.
  Sent probe-log ends at capture 28/40 with no completion
  line (script had not finished the 10-minute capture).
- v44 fix (small patch into the v43 folder, hash-verified
  apply script, no auto reboot): bootargs add `ca_vbl=1`
  and `caenv=CA_LOG_TRIPLE_BUFFERING=1`, drop the
  soft-backlight args so brightness returns to the v42
  level, log capture 20x15s (5 minutes) with a completion
  line. Same image/kernel/system chunks. Result pending.

## v43 probe (2026-12-18)
- v42 result: **Apple logo proven** (photo). System image
  resident (9 chunks, md0) + hakios-small (md1);
  init/launchd/backboardd/SpringBoard ran, backboardd
  created 828x1792 surfaces, but no swap/present/flip/
  vsync lines (frame not presented), passd crash-looped
  (13 crashes), logo stayed. Log grew to 635512 bytes.
  Auto-reboot command was ACKed by xnuloader (OKAY,
  device disappeared) but the phone stayed on the logo;
  owner cancelled auto reboot.
- v43 fix: peridot fix11 display/diagnostic bootargs
  (backlight=2 bl_backend=soft bl_level=1000 bl_trace=1
  metal=0 gpu=0 gl=0 CA double-buffering/backdrop/filter
  swaplog=1 waitstack=1 waitstack=sb bigstack=1
  sb_layers=45), log capture extended to 10 minutes,
  no auto reboot. Same image/kernel/system chunks,
  compatibility + platform-infiniti guards, RAM-only.
  Result pending.
- Small v43 patch for the existing v42 folder (owner
  request, avoids re-downloading 4.68 GB): only
  bootargs/probe.ps1/SHA256SUMS replace, apply script
  hash-verifies all pre-existing files including the
  9 system chunks and refuses on any mismatch.

## v42 probe (2026-12-18)
- v41 result: platform infiniti, xnuloader t+35s, resident
  dsuboot root md0 mounted (APFS volume "hakios"), `bsd_init`
  done, `load_init_program` attempted launchd — but stage0dsu
  could not mount `/dev/ufs_dsu` on /flash (No such file or
  directory: no darwin partition / system volume), launchd
  exited and the kernel shut down (CPU halted) ~5s later.
  Log capture identical (46524 bytes) all 20 times. No
  userspace/Home Screen.
- v42 fix: peridot-proven RAM-boot route — full system image
  resident in 9 chunks via `oem ramdisk` + `append` (root
  md0, CRC check), payload kernel + hakios-small ramdisk
  (md1); stage0 mounts md1 at /hakios. Same image/kernel/
  bootargs (`cpus=8 bootcpu=7`). Script still stops before
  `oem run` unless platform is infiniti, and after log
  capture auto-runs `fastboot reboot bootloader` if
  xnuloader is present, logging the result. Result pending.

## v41 probe (2026-12-18)
- v40 result: prime core 10100 started, PSCI CPU_ON cpu 1-6,
  "all 7 processors are running" — recount panic cleared.
  Then panic `Failed to mount root device @IOKitBSDInit.cpp:956`
  (no ramdisk/root staged). Photo markers unchanged.
- v41: same image/kernel/bootargs; script stages dsuboot.apfs
  resident via `oem ramdisk` (root md0, CRC) and adds
  hakios-small.apfs payload ramdisk (md1). Result pending.

## v40 probe (2026-12-18)
- v39 result: **platform infiniti proven** (display 1272x2772 at
  fc800000), kernel entered on core 0, PL011 panic gone —
  scheduler/IOKit reached, cpu 1 online — then panic
  `[recount_track_cpu_kind]: element modified after free`.
  Photo markers unchanged. No userspace.
- Cause: `cpus=6` takes only the small cores (small-cores=0x3f);
  peridot proved this panic with only the small kind and that
  booting on a big core (`cpus=8 bootcpu=7`) clears it. The prime
  cores cpu@10000/10100 were unreachable: core-shift computed
  invalid MPIDRs 0x600/0x700 (v35 PSCI error 2).
- v40: loader rebuilt with explicit core MPIDRs
  (`core-mpidrs` in soc.dtsi, generic loader support), UEFI image
  rebuilt with the new loader embedded. Same kernel, bootargs
  `cpus=8 bootcpu=7`; script still stops before `oem run` unless
  platform is infiniti. Result pending.

## v39 probe (2026-12-18)
- v38 result: xnuloader t+35s, script stopped before
  `oem run`. loader-log.txt has no display line and says
  `platform qemu-virt` — the GOP protocol is missing at
  loader start (APRIORI launch before BDS connect), not a
  framebuffer-base mismatch. Splash framebuffer
  0xfc800000 (1272x2772) is proven on screen.
- v39: loader rebuilt — no GOP means use the splash
  framebuffer and select the infiniti profile; UEFI image
  rebuilt with the new loader embedded (hash-verified,
  header v3). Same kernel/bootargs (`cpus=6 bootcpu=0`);
  script still stops before `oem run` unless platform is
  infiniti. Result pending.


## v38 probe (2026-12-18)
- v37 result: kernel entered on core 0 (`cpus=6
  bootcpu=0`), then early panic "Invalid kernel stack
  pointer" (ESR 0x96000010), same as v34. Photo markers
  unchanged. No userspace.
- Cause: fault is PL011 UART init at phys 0x09000000 —
  the qemu-virt profile's UART. The loader matches the
  GOP framebuffer base against board fb-base (infiniti
  0xfc800000); apparently no match, so it fell back to
  qemu-virt (wrong GIC/UART/io window). Our
  board-config defect.
- v38: same image/kernel/bootargs; diagnostic script
  captures the loader log's display/platform lines and
  stops before `oem run` unless platform is infiniti.
  Result: no display line, platform qemu-virt (see v39).


## v37 probe (2026-12-18)
- v36 result: xnuloader t+35s, payload staged, `oem run`
  OKAY; core 5 did not start — "PSCI error 2", same as
  core 7 in v35. Photo markers unchanged (green+3, stage
  6, cyan 4, magenta 16, yellow 3). Kernel never ran.
- Secondary-core PSCI start therefore fails generally,
  not only for prime-core MPIDR mapping.
- v37: same image/kernel, bootargs only — `cpus=6
  bootcpu=0` (kernel on already-running core 0). Result
  pending.

## Repository renamed (2026-12-18)
- Repository renamed from `waliur29/oneplus15-ios` to
  `waliur29/infiniti-darwin`; old links redirect.

## v36 probe (2026-12-18)
- v35 result: payload staged, `oem run` OKAY, but core 7
  never started — "PSCI error 2" (firmware answered -2);
  kernel never ran, no userspace. Photo markers unchanged
  (green+3, stage 6, cyan 4, magenta 16, yellow 3).
- Cause: DTB prime cores are cpu@10000/10100 (MPIDR
  0x10000/0x10100); the loader's core-shift=8 mapping
  computes core 7 as 0x700, invalid — PSCI
  INVALID_PARAMETERS. Our board-config defect.
- v36: same image/kernel, bootargs only — `cpus=6
  bootcpu=5` (core 5 MPIDR 0x500 valid). Result pending.

## v35 probe (2026-12-18)
- v34 result: kernel payload staged, `oem run` OKAY, Darwin
  kernel entered, then early panic "Invalid kernel stack
  pointer" (ESR 0x96000010); cyan 4 (first command), yellow 3
  (transfer). No userspace.
- Board GIC values verified against the phone DTB (redist
  0x17080000, size 0x200000, stride 0x40000): the peridot
  redistributor-size defect is not present.
- v35: same image/kernel, bootargs only — `cpus=8 bootcpu=7`
  instead of `cpus=1`. Result pending.

## v34 probe (2026-12-18)
- v33 result: **USB enumeration proven.** Photo crop-checked:
  green+3, loader stage 6, cyan sub-stage 3 (host connected),
  magenta 15, yellow 10 (connected event); diagnostic rows
  yellow 1 / white 1 / green 1. probe-log: hash OK, canoe,
  unlocked yes, Booting OKAY, **xnuloader fastboot on the PC
  from t+35s to at least t+110s**.
- v34 keeps the proven v33 image and adds the kernel payload
  path: wait for xnuloader, save loader log, stage a
  kernel-only payload (`cpus=1`), `oem run`, capture the log
  for 5 minutes. No ramdisk/system image yet. Result pending.

## v33 probe (2026-12-18)
- v32 result: video (11.2 s) frame-checked — bottom band white 2
  at ~7.5 s, then white 5 (KingMark5) from ~8.5 s to the end;
  KingMark6/7, diagnostic rows and loader never appeared;
  probe-log hash OK, canoe, unlocked yes, Booting OKAY, no
  fastboot/adb to t+90s. Regressed versus v31 (green+3, loader
  stage 6): the stub Clock protocol installed at KingMark5 also
  reaches SPIDxe/HSUartDxe/DisplayDxe, which reference the Clock
  protocol and previously took the LocateProtocol-failed path.
- v33 installs the stub at KingMark6, dispatches UsbConfigDxe
  right after KingMark6, skips CPRDxe dispatch (another Clock
  consumer), and adds orange sub-checkpoints between KingMark5
  and KingMark6. Result on device pending.

## v32 probe (2026-12-18)
- v31 result: photo crop-checked — green+3, loader stage 6,
  cyan 2, magenta 16 cap (NoEvent spin), red exception line, no
  yellow event row, cyan 3 never appeared; probe-log hash OK,
  canoe, unlocked yes, Booting OKAY, no fastboot/adb to t+120s.
  Identical to v26/v30: the allow-all Security arch protocol
  neither regressed nor fixed enumeration.
- Binary/depex trace: UsbConfigDxe references the Clock protocol
  GUID and installs the Qcom USB config protocol (e722b03f,
  UsbInitDxe's only depex; UsbfnDwc3Dxe also references it).
  Stock ClockDxe hangs/gates the display (v27/v28) and no patched
  ClockDxe exists for PLK110, so nothing installs the Clock
  protocol; UsbConfigDxe/UsbInitDxe may never dispatch.
- v32 installs a stub no-op Clock protocol at KingMark5 (before
  the USB drivers) and KingMark7 paints diagnostic rows: blue =
  EFI_USBFN_IO handles, yellow = Qcom USB device handles, white
  1/0 = USB config protocol present, green 1/0 = Clock protocol
  present. Result on device pending.

## v31 probe (2026-12-18)
- v30 result: video (37.0 s) + photo frame-checked — green+3,
  loader stage 6, cyan 2, magenta 16 cap (NoEvent spin), red
  exception line, no yellow event row, cyan 3 never appeared;
  probe-log hash OK, canoe, unlocked yes, Booting OKAY, no
  fastboot/adb to t+130s. Recovered from v29 back to the v26
  position; AcpiTableDxe dispatch neither broke LoadImage nor
  fixed enumeration.
- Depex trace: UsbfnDwc3Dxe needs the Security arch protocol,
  which nothing dispatched installed in v13-v30; stock
  SecurityStubDxe (v29) broke LoadImage via Security2 deferral
  of a NULL-device-path image. v31 installs an allow-all
  Security arch protocol early in KingDiagDxe (no Security2);
  KingMark7 paints white+8 if present. Result on device pending.

## v30 probe (2026-12-18)
- v29 result: video frame-checked — white+7 connecting, cyan+1,
  yellow+2, then magenta+4; green+3 never appeared, so LoadImage
  failed and the loader never ran; no fastboot/adb to t+80s.
  Regressed versus v26 (loader stage 6). Only changes from v26
  were SecurityStubDxe + AcpiTableDxe dispatch; which breaks
  LoadImage is unknown, exact EFI_STATUS not recorded.
- v30 skips SecurityStubDxe dispatch again, keeps AcpiTableDxe
  before UsbConfigDxe, and KingMark7 encodes LoadImage errors
  (magenta+6 SECURITY_VIOLATION, +7 ACCESS_DENIED, +8 other).
  Result on device pending.

## v29 probe (2026-12-18)
- v28 result: video frame-checked — stripes, early-DXE 5 white
  blocks, cyan 8 at ~6 s, bottom white 6 (KingMark6) from ~7 s,
  black from ~13.5 s; KingMark7/loader band never appeared, loader
  never launched. probe-log hash OK, canoe, unlocked yes,
  Booting OKAY, no fastboot/adb to t+70s. Further than v27
  (checkpoint 6 vs 1) but regressed versus v26 (loader stage 6);
  late ClockDxe hangs or gates the display too, which one unknown.
- v29 skips ClockDxe again and fixes a depex chain found by code
  trace: UsbConfigDxe needs the ACPI SDT protocol, but
  AcpiTableDxe was never dispatched, so UsbConfigDxe and
  UsbInitDxe likely never dispatched in v23-v28. v29 dispatches
  AcpiTableDxe before UsbConfigDxe and restores SecurityStubDxe
  (Security arch protocol in UsbfnDwc3Dxe's depex, salami order).
  Result on device pending.

## v28 probe (2026-12-18)
- v27 result: video frame-checked — stripes, early-DXE 5 white
  blocks, cyan 8 (Calibration/Vcs done), white 1, black from
  ~3.5 s; checkpoint 2 never seen, loader never launched.
  probe-log hash OK, canoe, unlocked yes, Booting OKAY, no
  fastboot/adb to t+55s (log ends there). Stock-position ClockDxe
  hangs or gates the display before the loader starts; which one
  is unknown.
- v28 moves ClockDxe dispatch to the end of APRIORI, immediately
  before the KingMark7 loader launch (after SPMI/PMIC, Display,
  UsbInit). Screen may go black after the full marker rows; the
  240 s PC poll is the evidence. Result on device pending.

## v27 probe (2026-12-18)
- v26 result: green+3, loader stage 6, cyan 2, magenta 14 then 16
  (cap: handle_event returned >=32768 times, all NoEvent), no
  yellow event row, red exception line, no cyan 3 host-connected;
  probe-log hash OK, canoe, unlocked yes, Booting OKAY, no
  fastboot/adb for the full 240 s poll. Same place as v25; removing
  host-side USB dispatch did not change the outcome. Exact
  faulting call unknown.
- v27 restores ClockDxe APRIORI dispatch in its stock position
  (skipped since v13 after v12 black screen; hang vs display-clock
  gating never separated) so the DWC3/PHY clocks can come up.
  Screen may go black; the 240 s PC poll is the evidence.
  Result on device pending.

## v26 probe (2026-12-18)
- v25 result: green+3, loader stage 6, cyan 2, magenta 8 (cap:
  handle_event returned >=128 times), red exception line, no cyan 3
  host-connected; no fastboot/adb to t+80s. The USB loop spins on
  NoEvent; exact faulting call unknown.
- v26 stops dispatching host-side Xhci/XhciPciEmulation/UsbBus/
  UsbMassStorage (dual-role DWC3), connects USB handles
  non-recursively, adds a yellow last-USB-event row, re-signals the
  Qcom USB init event while unconnected, and skips the diagnostic
  exception log flush. Result on device pending.

## v25 probe (2026-12-18)
- v24 result: green+3, loader stage 6, no cyan USB sub-stage blocks
  (v23 had cyan 2), red exception line; no fastboot/adb to t+165s.
  Connect-everything regressed; exact faulting call unknown.
- v25 connects only USB function/device protocol handles, removes
  UsbMassStorage/UsbMsd APRIORI dispatch, paints cyan 1 before
  stage 6, magenta 1=USB protocol found, 2=start_ex OK. Result on
  device pending.

## v24 probe (2026-12-17)
- v23 result: green+3, loader stage 6, cyan USB sub-stage 2
  (handle_event returned once), red exception line; no fastboot/adb
  to t+60s. Host-connected (cyan 3) never appeared.
- Suspected cause: driver-binding USB drivers (UsbfnDwc3Dxe) never
  started because KingMark7 launches the loader before BDS
  ConnectController. v24 connects all controllers before launch,
  dispatches UsbMassStorage/UsbMsd, stalls between USB polls, adds
  magenta handle_event count blocks. Result on device pending.

## v23 probe (2026-12-17)
- v22 result: cyan+1, yellow+2, green+3; loader stage 6 (USB
  started) + red exception line at ~9 s; no fastboot/adb to t+115s.
- Root cause: UsbInitDxe in the FV but not in APRIORI, never
  dispatched, USB PHY/controller never initialised. v23 dispatches
  it after UsbDeviceDxe; fault marker is a red line keeping stage
  blocks visible; log flush skipped; cyan USB sub-stages.
  Result on device pending.

## v22 probe (2026-12-17)
- v21 result: green band+3 (StartImage), loader stage 3 (watchdog),
  no stage 4; no fastboot/adb to t+60s.
- Root cause: UEFI memory map had no XNU Payload region at
  0xF0000000, so parse_payload faulted. v22 adds the 64MB
  reservation (redwood reference) + red exception row marker.

## v21 probe (2026-12-17)
- v20 result: cyan band, magenta, repaint white2, green band, black
  ~18.4s; no loader text, no yellow in sampled frames, no USB to t+95s.
- Fix: loader source board.dts gains `loader { fb-base }`; the
  infiniti platform was missing from loader.efi.
- Launch bands held 3s with white stage blocks; loader-internal
  stage markers. Result on device pending.

## v20 probe (2026-12-17)
- v19 result: stayed at white7 (APRIORI end); ReadyToBoot/15s timer
  never visibly launched the loader (video + probe-log, t+110s no
  fastboot/adb). v19's 1s repaint timer could erase the result band.
- v20: synchronous loader launch from KingMark7 entry, result band
  kept (cyan/yellow/green/magenta), FV ReadSection(RAW), launcher
  compatibility check stops if bootloader is locked.
- Repo: fork-friendly README/CONTRIBUTING/templates/CI check,
  easy-use documentation. Result on device pending.

## v19 probe (2026-12-17)
- Embed HackiOS loader.efi in FV; launch at ReadyToBoot, 15s fallback.

## Probe v58 result + v59 all-gates patch (2026-12-20)

- v58 on device: capture 20/20, Apple logo stuck, no lock/Home
  Screen. The relbuf callback is now set (callbackMask 0x2a8) and
  relbuf delivered 2, vsyncDelivered 17940, signal 11 zero -- but
  swapBegin/swapEnd stayed 2, backboardd surfaces 1+3 only,
  SpringBoard/PosterBoard no surfaces, PosterBoard idle.
- Symbolicated CA stack: vsync_callback (QuartzCore 0x1842de028)
  -> IOMFBDisplay::wait_for_relbuf_info (0x1842ddecc) in
  cond_timedwait most of each period, then render_for_time
  (0x184302004) / collect (0x1842e1c80). Disassembly: the deadline
  is presentation + duration compared against server+0x500; below
  it CoreAnimation takes the collect-only path.
- PROVEN BUG (ours): the vsync payload's third value must be the
  frame duration in absolute time; the kernel sent the vsync
  counter, so the duration was ~0 and the deadline gate held every
  commit. Difference vs v55-v58: v55 stopped the type-9 reset spam
  but vsync never delivered; v56 forced the VBL flag (swaps 15,
  backboardd crash on zero callout); v57 delivered vsync on the
  shared port (17937) with relbuf suppressed; v58 set the relbuf
  callback and presentation time. The duration was wrong in all.
- v59 (small hash-verified patch into the v58 folder, same system
  chunks, no auto reboot, RAM-only) fixes and instruments ALL
  frame-commit gates in one test:
  1. Kernel: vsync args[4..5] = period (duration), not counter;
     fb-state send/drop counters per notification type and
     per-pid swapBegin/swapEnd/surfaces; first-4 vsync/relbuf/
     frameInfo payloads logged (fb-payload). Kernel rebuilt exit 0
     (llvm-23 via xnu-clang, 19594616 bytes, sha256
     c76a2067a2bfe2abe9c7678df7a5bb7874f00718a7e01e07d83705adcf066db0).
  2. Bootargs: CA_FORCE_DOUBLE_BUFFERING removed (triple buffering
     bypasses the 2-buffer relbuf pool); ca_vbl=1, metal=0 gpu=0
     gl=0 and the rest unchanged.
  3. libhakios gate59 hooks, address-guarded like vsync27 with
     prologues verified in the local Darwin 27 cache (no guessed
     vtable offsets): wait_for_relbuf_info (display+0x75a0,
     presentation, now; first 8 + every 600), render_for_time and
     collect (counters, server+0x390, display+0x428 bit 12,
     server+0x500 deadline, +0x618, flags 0x61c-61f; summary every
     600 vsync), set_vsync_enabled caller LR. The dylib fits the
     hakios-small extent by stripping local symbols only (-Wl,-x;
     exports identical to v58 plus the new stub symbols), so the
     489-job image needed no rebuild: libhakios 128960 bytes,
     sha256 29f946e37d695ae5dd29d4e338447b9c6c68266f9cb3c08a61f6dd497413e026;
     hakios-small 22216704 bytes, sha256
     7dac6a8551f596153ce63d5beea061f5aaabb062e454dd48978d495261839c45
     (489 jobs verified). Uninstrumented gates: display
     power/backlight (kernel fb-state already reports powerAsk/
     backlight), GetBlock 0x41 contents (unknown, counted in
     fb-state), the Metal road (metal=0 gpu=0 gl=0 unchanged).
  Package infiniti-ramboot-probe-v59-patch-PRIVATE.zip (13650728
  bytes, sha256
  680852093a138c0f397d27c979c94d05e44e8de3ec057438218ed956a32ea3d6);
  apply script hash-verifies every pre-existing file including
  the 9 system chunks, accepts v58 or v59 replaceable files
  (idempotent), refuses on any mismatch.
- Screen expectation: the Apple logo may stay; if the
  duration/deadline gate was the blocker, lock/Home Screen may
  appear. Either way the log proves the blocking gate:
  fb-payload lines, fb-state send/drop and per-pid lines, and
  hakios: gate59 wait_relbuf/render_for_time/collect/summary.
  Device result pending; no flash/wipe.
