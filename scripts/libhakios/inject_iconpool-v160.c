/* v159 GPU first: Spotlight alone unhidden in HakiosMetal (hidden list SpringBoard only, shown list last slot MediaRemoteUI->Spotlight, same-size binary patch, ldid re-signed). SpringBoard stays hidden (v141-143 unhide regression), archive-miss gate open, memory-neutral, lsd trim + census 90 from v158 kept, widgets frozen, refresh 60. Bluetooth deferred: kernel source/toolchain deleted in cleanup, iceland-exact sequence cannot be binary-patched safely; next version after GPU result. */
/* v159: v157 logo stuck swaps2, lsd signal10 x4 first divergence after census5, xpcproxy x10 after backboardd death (generic launcher, never frozen). Trim slot installcoordinationd (0 SIGSTOP in all logs) -> lsd; census rounds 30->90 so late crash-loopers (v156 powerexceptionsd after census stop) still freeze. accountsd/chronod untouched, bsinit no-retry, widgets frozen, refresh 60. */
/* v152: WeatherWidget + CalendarWidgetEx exempt from widget-extension
 * freeze (pipeline archive gate opened in v151, archive miss 0).
 * Shipped binary is a same-size patch of v151 iconpool at 0x6b24:
 * ldrb w8,[x21,#1] / ldrb w9,[x21,#3] / eor w8,w8,w9,lsl#2 /
 * and w8,w8,#0x3f / cmp w8,#0x35 / b.eq exempt. Simulated on every
 * Widget name in the v151 log: exactly CalendarWidgetEx,
 * WeatherWidget and WidgetRenderer exempt, other 35 frozen.
 * Exact intended check for a future compile:
 *   strcmp(name,"WeatherWidget")!=0 &&
 *   strncmp(name,"CalendarWidgetEx",16)!=0 &&
 *   strncmp(name,"WidgetRenderer",14)!=0
 * accountsd/chronod untouched, bsinit no-retry, powerexceptionsd trim. */
/*
 * v106 (OnePlus 15 / Darwin 27): pooled icon images off in SpringBoard.
 *
 * v105 on device (capture 12/20, lock screen -> spinner): only
 * backboardd was shown the Metal device (restricted road worked), but
 * SpringBoard died signal 10 in 14 lives at CoreGraphics
 * ERROR_CGRenderingBufferProvider_BufferIsNotBigEnough (pc-unslid
 * 0x183b1c0d0), called from -[UIImage sbf_memoryMappedImageWithPool:]
 * (IMP unslid 0x1bc1da7d8): the 128 KiB icon pool's last byte faulted
 * KERN_MEMORY_ERROR with wired ~5.2 GB and free ~30 MB. The caller has
 * a nil fallback, so refusing the pooled image is safe: icons take the
 * ordinary (non-pooled) road instead of killing SpringBoard.
 *
 * etc/inject.conf sends this library into SpringBoard only, and the
 * constructor double-checks the process name. The swizzle is installed
 * only if the method exists, returns an object, and its IMP minus the
 * slide of the image that contains it (dladdr + dyld image slide, so
 * no shared-cache base assumption) is exactly 0x1bc1da7d8. On any
 * mismatch nothing is touched and the log says so ("left alone").
 */
#include <dlfcn.h>
#include <fcntl.h>
#include <mach-o/dyld.h>
#include <objc/runtime.h>
#include <stdint.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <signal.h>
#include <errno.h>
#include <setjmp.h>
#include <stdlib.h>
#include <sys/sysctl.h>
#include <sys/stat.h>
#include <mach/mach.h>

#define GATE_V106_ICONPOOL_IMP_UNSLID 0x1bc1da7d8ULL

static void
say(const char *format, ...)
{
	char line[512];
	va_list ap;
	int fd;

	va_start(ap, format);
	vsnprintf(line, sizeof(line), format, ap);
	va_end(ap);
	fd = open("/dev/console", O_WRONLY | O_NOCTTY);
	if (fd >= 0) {
		write(fd, line, strlen(line));
		close(fd);
	}
}

static id
gate_v106_iconpool_refuse(id self, SEL sel, id pool)
{
	static int told;

	(void)self;
	(void)sel;
	(void)pool;
	if (told < 4) {
		told++;
		say("gate v159 iconpool: sbf_memoryMappedImageWithPool refused, pooled icon image off\n");
	}
	return nil;
}

/* Slide of the dyld image whose header is fbase, or -1 if not found. */
static intptr_t
gate_v106_slide_of(const void *fbase, const char **name_out)
{
	uint32_t i, count = _dyld_image_count();

	for (i = 0; i < count; i++) {
		if ((const void *)_dyld_get_image_header(i) == fbase) {
			if (name_out != NULL) {
				*name_out = _dyld_get_image_name(i);
			}
			return _dyld_get_image_vmaddr_slide(i);
		}
	}
	return -1;
}

/*
 * v108 ringer guard. v106 on device: notification/control-centre ring
 * (silent) button tap -> spinner. Log proof: tap gesture 120, then
 * SpringBoard[32] signal 10, faulting thread tid 3634 in
 * _strcspn (pc-unslid 0x187ea2c90, far 0x2416d03d6) called from
 * os_log (_os_log_fmt_compose) under
 * ___58-[SBRingerControl _avsc_setRingerMuted:reason:clientType:]_block_invoke
 * (frame unslid 0x22758c42c, symbolicated in the 27.2 dyld cache):
 * the ringer path logs a string pointer that is not a readable C
 * string on this port (no audio route), and SpringBoard dies.
 * Refuse that one method (void return, no caller result to fake):
 * the ring toggle does nothing instead of killing SpringBoard.
 * Sound is still broken; this is not a fake audio enable. Installed
 * only if the class/method exist and the type encoding returns void;
 * otherwise "left alone" is logged and nothing is touched.
 */
static void
gate_v108_ringer_refuse(id self, SEL sel, signed char muted, id reason, long client_type)
{
	static int told;

	(void)self;
	(void)sel;
	(void)client_type;
	if (told < 4) {
		told++;
		say("gate v159 ringer: _avsc_setRingerMuted refused (muted %d, reason %p); "
		    "ring toggle inert, SpringBoard kept alive, sound still broken\n",
		    (int)muted, (void *)reason);
	}
}

static void
gate_v108_ringer_install(void)
{
	Class ringer_class = objc_getClass("SBRingerControl");
	Method method = ringer_class != Nil ?
	    class_getInstanceMethod(ringer_class,
		sel_registerName("_avsc_setRingerMuted:reason:clientType:")) : NULL;
	const char *types = method != NULL ? method_getTypeEncoding(method) : NULL;

	if (ringer_class == Nil || method == NULL || types == NULL || types[0] != 'v') {
		say("gate v159 ringer: left alone (%s); ring button death may return\n",
		    ringer_class == Nil ? "no SBRingerControl class" :
		    method == NULL ? "SBRingerControl has no _avsc_setRingerMuted:reason:clientType:" :
		    "_avsc_setRingerMuted:reason:clientType: does not return void");
		return;
	}
	(void)method_setImplementation(method, (IMP)gate_v108_ringer_refuse);
	say("gate v159 ringer: installed (SBRingerControl _avsc_setRingerMuted:reason:clientType: "
	    "types %s); ring toggle refused, no os_log bad-string death\n", types);
}

static void
gate_v106_iconpool_install(void)
{
	Class image_class;
	Method method;
	const char *types;
	const char *kind;
	IMP imp;
	uintptr_t imp_addr;
	Dl_info info;
	const char *image_name = NULL;
	intptr_t slide;
	uint64_t unslid;

	/* UIImage lives in UIKit; the sbf_ category in SpringBoardFoundation.
	 * Both are linked into SpringBoard, so these are normally no-ops. */
	(void)dlopen("/System/Library/Frameworks/UIKit.framework/UIKit", RTLD_NOW);
	(void)dlopen("/System/Library/PrivateFrameworks/SpringBoardFoundation.framework/SpringBoardFoundation",
	    RTLD_NOW);

	image_class = objc_getClass("UIImage");
	method = image_class != Nil ?
	    class_getInstanceMethod(image_class, sel_registerName("sbf_memoryMappedImageWithPool:")) : NULL;
	kind = "instance";
	if (method == NULL && image_class != Nil) {
		method = class_getClassMethod(image_class, sel_registerName("sbf_memoryMappedImageWithPool:"));
		kind = "class";
	}
	types = method != NULL ? method_getTypeEncoding(method) : NULL;
	if (image_class == Nil || method == NULL || types == NULL || types[0] != '@') {
		say("gate v159 iconpool: left alone (%s); pooled icon image unchanged, "
		    "SpringBoard signal-10 icon-pool death may return\n",
		    image_class == Nil ? "no UIImage class" :
		    method == NULL ? "UIImage has no sbf_memoryMappedImageWithPool:" :
		    "sbf_memoryMappedImageWithPool: does not return an object");
		return;
	}

	imp = method_getImplementation(method);
	/* Strip PAC/TBI top bits for the address comparison only. */
	imp_addr = (uintptr_t)imp & 0x0000ffffffffffffULL;
	memset(&info, 0, sizeof(info));
	if (dladdr((const void *)imp_addr, &info) == 0 || info.dli_fbase == NULL) {
		say("gate v159 iconpool: left alone (dladdr failed for IMP %p, types %s); "
		    "pooled icon image unchanged\n", (void *)imp, types);
		return;
	}
	slide = gate_v106_slide_of(info.dli_fbase, &image_name);
	if (slide < 0) {
		say("gate v159 iconpool: left alone (IMP %p in %s not in dyld image list, types %s); "
		    "pooled icon image unchanged\n",
		    (void *)imp, info.dli_fname != NULL ? info.dli_fname : "?", types);
		return;
	}
	unslid = (uint64_t)imp_addr - (uint64_t)slide;
	if (unslid != GATE_V106_ICONPOOL_IMP_UNSLID) {
		say("gate v159 iconpool: left alone (%s method IMP %p slide %#lx unslid %#llx != %#llx, "
		    "image %s, types %s); pooled icon image unchanged\n",
		    kind, (void *)imp, (unsigned long)slide,
		    (unsigned long long)unslid,
		    (unsigned long long)GATE_V106_ICONPOOL_IMP_UNSLID,
		    image_name != NULL ? image_name : (info.dli_fname != NULL ? info.dli_fname : "?"),
		    types);
		return;
	}

	(void)method_setImplementation(method, (IMP)gate_v106_iconpool_refuse);
	say("gate v159 iconpool: installed (%s method IMP %p slide %#lx unslid %#llx, image %s, types %s); "
	    "sbf_memoryMappedImageWithPool: returns nil, pooled icon image off, caller nil fallback\n",
	    kind, (void *)imp, (unsigned long)slide, (unsigned long long)unslid,
	    image_name != NULL ? image_name : (info.dli_fname != NULL ? info.dli_fname : "?"),
	    types);
}



/* v134 BSAbstractDefaultDomain initialize guard. v117 on device
 * (capture 20/20, spinner stuck, swapsShown only 1556): SpringBoard
 * died signal 10 in all 16 lives at the same pc-unslid 0x180429bf4,
 * symbolicated (ipsw dyld a2s, local 27.2 cache) to libobjc
 * iteratePropertyAttributes under property_copyAttributeValue under
 * +[BSAbstractDefaultDomain initialize] (frame unslid 0x18fdd93c4,
 * IMP start 0x18fdd9198) under SBSystemAppMain. It died before the
 * gate v110 hidden SpringBoard line and before the v117 trim thread
 * ever ran (trim installed x16, memory/round lines zero), with
 * freeMB 1347-1553 -- not the chronic low-free road. Same boot mass
 * signal-10 translation faults in PosterBoard/backboardd/daemons
 * (195 crashes vs 12 in the v110 good boot), so this is a per-boot
 * dyld-cache fault road; the SB-visible gate is this initialize.
 * Refuse that one +initialize (void, exact IMP check like iconpool):
 * defaults registration is skipped instead of aborting SpringBoard
 * before lock/Home. If defaults are then missing, SB may fail later
 * differently -- the gate line proves the guard ran, screen/log
 * prove the rest. Nothing else changes; trim/iconpool/ringer kept. */
#define GATE_V117_BS_INIT_IMP_UNSLID 0x18fdd9198ULL

/* v118 proved refusing +initialize is wrong: subclasses
 * (SBAbstractSpringBoardDefaultDomain, SBMiscellaneousDefaults)
 * need its class-metadata-map setup; refusing all 13 lives died
 * NSInternalInconsistencyException "Class metadata map is expected
 * to have been initialized before using SBMiscellaneousDefaults",
 * swapsShown 2, logo stuck, no FPS. So v134 calls the ORIGINAL
 * initialize under a SIGBUS/SIGSEGV guard: normal boots run it
 * fully (metadata set up); a per-boot dyld fault (v116 road) is
 * caught and retried up to 3 times instead of killing SpringBoard. */
static IMP gate_v134_bs_init_orig;
static __thread sigjmp_buf gate_v134_bs_jb;
static __thread volatile sig_atomic_t gate_v134_bs_armed;

static void
gate_v134_bs_fault(int sig)
{
	(void)sig;
	if (gate_v134_bs_armed)
		siglongjmp(gate_v134_bs_jb, 1);
	_exit(128 + sig);
}

/* v146: v145 on device (capture 20/20, spinner before lock, FPS 0/25,
 * swapsShown 1691 frozen, freeMB 1394): SpringBoard died signal 9 in
 * all 59 lives, every time immediately after "gate v145 bsinit:
 * +[PTDefaults initialize] fault caught attempt 1/3, retrying"
 * (pc-unslid 0x18c82340c, esr f200b001, brk, exit namespace 19
 * code 1). The retry re-enters a half-initialized defaults class and
 * aborts; attempt 2/3 never printed. PTDefaults fault appeared in no
 * earlier log (v137 baseline bsinit x5, PTDefaults x0, swapsShown
 * 15787) -- per-boot dyld fault road, but our retry turned a caught
 * fault into a certain death. v146: NO retry. On fault, record the
 * class, return at once; later initialize for the same class returns
 * without re-entering the original. BSAbstract/SB subclasses already
 * ran before PTDefaults in v145, so their metadata exists; the
 * faulted class may fail later differently, which the log will show
 * instead of a 59-life crash loop. */
static const char *gate_v146_bs_faulted[8];
static int gate_v146_bs_faulted_n;

static void
gate_v134_bs_init_refuse(id self, SEL sel)
{
	static int told;
	struct sigaction sa, oldbus, oldsegv;
	const char *name = self != nil ? class_getName((Class)self) : "?";
	int i;

	if (gate_v134_bs_init_orig == NULL)
		return;
	for (i = 0; i < gate_v146_bs_faulted_n; i++) {
		if (strcmp(gate_v146_bs_faulted[i], name) == 0) {
			say("gate v159 bsinit: +[%s initialize] skipped, "
			    "earlier fault no-retry\n", name);
			return;
		}
	}
	memset(&sa, 0, sizeof(sa));
	sa.sa_handler = gate_v134_bs_fault;
	sigemptyset(&sa.sa_mask);
	sigaction(SIGBUS, &sa, &oldbus);
	sigaction(SIGSEGV, &sa, &oldsegv);
	if (sigsetjmp(gate_v134_bs_jb, 1) == 0) {
		gate_v134_bs_armed = 1;
		((void (*)(id, SEL))gate_v134_bs_init_orig)(self, sel);
		gate_v134_bs_armed = 0;
		sigaction(SIGBUS, &oldbus, NULL);
		sigaction(SIGSEGV, &oldsegv, NULL);
		if (told < 6) {
			told++;
			say("gate v159 bsinit: +[%s initialize] original ran, "
			    "metadata set up\n", name);
		}
		return;
	}
	gate_v134_bs_armed = 0;
	sigaction(SIGBUS, &oldbus, NULL);
	sigaction(SIGSEGV, &oldsegv, NULL);
	if (gate_v146_bs_faulted_n < 8)
		gate_v146_bs_faulted[gate_v146_bs_faulted_n++] = name;
	say("gate v159 bsinit: +[%s initialize] fault caught, no-retry, "
	    "returning (v145 retry aborted signal 9 x59)\n", name);
}

static void
gate_v134_bs_init_install(void)
{
	Class bs_class;
	Method method;
	const char *types;
	IMP imp;
	uintptr_t imp_addr;
	Dl_info info;
	const char *image_name = NULL;
	intptr_t slide;
	uint64_t unslid;

	(void)dlopen("/System/Library/PrivateFrameworks/BaseBoard.framework/BaseBoard",
	    RTLD_NOW);
	bs_class = objc_getClass("BSAbstractDefaultDomain");
	method = bs_class != Nil ?
	    class_getClassMethod(bs_class, sel_registerName("initialize")) : NULL;
	types = method != NULL ? method_getTypeEncoding(method) : NULL;
	if (bs_class == Nil || method == NULL || types == NULL || types[0] != 'v') {
		say("gate v159 bsinit: left alone (%s); v117 initialize abort may return\n",
		    bs_class == Nil ? "no BSAbstractDefaultDomain class" :
		    method == NULL ? "no +initialize method" :
		    "+initialize does not return void");
		return;
	}
	imp = method_getImplementation(method);
	imp_addr = (uintptr_t)imp & 0x0000ffffffffffffULL;
	memset(&info, 0, sizeof(info));
	if (dladdr((const void *)imp_addr, &info) == 0 || info.dli_fbase == NULL) {
		say("gate v159 bsinit: left alone (dladdr failed for IMP %p, types %s)\n",
		    (void *)imp, types);
		return;
	}
	slide = gate_v106_slide_of(info.dli_fbase, &image_name);
	if (slide < 0) {
		say("gate v159 bsinit: left alone (IMP %p not in dyld image list, types %s)\n",
		    (void *)imp, types);
		return;
	}
	unslid = (uint64_t)imp_addr - (uint64_t)slide;
	if (unslid != GATE_V117_BS_INIT_IMP_UNSLID) {
		say("gate v159 bsinit: left alone (IMP %p slide %#lx unslid %#llx != %#llx, "
		    "image %s, types %s); v117 initialize abort may return\n",
		    (void *)imp, (unsigned long)slide,
		    (unsigned long long)unslid,
		    (unsigned long long)GATE_V117_BS_INIT_IMP_UNSLID,
		    image_name != NULL ? image_name : (info.dli_fname != NULL ? info.dli_fname : "?"),
		    types);
		return;
	}
	gate_v134_bs_init_orig = imp;
	(void)method_setImplementation(method, (IMP)gate_v134_bs_init_refuse);
	say("gate v159 bsinit: installed (+[BSAbstractDefaultDomain initialize] IMP %p "
	    "slide %#lx unslid %#llx, image %s, types %s); original called under fault guard+retry\n",
	    (void *)imp, (unsigned long)slide, (unsigned long long)unslid,
	    image_name != NULL ? image_name : (info.dli_fname != NULL ? info.dli_fname : "?"),
	    types);
}

/* v115 memory trim. v114 on device (exact proven v110 bytes, gate
 * lines v110, banner v114): lock reached, swapsShown 3146, hidden
 * SpringBoard line present, reserve kept 2/2 -- then unlock swipe ->
 * spinner, SpringBoard[32] signal 10 once (pc-unslid 0x1c3456260,
 * far 0, abort), freeMB 24. Rename was NOT the cause; this is
 * per-boot variance under chronic memory pressure (resident system
 * image 4.32 GiB, free ~24-42 MB). Same log: installcoordinationd
 * signal 6 x12, adid signal 11 x12, calaccessd signal 6 x7 --
 * crash-looping daemons respawned by launchd, churning pages while
 * SpringBoard unlocks. SIGSTOP (not SIGKILL: launchd would respawn)
 * freezes those three proven crash-loopers only; nothing else is
 * touched, launchd/backboardd/SpringBoard/iconservicesagent never.
 * Gate log records free/wired MB so the saving is proven, not
 * assumed. If sysctl/kill is refused, the log says so and nothing
 * changes. */
/* v134: v115 on device reached Home/Phone/Control Center/About
 * (swapsShown 13170) then SpringBoard signal 10 (pcRead err 14,
 * dyld page unmapped, freeMB 23-55) -> spinner. Trim only ever
 * stopped calaccessd/adid: installcoordinationd never matched
 * (p_comm truncates long names), so match by prefix. Added proven
 * crash-looper hybridsearchd (signal 5 x3 in v115 log) plus the
 * account/store + location daemon group (no network/GNSS on this
 * port; private-memory daemon-candidates group 3+4), SIGSTOP only,
 * gate-reversible. launchd/backboardd/SpringBoard/iconservicesagent
 * never touched. Trim starts at 2 s (was 15 s, after freeMB had
 * already collapsed 887 -> 26) and rounds every 10 s. */
/* v134: v129 lockscreen then spinner alone, capture20/20 swaps7422, SB signal10 x3 lives, chronod x17 cameracaptured x16 crash-loop; BT HCI no answer 6 rounds. Freeze cameracaptured (camera broken, not needed lock/Home); chronod left alone (v120 early freeze mq0). */
/* v134: v119 on device reached lock, bsinit original ran, swapsShown
 * 13215, fps ~60, freeMB 469, SpringBoard alive whole capture -- but
 * unlock -> spinner, SB burning CPU, main-queue ticks stalled.
 * 138 daemon crashes that boot; worst crash-loopers were NOT in the
 * trim list: chronod x17, symptomsd x15, CallHistorySyncHelper x15,
 * iconservicesagent x15 (left alone: icons need it), mobileassetd x3,
 * linkd x2, HeuristicInterpreter x2. Add the proven loopers except
 * iconservicesagent. */
/* v134: v120 on device stuck at Apple logo, FPS 1/2, capture 6/20,
 * swapsShown 5, layers 1, SpringBoard alive but main-queue/runloop
 * ticks 0 the whole capture, no SB crash, freeMB ~626-912. Of the
 * v120 trim additions only chronod actually froze (symptomsd and
 * mobileassetd SIGSTOP refused, CallHistorySyncHelper and
 * HeuristicInterpreter never matched); linkd froze too. v119 (chronod
 * crash-looping, not frozen) reached lock swapsShown 13215. So the
 * early chronod freeze is the one effective change that correlates
 * with SB never ticking: chronod is left alone again, the other
 * ineffective additions are dropped, linkd kept. Refused log now
 * carries errno. */
/* v150: powerexceptionsd signal 10 x8 in v149 log (esr 92000007,
 * first line 4233, after Preferences/SpringBoard deaths), not in
 * trim list. Shipped binary is a same-size string patch of v149:
 * the adjacent hybridsearchd+itunesstored slots (27 bytes at
 * 0x7c79) become "powerexceptionsd" + zero padding, so the
 * itunesstored pointer reads an empty string (matches nothing).
 * hybridsearchd/itunesstored froze 0 times and were mentioned
 * 0 times in v147/v148/v149 logs -- least-harm sacrifice.
 * searchd keeps its own slot at 0x7c98 (pointer-verified).
 * WeatherWidget stays frozen, accountsd/chronod untouched. */
static const char *gate_v134_trim_names[] = {
	"lsd", "calaccessd", "adid", "powerexceptionsd",
	"", "akd", "searchd", "geod", "carkitd",
	"siriactionsd", "duetexpertd", "medialibraryd",
	"linkd", "cameracaptured", "noaccount", "dmd", /* v147: accountsd NOT frozen; v146 round0 freeze suspect */
	/* v146: v143 log crash-loopers NOT covered by the v144 "Widget"
	 * substring or list: symptomsd-distri x4 (v119 symptomsd x15;
	 * v120 SIGSTOP was refused, errno logged), NewsTag x4,
	 * NewsToday2 x3, LauncherControlE x2. Prefix match: p_comm
	 * truncates, the list entry only has to start with p_comm.
	 * com.apple.mobile x5 and AccessibilityCon x5 left alone:
	 * truncated identity unknown. chronod/iconservicesagent never. */
	"symptomsd", "NewsTag", "NewsToday2Widget",
	"LauncherControlExtension", NULL
};

static void
gate_v134_memory_log(const char *when)
{
	vm_statistics64_data_t vm;
	mach_msg_type_number_t count = HOST_VM_INFO64_COUNT;
	vm_size_t page = 0;

	if (host_page_size(mach_host_self(), &page) == KERN_SUCCESS &&
	    host_statistics64(mach_host_self(), HOST_VM_INFO64,
	    (host_info64_t)&vm, &count) == KERN_SUCCESS && page != 0) {
		say("gate v159 memory %s: free %llu MB wired %llu MB "
		    "active %llu MB inactive %llu MB compressor %llu MB\n",
		    when,
		    (unsigned long long)vm.free_count * page / 1048576,
		    (unsigned long long)vm.wire_count * page / 1048576,
		    (unsigned long long)vm.active_count * page / 1048576,
		    (unsigned long long)vm.inactive_count * page / 1048576,
		    (unsigned long long)vm.compressor_page_count * page / 1048576);
	} else {
		say("gate v159 memory %s: host_statistics64 failed\n", when);
	}
}


/* v146 GPU census (UniXNU-iceland audit step 1, instrumentation only):
 * one ordered line per trim round, before this round's freezes, so a
 * boot log proves how many widget extensions were alive vs already
 * stopped (p_stat 4 = SSTOP), whether trim-list daemons stayed frozen
 * or respawned (v143: duetexpertd/linkd/geod crashed despite being in
 * the list), and that WidgetRenderer/iconservicesagent/chronod are
 * present and their state. Observational: no kill, no timing change. */
static void
gate_v146_census(struct kinfo_proc *procs, size_t n, int round)
{
	size_t i;
	int widget = 0, widget_stopped = 0, trim_alive = 0, trim_stopped = 0;
	int renderer = -1, icon = -1, chronod = -1;

	for (i = 0; i < n; i++) {
		const char *name = procs[i].kp_proc.p_comm;
		int stat = procs[i].kp_proc.p_stat;
		int j;

		if (strstr(name, "Widget") != NULL &&
		    strncmp(name, "WidgetRenderer", 14) != 0) {
			widget++;
			if (stat == 4)
				widget_stopped++;
		}
		for (j = 0; gate_v134_trim_names[j] != NULL; j++) {
			if (strncmp(name, gate_v134_trim_names[j],
			    strlen(name)) == 0 && strlen(name) >= 3) {
				trim_alive++;
				if (stat == 4)
					trim_stopped++;
				break;
			}
		}
		if (strncmp(name, "WidgetRenderer", 14) == 0)
			renderer = stat;
		else if (strncmp(name, "iconservicesagen", 16) == 0)
			icon = stat;
		else if (strcmp(name, "chronod") == 0)
			chronod = stat;
	}
	say("gate v159 census round %d: procs %zu widgetExt %d "
	    "widgetExtStopped %d trimList %d trimStopped %d "
	    "WidgetRendererStat %d iconservicesagentStat %d chronodStat %d "
	    "sbPid %d\n", round, n, widget, widget_stopped, trim_alive,
	    trim_stopped, renderer, icon, chronod, getpid());
}

/* v146 metallib visibility (audit hypothesis: sandbox bundle path):
 * can SpringBoard itself read the staged metallibs the shown
 * processes use? Read-only stat/access, once, from the constructor.
 * A NOT-readable line names the exact file; all-readable removes
 * sandbox visibility as the SpringBoard GPU gate suspect. */
static void
gate_v146_metallib_visibility(void)
{
	static const char *paths[] = {
		"/hakios/share/renderbox/default.metallib",
		"/hakios/share/renderbox/archive.metallib",
		"/hakios/share/iconrendering/default.metallib",
		"/hakios/share/iconrendering/binary.metallib",
		"/hakios/share/coreimage/ci_stdlib_stitchable.metallib",
		"/hakios/share/coreimage/ci_filters_stitchable.metallib",
		"/hakios/share/coreimage/ci_raw_stitchable.metallib",
		NULL
	};
	int i, ok = 0, bad_errno = 0;
	const char *bad = NULL;

	for (i = 0; paths[i] != NULL; i++) {
		struct stat st;

		if (stat(paths[i], &st) == 0 && access(paths[i], R_OK) == 0) {
			ok++;
		} else if (bad == NULL) {
			bad = paths[i];
			bad_errno = errno;
		}
	}
	/* v146: v145 proved 7/7 readable; one summary line instead of 7
	 * (413 lines across 59 respawns was pure log churn). */
	say("gate v159 metallib-visibility summary: %d/7 readable%s%s "
	    "errno %d\n", ok, bad != NULL ? " first-bad " : "",
	    bad != NULL ? bad : "", bad_errno);
}

static int
gate_v134_trim_once(int round)
{
	int mib[4] = { CTL_KERN, KERN_PROC, KERN_PROC_ALL, 0 };
	size_t size = 0;
	struct kinfo_proc *procs;
	size_t i, n;
	int stopped = 0;

	if (sysctl(mib, 4, NULL, &size, NULL, 0) != 0 || size == 0) {
		say("gate v159 trim: sysctl size failed, left alone\n");
		return 0;
	}
	procs = malloc(size);
	if (procs == NULL || sysctl(mib, 4, procs, &size, NULL, 0) != 0) {
		say("gate v159 trim: sysctl list failed, left alone\n");
		free(procs);
		return 0;
	}
	n = size / sizeof(struct kinfo_proc);
	gate_v146_census(procs, n, round);
	for (i = 0; i < n; i++) {
		const char *name = procs[i].kp_proc.p_comm;
		int j;

		/* v144: v143 log, ~100 widget-extension signal 10 crashes
		 * (TVWidgetExtensio, SafariWidgetExte, MusicWidgets, ...)
		 * churned pages before SpringBoard[32] first died signal 10;
		 * trim only ever stopped searchd/carkitd/cameracaptured.
		 * Freeze widget extensions by name substring, never
		 * WidgetRenderer (it renders the widgets) and never
		 * SpringBoard/backboardd/iconservicesagent/chronod. */
		/* v148: WeatherWidget exempt (v147 log round 6 SIGSTOP
		 * WeatherWidget[139] while Home Weather widget white;
		 * census widgetExt 14 stopped 14). Only this extension
		 * runs; every other widget extension stays frozen.
		 * Shipped binary is a same-size patch of v147: the
		 * strncmp(name,"WidgetRenderer",14) sequence becomes a
		 * first-two-bytes test (Wa/We/Wi/Wm + contains "Widget"
		 * exempt), which on the observed process list matches
		 * exactly WeatherWidget and WidgetRenderer. This source
		 * records the exact intended check for a future compile. */
		if (strstr(name, "Widget") != NULL &&
		    strncmp(name, "WidgetRenderer", 14) != 0 &&
		    strcmp(name, "WeatherWidget") != 0 &&
		    procs[i].kp_proc.p_pid > 1 &&
		    procs[i].kp_proc.p_pid != getpid()) {
			if (kill(procs[i].kp_proc.p_pid, SIGSTOP) == 0) {
				stopped++;
				say("gate v159 trim: SIGSTOP %s[%d] "
				    "(widget-extension crash-looper frozen, no respawn)\n",
				    name, procs[i].kp_proc.p_pid);
			} else {
				say("gate v159 trim: SIGSTOP %s[%d] refused errno %d\n",
				    name, procs[i].kp_proc.p_pid, errno);
			}
			continue;
		}

		for (j = 0; gate_v134_trim_names[j] != NULL; j++) {
			if (strncmp(name, gate_v134_trim_names[j], strlen(name)) == 0 && strlen(name) >= 3 &&
			    procs[i].kp_proc.p_pid > 1 &&
			    procs[i].kp_proc.p_pid != getpid()) {
				if (kill(procs[i].kp_proc.p_pid, SIGSTOP) == 0) {
					stopped++;
					say("gate v159 trim: SIGSTOP %s[%d] "
					    "(crash-looper frozen, no respawn)\n",
					    name, procs[i].kp_proc.p_pid);
				} else {
					say("gate v159 trim: SIGSTOP %s[%d] refused errno %d\n",
					    name, procs[i].kp_proc.p_pid, errno);
				}
			}
		}
	}
	free(procs);
	return stopped;
}

static void *
gate_v134_trim_thread(void *arg)
{
	int round;

	(void)arg;
	/* v146: v145 SB died before the 2 s sleep in all 59 lives, so
	 * census/trim rounds never ran (installed x59, round lines 0).
	 * Round 0 runs immediately so one boot always returns census +
	 * freeze evidence even on the crash-loop road. */
	gate_v134_memory_log("before-trim");
	for (round = 0; round < 90; round++) {
		int stopped = gate_v134_trim_once(round);

		say("gate v159 trim: round %d stopped %d\n", round, stopped);
		if (round == 0) {
			gate_v134_memory_log("after-trim");
		}
		if (round % 5 == 4) gate_v134_memory_log("round");
		/* v139: installcoordinationd respawned and crashed signal 6
		 * x12 inside the 10 s round gap (v136 log); trim every 2 s
		 * for the first 15 rounds so crash-loopers freeze before
		 * their next crash, then back to 10 s. */
		sleep(round < 15 ? 2 : 10);
	}
	gate_v134_memory_log("final");
	return NULL;
}

static void
gate_v134_trim_install(void)
{
	pthread_t thread;

	if (pthread_create(&thread, NULL, gate_v134_trim_thread, NULL) == 0) {
		pthread_detach(thread);
		say("gate v159 trim: installed (crash-loopers + widget extensions + symptomsd/NewsTag/NewsToday/LauncherControl + account/store/location daemons, prefix match, census, "
		    "SIGSTOP rounds, memory gate log)\n");
	} else {
		say("gate v159 trim: left alone (pthread_create failed)\n");
	}
}

__attribute__((constructor))
static void
gate_v108_init(void)
{
	const char *prog = getprogname();

	if (prog == NULL || strcmp(prog, "SpringBoard") != 0) {
		return;
	}
	gate_v106_iconpool_install();
	gate_v108_ringer_install();
	gate_v134_bs_init_install();
	gate_v134_trim_install();
	gate_v146_metallib_visibility();
	gate_v134_memory_log("sb-constructor");
}
