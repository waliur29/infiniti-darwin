/*
 * A Synaptics TCM touch screen on SPI (the S3910 of the OnePlus 15, board feature "touch-synaptics").
 * Wiring is the board file's touch { }: the serial engine, its clocks and votes, the bus pins,
 * interrupt (low: a report waits), reset (low: in reset) and the I/O supply's RPMh name.
 * The analog supply of the first phone is a PMIC GPIO (pmh0110 gpio9, DTB enable2v8_gpio /
 * synaptics,avdd-gpio, pinctrl state ts_gpio_avdd_on: normal, output high, power-source 1,
 * drive-strength 2). v80 proved the I/O supply vote (L4B_E0, 1800 mV) yet the controller still
 * never answered, so v81 switches AVDD on over SPMI and logs every step (gate: avdd).
 * v82: v81 panicked in _strcmp from avdd_read - a successful SPMI read returns NULL and
 * the retry check strcmp()ed it. Both retry loops now NULL-check first (camera.c/torch.c).
 *
 * Protocol (Synaptics TouchComm, as the vendor and mainline TCM drivers have it): a command is
 * [cmd, length_lo, length_hi, payload...] written over SPI mode 0; a message is read back as
 * [0xa5, code, length_lo, length_hi, payload..., 0x5a padding]. Code <= 0x0f is a status,
 * 0x10 identify, 0x11 a touch report. Two report layouts are decoded: the custom 10x5-byte
 * report of board/synaptics_report.h (Ace 6T reference) and the default report (a frame-rate
 * byte, then 11 bytes a point: index/classification, 12-bit x and y, z and widths).
 * No firmware is uploaded and no bootloader command is sent; RUN_APPLICATION_FIRMWARE only asks
 * the installed application to start, as the reference drivers do.
 *
 * Transport: the GENI serial engine in FIFO mode (board/geni_spi.h, as board/fts.c) when its
 * clocks come up and the pins are found muxed to it; otherwise SPI mode 0 by hand on the same
 * pins (the chip's data-out pin is only read, never driven). Every gate logs a "synaptics:"
 * marker so one run shows which link failed: supplies, clocks, engine, pins, reset, identify,
 * application info, report enable, first report, touches posted to /dev/hakios-touch.
 *
 * v84: v83 proved AVDD switched (6 writes read back) and the L4B_E0 vote (1800 mV), clocks
 * and the GENI engine OK, yet identify got no answer on GENI or bitbang and every raw byte
 * was 0x00. One run now checks every remaining link together: reads clock out 0xff dummy
 * bytes (the reference syna_spi_read fills 0xff; v77-v83 sent 0x00), the SPI pins keep the
 * as-found cfg bit 11 (firmware left all four at 0x801; gpio_configure cleared it - on this
 * TLMM that bit is the input path's enable candidate, unproven), MISO/IRQ pull probes say
 * whether the controller drives those lines at all, identify is also tried as command 0x02
 * and after a long reset (20/200 ms), and if all that fails the AVDD VIN is put back to the
 * as-found value (2, not the DT power-source 1) for one identify retry, then restored.
 * v85: v84 proved the bitbang fallback never drove the bus - bitbang_init configured
 * CLK and MOSI with output=false (cfg 0x800, no CFG_OUTPUT bit 9; only CS was 0xa00),
 * unlike board/fts.c and board/goodix.c which gpio_output() both. gpio_set() only
 * writes the level register, so no clock or data ever reached the controller on the
 * fallback path. CLK/MOSI/CS are outputs now (cfg 0xa00), MISO stays an input, and
 * the GENI mux likewise sets output on MOSI/CLK/CS. v84 also: MISO pull-up/down both
 * read 0 (driven/stuck low), IRQ both read 1 (driven high), messages 0; SpringBoard
 * crashed signal 10 four times (spinner) then stayed up (5th life, swap 12670).
 * v87: the real gate. Linux pinctrl-kaanapali: egpio_present=11, egpio_enable=12,
 * oe_bit=9. The SPI pins are remote-owned eGPIO pins: as found cfg 0x801 (bit 11
 * present=1, bit 12 enable=0), and every config since (GENI 0xa44/0x844, bitbang
 * 0xa00/0x800) kept bit 12 clear, so CLK/MOSI/CS/MISO never reached the pad at
 * all - output enable alone could not fix that. pin_configure_egpio() (local to
 * this driver; tlmm.h unchanged) reads the cfg, and when bit 11 is present sets
 * bit 12 and clears bit 13, logging cfg before/after (gate v87). Attempts in
 * one run: (a) GENI+eGPIO+OE=1 (miso 0x1844, mosi/clk/cs 0x1a44); (b) bitbang+
 * eGPIO+OE=1, drive 4 mA, CS setup/hold 60 us (miso 0x1800, rest 0x1a40);
 * (c) GENI+eGPIO+OE=0 (0x1844 all pins). Power order per reference: VDDI vote
 * first, then AVDD, 200 ms settle with reset held low. Identify: drain pending,
 * IDENTIFY 0x02, on status RUN_APPLICATION 0x14, IDENTIFY again; a status does
 * not end the wait for the identify message.
 * v88: v87 proved the controller answers on GENI+eGPIO+OE=1 - drain code
 * 0x10 and IDENTIFY answered code 0x01, both 28 bytes naming S3910VA0A0,
 * then a code 0x11 report stream (43-byte payloads, 456 messages) - but
 * identify only accepted code 0x10 from command_wait, so it called that
 * success FAIL, ran bitbang/oe0/long-reset/VIN attempts, and sent app-info
 * and enable on a dead transport with bitbang pins under GENI polling
 * (touch reports 0, posted 0, irq stuck low; lock screen steady, swap
 * 13570). Now code 0x01 with a >=24-byte identify payload and a drained
 * 0x10/0x01 both count as identify OK and stop all further attempts,
 * resets and VIN changes; app-info, enable and polling stay on the same
 * transport and pin mux that identified. Code 0x11 reports met while
 * waiting for a command answer are decoded, not discarded, and the
 * 43-byte report (which neither the 50-byte custom nor the 1+11n default
 * layout matched) is decoded with validated candidate layouts, full raw
 * of the first and first non-zero reports logged (gate v88) so the true
 * layout is provable from the log either way. Nothing else changes:
 * same defer, power order, attempts, timing and bootargs as v87.
 * v89: v88 on device - lock screen steady (swapsShown 10642, capture
 * 20/20), identify OK S3910VA0A0, app-info max 12719x27719, enable OK,
 * touch reports 2428, undecodable 1560, posted 1056 - touch worked but
 * scrambled: the candidate layouts decoded garbage coordinates (e.g.
 * 31015,21188 and 50299,53308, many fake fingers at once) because the
 * 43-byte report's real layout is none of the candidates (first non-zero
 * raw: payload[0..30] zero, then 10 06 19 c1 6b 09 80 00 00 02 00 84).
 * The layout is the firmware touch-report-config, so after app-info the
 * config is read (GET 0x25, logged gate v89), the reference default
 * config {1, 6,4, 7,4, 8,16, 9,16, 10,8, 11,12, 12,12, 3, 0}
 * (FOREACH_ACTIVE_OBJECT, index/class/x/y/z/widths, 9 bytes an object)
 * is set (SET 0x26) and read back to verify; on any SET/verify failure
 * the firmware config itself becomes the parser config. One generic
 * config parser (config walk, foreach loops, LSB-first bit unpack,
 * classification 0 = lift) decodes every report; the v88 candidate,
 * custom-50 and default-1+11n paths are gone, and with no known config
 * a report is logged raw only, never posted. Orientation is unchanged
 * (inversion was never proven; garbage coordinates were the problem).
 * Same defer, power order, attempts, timing and bootargs as v88.
 * v90: v89 on device - Apple logo stuck (per-boot SpringBoard race,
 * signal 10, swapsShown 50, capture 20/20; touch bring-up had not
 * started), but touch proved the config path: identify OK
 * S3910VA0A0, app-info max 12719x27719, GET config 128 bytes with an
 * invalid firmware config, SET default 17 bytes answered code 0x1,
 * verify read-back 128 bytes whose first 17 bytes match the default
 * config exactly - the controller returns a fixed 128-byte buffer
 * with a non-zero stale tail past CFG_END. v89 required len == 17,
 * so verify "mismatched" and the parser config stayed unknown
 * (config_layout_parse rejected the stale tail), and no report
 * would ever post (reports 0, posted 0). Now verify accepts
 * len >= sizeof(default_config) with the first 17 bytes matching
 * (parser config is the default, gate v90), and config_layout_parse
 * ignores whatever follows CFG_END, so a verify-got fallback config
 * in the same fixed buffer is valid too. Nothing else changes: same
 * defer, power order, attempts, timing and bootargs as v89/v88.
 * v91: v90 on device - steady lock screen (swapsShown 14860,
 * SpringBoard one life, no crash), gate v90 verify config OK,
 * parser=default, enable OK, touch reports 1705, undecodable 0,
 * posted 1200, finger 0 DOWN 76 times with plausible normalized
 * 0-65535 coordinates, yet Home Screen never appeared. The one
 * "unlock: asked, answer 0" line is libhakios-sb's 10 s auto-unlock
 * (system chunks, not swipe-triggered), so it proves nothing about
 * a swipe. Which link after posting fails - gesture shape posted,
 * queue read by the window server, or SpringBoard recognition -
 * is unproven: the kernel logged only DOWN, MOVE/UP were silent,
 * and the userspace sample log caps at 4. v91 is diagnostic only:
 * post_contacts logs one gate v91 summary per completed gesture
 * (start/end, dx/dy, moves, duration, swipe-up/swipe-down/tap/drag,
 * bottom-edge start; capped) plus gesture counters in the periodic
 * summary, and board/input.c logs queue proof (reader pid, DOWN/UP
 * samples read, queue depth, dropped-oldest). No config, defer,
 * power, timing or bootargs change; the v90 baseline is untouched,
 * so the screen may not change at all.
 * Started by the board feature alone (no boot argument: the proven bootargs of the first phone
 * are kept byte for byte); touchscreen=0 turns it off, touchscreen=-1 only looks.
 */
#include <kern/clock.h>
#include <kern/thread.h>
#include <kern/sched_prim.h>
#include <libkern/libkern.h>
#include <mach/mach_types.h>
#include <pexpert/pexpert.h>
#include <sys/board/input.h>
#include <sys/systm.h>

static vm_offset_t tlmm, gcc, se, rsc, cmd_db;
static bool leaving, busy, in_transfer;

#define HAKIOS_MMIO_SYNC
#include "kernel.h"
#include "board.h"
#include "mmio.h"
#include "time.h"
#include "log.h"
#define printf hakios_say

static char sleep_event;
static void
syn_sleep_ms(uint32_t ms)
{
	assert_wait_timeout((event_t)&sleep_event, THREAD_UNINT, ms, NSEC_PER_MSEC);
	thread_block(THREAD_CONTINUE_NULL);
}

#define WIRED                   (&hakios_board()->touch)
#define PIN_DATA0               ((unsigned)WIRED->data_in)     /* MISO */
#define PIN_DATA1               ((unsigned)WIRED->data_out)    /* MOSI */
#define PIN_CLK                 ((unsigned)WIRED->clock)
#define PIN_CS                  ((unsigned)WIRED->chip_select)
#define PIN_INT                 ((unsigned)WIRED->interrupt)
#define PIN_RESET               ((unsigned)WIRED->reset)

#define HAKIOS_TLMM             tlmm
#include "tlmm.h"

/* ---- the I/O supply (RPMh), as board/fts.c ---- */
#define CMD_DB_PHYS             (hakios_board()->rpmh.cmd_db)
#define CMD_DB_SIZE             (hakios_board()->rpmh.cmd_db_size)
#define RSC_PHYS                (hakios_board()->rpmh.rsc)
#define RSC_SIZE                0x10000UL
#include "rpmh.h"
#include "cmd_db.h"
extern void hakios_rpmh_lock(void);
extern void hakios_rpmh_unlock(void);

static uint32_t io_supply_at;

static bool
supply_on(const char *name, uint32_t millivolts)
{
	const struct cmd_db_header *db = (const struct cmd_db_header *)cmd_db;
	uint32_t base = hakios_cmd_db_valid(db) ? hakios_cmd_db_address(db, CMD_DB_SIZE, name) : 0;

	/* v80: v79 rail dump proved the SM8850 name for pmh0101_l4
	 * (DTB vcc_1v8 = L4B_E0) is "L4B_E0" at 0x40800, not "ldob4".
	 * Vote the proven name when the board name misses. */
	if (base == 0 && hakios_cmd_db_valid(db)) {
		base = hakios_cmd_db_address(db, CMD_DB_SIZE, "L4B_E0");
		if (base != 0) {
			printf("synaptics: gate supply: %s missed, voting proven L4B_E0 at %#x\n",
			    name, base);
			name = "L4B_E0";
		}
	}

	/* v78: v77 got address 0 for "ldob4" and could not say whether the database, the
	 * mapping or the name was wrong. Say which: magic/version/slaves, every VRM rail
	 * whose name starts "ldo", and if the exact name missed but exactly one rail's
	 * name carries "b4" (L4B in either spelling), vote that one and say so. */
	printf("synaptics: gate supply: cmd_db magic %02x %02x %02x %02x version %u valid %d\n",
	    db->magic[0], db->magic[1], db->magic[2], db->magic[3], db->version,
	    hakios_cmd_db_valid(db));
	if (hakios_cmd_db_valid(db)) {
		uint32_t b4_base = 0;
		unsigned b4_count = 0;
		char b4_name[9] = { 0 };

		for (unsigned sl = 0; sl < CMD_DB_SLAVES; sl++) {
			if (db->slave[sl].id != CMD_DB_VRM) {
				continue;
			}
			printf("synaptics: gate supply: VRM slave %u count %u\n", sl, db->slave[sl].count);
			for (unsigned i = 0;; i++) {
				const struct cmd_db_entry *e = hakios_cmd_db_entry(db, CMD_DB_SIZE, sl, i);
				char id[9] = { 0 };

				if (e == NULL) {
					break;
				}
				memcpy(id, e->id, 8);
				/* v79 diagnostic only, no vote change: v78 proved
				 * the database valid with 124 VRM entries yet no
				 * name starts "ldo" and no name carries "b4", so
				 * the SM8850 rail naming is not what ldob4 assumes.
				 * Name every rail (address too when it carries a
				 * '4') so the next version votes from proof. */
				{
					bool has_4 = false;
					for (unsigned k = 0; k < 8 && id[k]; k++) {
						has_4 |= id[k] == '4';
					}
					if (has_4) {
						printf("synaptics: gate supply: rail4 %s at %#x\n", id, e->address);
					} else {
						printf("synaptics: gate supply: rail %s\n", id);
					}
				}
				bool has_b4 = false;
				for (unsigned k = 0; k + 1 < 8 && id[k]; k++) {
					has_b4 |= id[k] == 'b' && id[k + 1] == '4';
				}
				if (has_b4) {
					b4_count++;
					b4_base = e->address;
					memcpy(b4_name, id, sizeof(b4_name));
				}
			}
		}
		if (base == 0 && b4_count == 1 && (b4_base >> 16 & 0xf) == 4) {
			printf("synaptics: gate supply: %s missed, voting the only b4 rail %s at %#x\n",
			    name, b4_name, b4_base);
			base = b4_base;
		} else if (base == 0) {
			printf("synaptics: gate supply: %s missed, b4 rails %u (not voted)\n", name, b4_count);
		}
	}
	uint32_t address[3] = { base, base + 4, base + 8 };
	uint32_t data[3] = { millivolts, 1, 7 };
	const char *problem;

	if (base == 0 || (base >> 16 & 0xf) != 4) {
		printf("synaptics: gate supply FAIL: no RPMh regulator %s (address %#x)\n", name, base);
		return false;
	}
	hakios_rpmh_lock();
	problem = hakios_rpmh_send_rsc(rsc, hakios_board()->rpmh.tcs_offset, address, data, 3);
	hakios_rpmh_unlock();
	if (problem != NULL) {
		printf("synaptics: gate supply FAIL: RPMh %s\n", problem);
		return false;
	}
	io_supply_at = base;
	printf("synaptics: gate supply OK: %s at %#x, %u mV\n", name, base, millivolts);
	return true;
}

/* ---- the analog supply (AVDD): pmh0110 gpio9 over SPMI, v81 ----
 * DTB: synaptics_tcm enable2v8_gpio / synaptics_tcm_hbp synaptics,avdd-gpio
 * = <pmh0110 pinctrl@8800, 9, 1>; pmh0110@3 is SPMI slave 3 on bus 0, so
 * gpio9's peripheral is 0x88 + (9 - 1) = 0x90 and its PPID 0x390 (the
 * (n - 1) step board/camera_sm7150.c and board/cs35l41.c prove). The DTB
 * pinctrl state ts_gpio_avdd_on (in the touch node's pinctrl-0) is:
 * function normal, drive-strength 2, input-disable, output-enable,
 * output-high, power-source 1. The register bytes are the ones
 * board/ftm5.c writes for the same state on an LV/MV PMIC GPIO.
 * The arbiter is v8: board_table.h now names chnl_map and the bus-0
 * chnl_owner table, so board/spmi.h can map it. Nothing is written
 * unless the channel is ours (owner == this system) and the peripheral
 * reads back as an LV/MV GPIO (subtype 0x10..0x15; Linux
 * pinctrl-spmi-gpio: 0x14 = LV_VIN2_CLK, 0x15 = MV_VIN3_CLK, same
 * LV/MV register layout - v82 read subtype 0x15 on this pin and
 * stopped here, AVDD never switched); every write is read back
 * and logged. */
#include "spmi.h"
extern void hakios_spmi_lock(void);
extern void hakios_spmi_unlock(void);

#define AVDD_PPID               0x390   /* slave 3 (pmh0110@3), peripheral 0x90 (pinctrl@8800 gpio9) */

static const char *
avdd_read(vm_offset_t observer, uint8_t reg, uint8_t *value)
{
	const char *problem = SPMI_SAYS_DROPPED;

	for (int tries = 0; tries < 3 && problem != NULL && strcmp(problem, SPMI_SAYS_DROPPED) == 0; tries++) {
		hakios_spmi_lock();
		problem = hakios_spmi_read(observer, reg, value, 1);
		hakios_spmi_unlock();
	}
	return problem;
}

static const char *
avdd_write(vm_offset_t write_channel, uint8_t reg, uint8_t value)
{
	const char *problem = SPMI_SAYS_DROPPED;

	for (int tries = 0; tries < 3 && problem != NULL && strcmp(problem, SPMI_SAYS_DROPPED) == 0; tries++) {
		hakios_spmi_lock();
		problem = hakios_spmi_write(write_channel, reg, value);
		hakios_spmi_unlock();
	}
	return problem;
}

static vm_offset_t avdd_observer, avdd_write_ch;
static int avdd_found_vin = -1;

static bool
avdd_on(void)
{
	static const struct { uint8_t reg, value, mask; } seq[] = {
		{ 0x41, 0x01, 0x07 },   /* DIG_VIN_CTL: power-source 1 */
		{ 0x42, 0x05, 0x07 },   /* DIG_PULL_CTL: bias-disable */
		{ 0x45, 0x02, 0x07 },   /* DIG_OUT_CTL: CMOS, drive-strength 2 */
		{ 0x44, 0x80, 0x8f },   /* DIG_OUT_SOURCE_CTL: normal, output high */
		{ 0x40, 0x01, 0x03 },   /* MODE_CTL: digital output */
		{ 0x46, 0x80, 0x80 },   /* EN_CTL: enable */
	};
	static const uint8_t look[] = { 0x04, 0x05, 0x10, 0x40, 0x41, 0x42, 0x44, 0x45, 0x46 };
	struct hakios_spmi arb = { 0 };
	uint8_t found[sizeof(look)] = { 0 };
	uint32_t channel = 0, owner = 0, slave3 = 0;
	bool have_channel = false;
	vm_offset_t observer, write_channel;
	const char *problem;

	if (!hakios_spmi_map(&arb)) {
		printf("synaptics: gate avdd FAIL: SPMI arbiter version %#x not mappable (channel-map %#x); AVDD not switched\n",
		    arb.version, hakios_board()->spmi.channel_map);
		return false;
	}
	for (uint32_t n = 0; n < arb.channels; n++) {
		uint32_t id = SPMI_ID_OF(hakios_spmi_channel_map(&arb, n));

		if ((id >> 8) == 3 && id >= 0x388 && id <= 0x39f) {
			slave3 |= 1u << (id - 0x388);
		}
		if (id != AVDD_PPID) {
			continue;
		}
		if (!have_channel || hakios_spmi_channel_owner(&arb, n) == arb.system) {
			have_channel = true;
			channel = n;
			owner = hakios_spmi_channel_owner(&arb, n);
		}
	}
	printf("synaptics: gate avdd: arbiter version %#x, %u channels, pmh0110 gpio9 PPID %#x channel %u owner %u (we are %u), slave-3 gpio peripherals %#x\n",
	    arb.version, arb.channels, AVDD_PPID, channel, owner, arb.system, slave3);
	if (!have_channel) {
		printf("synaptics: gate avdd FAIL: no channel for PPID %#x; AVDD not switched\n", AVDD_PPID);
		return false;
	}
	if (owner != arb.system) {
		printf("synaptics: gate avdd FAIL: channel %u is system %u's, not ours; AVDD not switched\n",
		    channel, owner);
		return false;
	}
	observer = hakios_spmi_observer(&arb, channel);
	write_channel = hakios_spmi_map_write(&arb, channel);
	avdd_observer = observer;
	avdd_write_ch = write_channel;
	if (write_channel == 0) {
		printf("synaptics: gate avdd FAIL: no write channel mapped; AVDD not switched\n");
		return false;
	}
	for (unsigned i = 0; i < sizeof(look); i++) {
		problem = avdd_read(observer, look[i], &found[i]);
		if (problem != NULL) {
			printf("synaptics: gate avdd FAIL: read %#x: %s; AVDD not switched\n", look[i], problem);
			return false;
		}
	}
	printf("synaptics: gate avdd: as found type %#x subtype %#x rt-sts %#x mode %#x vin %#x pull %#x out-src %#x dig-out %#x en %#x\n",
	    found[0], found[1], found[2], found[3], found[4], found[5], found[6], found[7], found[8]);
	avdd_found_vin = found[4] & 7;
	if (found[1] < 0x10 || found[1] > 0x15) {
		printf("synaptics: gate avdd FAIL: subtype %#x is not an LV/MV GPIO (0x10..0x15, 0x15=MV_VIN3_CLK); AVDD not switched\n",
		    found[1]);
		return false;
	}
	if ((found[3] & 3) == 1 && (found[6] & 0x8f) == 0x80 && (found[8] & 0x80)) {
		printf("synaptics: gate avdd OK: pmh0110 gpio9 already output high and enabled (firmware left AVDD on)\n");
		return true;
	}
	for (unsigned i = 0; i < sizeof(seq) / sizeof(seq[0]); i++) {
		uint8_t back = 0xff;

		problem = avdd_write(write_channel, seq[i].reg, seq[i].value);
		if (problem == NULL) {
			problem = avdd_read(observer, seq[i].reg, &back);
		}
		printf("synaptics: gate avdd: write %#x <- %#x, reads %#x%s%s\n", seq[i].reg, seq[i].value, back,
		    problem ? ": " : "", problem ? problem : "");
		if (problem != NULL || (back & seq[i].mask) != (seq[i].value & seq[i].mask)) {
			printf("synaptics: gate avdd FAIL: write %#x did not stick; AVDD may be off\n", seq[i].reg);
			return false;
		}
	}
	{
		uint8_t rt = 0xff;

		problem = avdd_read(observer, 0x10, &rt);
		printf("synaptics: gate avdd OK: pmh0110 gpio9 switched output high (ts_gpio_avdd_on), rt-sts %#x%s%s\n",
		    rt, problem ? ": " : "", problem ? problem : "");
	}
	return true;
}

/* v84: put the AVDD VIN back to a named value (the as-found one, or the DT
 * power-source 1 to restore) and log the read-back and rt-sts. Only the VIN
 * select changes; mode/pull/out-src/dig-out/en stay as avdd_on left them. */
static bool
avdd_set_vin(int vin)
{
	uint8_t back = 0xff, rt = 0xff;
	const char *problem;

	if (avdd_write_ch == 0 || vin < 0 || vin > 7) {
		printf("synaptics: gate avdd: VIN %d not set (no write channel mapped)\n", vin);
		return false;
	}
	problem = avdd_write(avdd_write_ch, 0x41, (uint8_t)vin);
	if (problem == NULL) {
		problem = avdd_read(avdd_observer, 0x41, &back);
	}
	if (problem == NULL) {
		problem = avdd_read(avdd_observer, 0x10, &rt);
	}
	printf("synaptics: gate avdd: VIN <- %d, reads %#x, rt-sts %#x%s%s\n", vin, back, rt,
	    problem ? ": " : "", problem ? problem : "");
	return problem == NULL && (back & 7) == vin;
}

/* ---- clocks (GCC votes), as board/fts.c ---- */
#define GCC_PHYS                (hakios_board()->clocks.gcc)
#define GCC_SIZE                0x100000UL
#define GCC_VOTE                (gcc + WIRED->vote_register)
#define VOTE(n)                 (1u << WIRED->vote[n])
#define GCC_M_AHB_CBCR          (gcc + WIRED->m_ahb_clock)
#define GCC_S_AHB_CBCR          (gcc + WIRED->s_ahb_clock)
#define GCC_SE_CBCR             (gcc + WIRED->se_clock)
/* SM8850/Kaanapali: the engine clock's RCG command/configuration follow its CBCR by 0x10/0x14
 * (gcc-kaanapali.c: halt 0xa9004, cmd_rcgr 0xa9014 for wrap4 s0). Read only: the rate the
 * firmware left is used, nothing is reprogrammed. */
#define GCC_SE_RCG_CMD          (gcc + WIRED->se_clock + 0x10)
#define GCC_SE_RCG_CFG          (gcc + WIRED->se_clock + 0x14)
#define GCC_SE_RCG_M            (gcc + WIRED->se_clock + 0x18)
#define GCC_SE_RCG_N            (gcc + WIRED->se_clock + 0x1c)
#define CLOCK_OFF               (1u << 31)
#define XO_HZ                   19200000

static uint32_t se_source_hz, se_clock_select, added_votes;

#define GENI_SPI_NAME           "synaptics"
#include "geni_spi.h"

static bool
clocks_on(void)
{
	const uint32_t votes = VOTE(0) | VOTE(1) | VOTE(2) | VOTE(3) | VOTE(4);

	added_votes |= votes & ~rd(GCC_VOTE);
	wr(GCC_VOTE, rd(GCC_VOTE) | votes);
	printf("synaptics: gate clocks: vote register %#x now %#x (added %#x), cbcr m-ahb %#x s-ahb %#x se %#x, rcg cmd %#x cfg %#x\n",
	    WIRED->vote_register, rd(GCC_VOTE), added_votes, rd(GCC_M_AHB_CBCR), rd(GCC_S_AHB_CBCR),
	    rd(GCC_SE_CBCR), rd(GCC_SE_RCG_CMD), rd(GCC_SE_RCG_CFG));
	for (int i = 0; i < 1000; i++) {
		bool m = !(rd(GCC_M_AHB_CBCR) & CLOCK_OFF) || (rd(GCC_M_AHB_CBCR) & 2);
		bool s = !(rd(GCC_S_AHB_CBCR) & CLOCK_OFF) || (rd(GCC_S_AHB_CBCR) & 2);
		if (m && s && !(rd(GCC_SE_CBCR) & CLOCK_OFF)) {
			se_source_hz = rcg_rate(rd(GCC_SE_RCG_CFG), rd(GCC_SE_RCG_M), rd(GCC_SE_RCG_N));
			if (se_source_hz < 1000000 || se_source_hz > 400000000) {
				printf("synaptics: gate clocks: RCG rate %u Hz not believed, assuming XO %u Hz\n",
				    se_source_hz, XO_HZ);
				se_source_hz = XO_HZ;
			}
			se_clock_select = 0;
			printf("synaptics: gate clocks OK: source %u Hz\n", se_source_hz);
			return true;
		}
		sleep_us(10);
	}
	printf("synaptics: gate clocks FAIL: cbcr %#x %#x %#x\n", rd(GCC_M_AHB_CBCR), rd(GCC_S_AHB_CBCR),
	    rd(GCC_SE_CBCR));
	return false;
}

/* ---- SPI by hand (mode 0), the fallback board/fts.c proves ---- */
/* v84: the firmware left all four SPI pins at cfg 0x801 (pull-down, function 0,
 * bit 11 set); gpio_configure() rewrote the whole register and cleared bit 11
 * on every config since v77, so the pins were configured with bit 11 restored.
 * v87: bit 11 is egpio_present and bit 12 egpio_enable (Linux
 * pinctrl-kaanapali; oe_bit=9 is CFG_OUTPUT). These are remote-owned eGPIO
 * pins and bit 12 was never set - GENI 0xa44/0x844, bitbang 0xa00/0x800 - so
 * no signal ever reached the pad. This synaptics-local helper (tlmm.h stays
 * generic) reads the cfg first: when bit 11 is present it sets bit 12 and
 * clears bit 13, and logs cfg before/after so the run proves the enable
 * stuck. IRQ/reset were found at 0x1 (no bit 11) and stay on gpio_configure. */
#define PIN_CFG_EGPIO_PRESENT   (1u << 11)
#define PIN_CFG_EGPIO_ENABLE    (1u << 12)
#define PIN_CFG_BIT13           (1u << 13)
static void
pin_configure_egpio(const char *what, unsigned pin, unsigned function, unsigned pull,
    unsigned ma, bool output)
{
	uint32_t before = rd(GPIO_CFG(pin));
	uint32_t cfg = pull | CFG_FUNCTION(function) | CFG_DRIVE_MA(ma) |
	    (output ? CFG_OUTPUT : 0);
	uint32_t after;

	if (before & PIN_CFG_EGPIO_PRESENT) {
		cfg |= PIN_CFG_EGPIO_PRESENT | PIN_CFG_EGPIO_ENABLE;
	}
	cfg &= ~PIN_CFG_BIT13;
	wr(GPIO_CFG(pin), cfg);
	after = rd(GPIO_CFG(pin));
	printf("synaptics: gate v87 egpio %s gpio%u cfg before %#x after %#x (present %u enable %u oe %u)\n",
	    what, pin, before, after, !!(after & PIN_CFG_EGPIO_PRESENT),
	    !!(after & PIN_CFG_EGPIO_ENABLE), !!(after & CFG_OUTPUT));
}

static void
log_pin_cfg(const char *when)
{
	printf("synaptics: pins %s cfg miso %#x mosi %#x clk %#x cs %#x int %#x reset %#x; levels miso %u irq %u reset %u\n",
	    when, rd(GPIO_CFG(PIN_DATA0)), rd(GPIO_CFG(PIN_DATA1)), rd(GPIO_CFG(PIN_CLK)),
	    rd(GPIO_CFG(PIN_CS)), rd(GPIO_CFG(PIN_INT)), rd(GPIO_CFG(PIN_RESET)),
	    gpio_get(PIN_DATA0), gpio_get(PIN_INT), gpio_get(PIN_RESET));
}

/* v87 attempt (b): bitbang + eGPIO + OE=1, drive 4 mA on the driven pins
 * (cfg mosi/clk/cs 0x1a40), MISO input (cfg 0x1800). v85 gave CLK/MOSI/CS
 * output enable; v87 adds the eGPIO enable without which OE never reached
 * the pad. */
static void
bitbang_init(void)
{
	gpio_set(PIN_CS, true);
	pin_configure_egpio("bitbang cs", PIN_CS, 0, PULL_NONE, 4, true);
	gpio_set(PIN_CLK, false);
	pin_configure_egpio("bitbang clk", PIN_CLK, 0, PULL_NONE, 4, true);
	gpio_set(PIN_DATA1, false);
	pin_configure_egpio("bitbang mosi", PIN_DATA1, 0, PULL_NONE, 4, true);
	pin_configure_egpio("bitbang miso", PIN_DATA0, 0, PULL_NONE, 2, false);
	log_pin_cfg("bitbang");
	printf("synaptics: gate v87 bitbang egpio enable + clk/mosi/cs output, drive 4 mA\n");
}

static bool
bitbang_transfer(const uint8_t *tx, uint8_t *rx, uint32_t length)
{
	gpio_set(PIN_CS, false);
	sleep_us(60); /* v87: CS setup 60 us (was 2) */
	for (uint32_t i = 0; i < length; i++) {
		uint8_t out = tx ? tx[i] : 0, in = 0;
		for (int bit = 7; bit >= 0; bit--) {
			gpio_set(PIN_DATA1, (out >> bit) & 1);
			sleep_us(1);
			gpio_set(PIN_CLK, true);
			sleep_us(1);
			in = (uint8_t)((in << 1) | gpio_get(PIN_DATA0));
			gpio_set(PIN_CLK, false);
		}
		if (rx) {
			rx[i] = in;
		}
	}
	sleep_us(60); /* v87: CS hold 60 us (was 2) */
	gpio_set(PIN_CS, true);
	return true;
}

static bool (*spi_transfer)(const uint8_t *, uint8_t *, uint32_t) = bitbang_transfer;
static bool using_geni;

/* ---- TouchComm ---- */
#define TCM_IDENTIFY            0x02
#define TCM_ENABLE_REPORT       0x05
#define TCM_RUN_APPLICATION     0x14
#define TCM_GET_APPLICATION_INFO 0x20
#define TCM_GET_TOUCH_REPORT_CONFIG 0x25
#define TCM_SET_TOUCH_REPORT_CONFIG 0x26
#define TCM_MARKER              0xa5
#define TCM_PADDING             0x5a
#define REPORT_IDENTIFY         0x10
#define REPORT_TOUCH            0x11
#define MSG_MAX                 256

#include "synaptics_report.h"

static uint32_t panel_x, panel_y;       /* largest coordinates: board, then application info */
/* v91: per-contact gesture tracking for the diagnostic summary -
 * where the finger landed, how many MOVE samples it posted, and when
 * it landed; read only when the finger lifts. */
static struct {
	bool down;
	uint32_t x, y;
	uint32_t start_x, start_y, moves;
	uint64_t start_time;
} contact[SYNAPTICS_CONTACTS];
static struct {
	uint32_t polls, messages, reports, bad, posted, raw_logged;
	uint32_t gestures, swipe_up, swipe_down, tap, drag, bottom_edge, gesture_logged;
} seen;
static uint8_t msg_buf[MSG_MAX];

static void
log_raw(const char *what, const uint8_t *buf, uint32_t length)
{
	if (seen.raw_logged >= 10) {
		return;
	}
	seen.raw_logged++;
	printf("synaptics: %s raw[%u]: %02x %02x %02x %02x %02x %02x %02x %02x %02x %02x %02x %02x %02x %02x %02x %02x\n",
	    what, length, buf[0], buf[1], buf[2], buf[3], buf[4], buf[5], buf[6], buf[7],
	    buf[8], buf[9], buf[10], buf[11], buf[12], buf[13], buf[14], buf[15]);
}

/* v88: full payload raw, 16 bytes a line, capped at 64 bytes - the first
 * touch reports and the app-info answer, so the report layout and the
 * application-info fields are provable from one log (gate v89). */
static void
log_full(const char *what, const uint8_t *buf, uint32_t length)
{
	for (uint32_t off = 0; off < length && off < 64; off += 16) {
		uint8_t b[16] = { 0 };
		uint32_t n = length - off < 16 ? length - off : 16;

		memcpy(b, buf + off, n);
		printf("synaptics: gate v89 %s raw[%u+%u]: %02x %02x %02x %02x %02x %02x %02x %02x %02x %02x %02x %02x %02x %02x %02x %02x\n",
		    what, length, off, b[0], b[1], b[2], b[3], b[4], b[5], b[6], b[7],
		    b[8], b[9], b[10], b[11], b[12], b[13], b[14], b[15]);
	}
}

static void handle_touch(const uint8_t *payload, uint32_t length);

/* One message if one waits: returns its code, payload in msg_buf+4, *length its payload length; -1 none. */
static int
read_message(uint32_t *length)
{
	static uint8_t rx[MSG_MAX];
	static uint8_t dummy[MSG_MAX];

	/* v84: clock reads out with 0xff dummy bytes, as the reference
	 * syna_spi_read does; v77-v83 sent 0x00 and MISO stayed 0x00. */
	memset(dummy, 0xff, sizeof(dummy));
	memset(rx, 0, sizeof(rx));
	__atomic_store_n(&in_transfer, true, __ATOMIC_SEQ_CST);
	bool ok = spi_transfer(dummy, rx, sizeof(rx));
	__atomic_store_n(&in_transfer, false, __ATOMIC_SEQ_CST);
	if (!ok) {
		return -1;
	}
	for (uint32_t i = 0; i + 4 <= sizeof(rx); i++) {
		if (rx[i] != TCM_MARKER) {
			continue;
		}
		uint32_t len = rx[i + 2] | ((uint32_t)rx[i + 3] << 8);
		if (len > MSG_MAX - 4 || i + 4 + len > sizeof(rx)) {
			continue;
		}
		/* padding or zeros after the payload, where there is room to see it */
		if (i + 4 + len < sizeof(rx) && rx[i + 4 + len] != TCM_PADDING && rx[i + 4 + len] != 0) {
			continue;
		}
		memcpy(msg_buf, rx + i, 4 + len);
		*length = len;
		seen.messages++;
		log_raw("message", msg_buf, 4 + len);
		return msg_buf[1];
	}
	/* nothing framed: show what the wire said, always (v83; log_raw
	 * caps at 10) - all-zero/0xff/0x5a bytes are evidence too, and
	 * v82 logged none of them, so a silent wire looked the same as
	 * a wire answering in an unrecognised framing. */
	log_raw("unframed", rx, sizeof(rx));
	return -1;
}

static bool
send_command(uint8_t cmd, const uint8_t *payload, uint32_t length)
{
	/* v89: 64-byte buffers - SET_TOUCH_REPORT_CONFIG carries the
	 * 17-byte default config, past the old 13-byte payload limit. */
	uint8_t tx[64] = { cmd, (uint8_t)length, (uint8_t)(length >> 8) };

	if (length > sizeof(tx) - 3) {
		return false;
	}
	if (length) {
		memcpy(tx + 3, payload, length);
	}
	uint8_t rx[64] = { 0 };

	__atomic_store_n(&in_transfer, true, __ATOMIC_SEQ_CST);
	bool ok = spi_transfer(tx, rx, 3 + length);
	__atomic_store_n(&in_transfer, false, __ATOMIC_SEQ_CST);
	printf("synaptics: command %#x (%u payload) %s, irq %s, miso-during-write %02x %02x %02x %02x\n",
	    cmd, length, ok ? "sent" : "FAILED", gpio_get(PIN_INT) ? "high" : "low",
	    rx[0], rx[1], rx[2], rx[3]);
	return ok;
}

/* Send a command and collect messages until the wanted code (or a status,
 * when a status is what is wanted); -1 on timeout. v87: while waiting for
 * the identify message a status (code <= 0x0f) no longer ends the wait -
 * the reference flow answers IDENTIFY/RUN_APPLICATION with a status first
 * and the identify message after it, and returning on the status threw
 * that message away. The status is logged and the wait continues. */
static int
command_wait(uint8_t cmd, const uint8_t *payload, uint32_t length, int wanted, uint32_t *out_length)
{
	int status_seen = -1;

	if (!send_command(cmd, payload, length)) {
		return -1;
	}
	/* v78: read only while irq is low (a message waits), plus one read at the end in
	 * case the irq line itself is wrong. v77 read 256 bytes by hand 100 times a
	 * command whether anything waited or not. */
	for (int i = 0; i < 200; i++) {
		if (!gpio_get(PIN_INT) || i == 199) {
			uint32_t len = 0;
			int code = read_message(&len);
			if (code >= 0) {
				printf("synaptics: command %#x answered code %#x, %u payload bytes\n", cmd, code, len);
				if (code == REPORT_TOUCH && wanted != REPORT_TOUCH) {
					/* v88: a touch report met while waiting is
					 * decoded and posted, never discarded -
					 * v87 threw the whole 0x11 stream away
					 * inside the identify wait. */
					handle_touch(msg_buf + 4, len);
				} else if (code == wanted) {
					*out_length = len;
					return code;
				} else if (wanted == REPORT_IDENTIFY && code == 0x01 && len >= 24) {
					/* v88: v87's IDENTIFY was answered code
					 * 0x01 with the 28-byte S3910 identify
					 * payload; that is identify success, not
					 * a status to wait past. */
					printf("synaptics: gate v88 command %#x identify answer code 0x1, %u bytes: identify OK, no further attempt/reset/VIN\n",
					    cmd, len);
					*out_length = len;
					return REPORT_IDENTIFY;
				} else if (code <= 0x0f && wanted == REPORT_IDENTIFY) {
					status_seen = code;
					printf("synaptics: gate v87 command %#x status %#x, still waiting for identify\n",
					    cmd, code);
				} else if (code <= 0x0f) {
					*out_length = len;
					return code;
				}
			}
		}
		syn_sleep_ms(5);
	}
	printf("synaptics: command %#x: no answer in 1 s, irq %s, status seen %#x\n", cmd,
	    gpio_get(PIN_INT) ? "high" : "low", status_seen);
	return -1;
}

/* v91 diagnostic: one summary line per completed gesture, so a run
 * proves what shape was actually posted - a swipe up from the bottom
 * edge (start y in the bottom tenth of the normalized 0-65535 range,
 * dy strongly negative: v90's first gesture landed at y 65225 and
 * moved up through decreasing y) or something SpringBoard could not
 * take for one. Capped, so a long session cannot flood the log; the
 * counters in the periodic summary keep counting past the cap.
 * Posting itself is byte for byte the v90 behaviour. */
#define GESTURE_LOG_CAP         128
#define GESTURE_BOTTOM_EDGE_Y   58982   /* bottom tenth of 0-65535 */
#define GESTURE_SWIPE_MIN       8000    /* ~12% of the normalized range */
#define GESTURE_TAP_MAX         2000    /* ~3% of the normalized range */

static void
gesture_done(unsigned id)
{
	int32_t dx = (int32_t)contact[id].x - (int32_t)contact[id].start_x;
	int32_t dy = (int32_t)contact[id].y - (int32_t)contact[id].start_y;
	uint32_t adx = dx < 0 ? (uint32_t)-dx : (uint32_t)dx;
	uint32_t ady = dy < 0 ? (uint32_t)-dy : (uint32_t)dy;
	bool bottom = contact[id].start_y >= GESTURE_BOTTOM_EDGE_Y;
	const char *kind;
	uint64_t ns = 0;

	if (dy <= -GESTURE_SWIPE_MIN && ady > adx) {
		kind = "swipe-up";
		seen.swipe_up++;
	} else if (dy >= GESTURE_SWIPE_MIN && ady > adx) {
		kind = "swipe-down";
		seen.swipe_down++;
	} else if (adx < GESTURE_TAP_MAX && ady < GESTURE_TAP_MAX) {
		kind = "tap";
		seen.tap++;
	} else {
		kind = "drag";
		seen.drag++;
	}
	seen.gestures++;
	if (bottom) {
		seen.bottom_edge++;
	}
	if (seen.gesture_logged >= GESTURE_LOG_CAP) {
		return;
	}
	seen.gesture_logged++;
	absolutetime_to_nanoseconds(mach_absolute_time() - contact[id].start_time, &ns);
	printf("synaptics: gate v91 gesture %u finger %u %s start %u,%u end %u,%u dx %d dy %d moves %u duration %llu ms bottom-edge %s (posted to /dev/hakios-touch)\n",
	    seen.gestures, id, kind, contact[id].start_x, contact[id].start_y,
	    contact[id].x, contact[id].y, dx, dy, contact[id].moves,
	    ns / 1000000, bottom ? "yes" : "no");
}

static void
post_contacts(const struct synaptics_contact *now)
{
	for (unsigned id = 0; id < SYNAPTICS_CONTACTS; id++) {
		if (!now[id].active) {
			if (contact[id].down) {
				hakios_touch_post(HAKIOS_TOUCH_UP, id, contact[id].x, contact[id].y);
				seen.posted++;
				gesture_done(id);
				contact[id].down = false;
			}
			continue;
		}
		if (!contact[id].down) {
			printf("synaptics: finger %u DOWN at %u,%u (posted to /dev/hakios-touch)\n", id,
			    now[id].x, now[id].y);
			hakios_touch_post(HAKIOS_TOUCH_DOWN, id, now[id].x, now[id].y);
			seen.posted++;
			contact[id].start_x = now[id].x;
			contact[id].start_y = now[id].y;
			contact[id].moves = 0;
			contact[id].start_time = mach_absolute_time();
		} else if (contact[id].x != now[id].x || contact[id].y != now[id].y) {
			hakios_touch_post(HAKIOS_TOUCH_MOVE, id, now[id].x, now[id].y);
			seen.posted++;
			contact[id].moves++;
		}
		contact[id].down = true;
		contact[id].x = now[id].x;
		contact[id].y = now[id].y;
	}
}

/* v89: generic TouchComm touch-report-config parser (own implementation).
 * The report layout is whatever the config says: a walk over config
 * opcodes, FOREACH_ACTIVE_OBJECT / FOREACH_OBJECT loops, each field
 * (opcode, bit-width) unpacked LSB-first from the payload bit stream.
 * Opcodes 0..4 carry no width byte; every other opcode is followed by
 * its bit-width. Classification 0 is lift, anything else is down.
 * A frame is posted only when every down object validates (id < 10,
 * x <= panel_x, y <= panel_y, no duplicate id); an invalid frame is
 * counted bad and not posted. An empty report (length 0, all zero, or
 * NUM_ACTIVE 0) posts UP for every contact down. With no known config
 * nothing is posted at all - the raw report is logged (gate v89) only,
 * so the v88 candidate-layout garbage can never reach SpringBoard. */
enum {
	CFG_END = 0,
	CFG_FOREACH_ACTIVE_OBJECT = 1,
	CFG_FOREACH_OBJECT = 2,
	CFG_FOREACH_END = 3,
	CFG_PAD_TO_NEXT_BYTE = 4,
	CFG_TIMESTAMP = 5,
	CFG_OBJECT_INDEX = 6,
	CFG_CLASSIFICATION = 7,
	CFG_X = 8,
	CFG_Y = 9,
	CFG_Z = 10,
	CFG_X_WIDTH = 11,
	CFG_Y_WIDTH = 12,
	CFG_NUM_ACTIVE = 24,
};

static uint8_t report_config[128];
static uint32_t report_config_len;
static bool report_config_known;
static bool first_decoded_logged;
static uint32_t unknown_config_logged;
static uint32_t trailing_logged;

static void
log_config_bytes(const char *what, const uint8_t *buf, uint32_t length)
{
	char hex[128 * 3 + 1] = { 0 };
	unsigned at = 0;

	for (uint32_t i = 0; i < length && i < 128; i++) {
		at += (unsigned)snprintf(hex + at, sizeof(hex) - at, "%02x%s", buf[i],
		    i + 1 < length ? " " : "");
	}
	printf("synaptics: gate v89 %s config[%u]: %s\n", what, length, hex);
}

struct config_layout {
	unsigned loop_start;	/* config index of the first loop field */
	unsigned loop_end;	/* config index of FOREACH_END (or of END) */
	unsigned loop_kind;	/* CFG_FOREACH_* or 0 for no loop */
	uint32_t object_bits;	/* bits one loop object occupies */
	uint32_t post_bits;	/* field bits after the loop */
	bool has_loop;
};

/* Validate a touch report config and measure its loop, so the parser
 * knows how many active objects a report of a given length holds. */
static bool
config_layout_parse(const uint8_t *config, uint32_t length, struct config_layout *out)
{
	bool in_loop = false, has_x = false, has_y = false;
	uint32_t total_bits = 0;

	memset(out, 0, sizeof(*out));
	for (uint32_t ci = 0; ci < length;) {
		uint8_t op = config[ci];

		if (op == CFG_END) {
			if (in_loop) {
				return false;
			}
			if (!out->has_loop) {
				out->loop_end = ci;
			}
			/* v90: ignore whatever follows END - the controller
			 * returns a fixed 128-byte buffer (proven on v89)
			 * whose tail past END is stale non-zero bytes, not
			 * part of the config. */
			break;
		}
		if (op == CFG_FOREACH_ACTIVE_OBJECT || op == CFG_FOREACH_OBJECT) {
			if (in_loop || out->has_loop) {
				return false;
			}
			out->has_loop = true;
			out->loop_kind = op;
			out->loop_start = ci + 1;
			in_loop = true;
			ci++;
			continue;
		}
		if (op == CFG_FOREACH_END) {
			if (!in_loop) {
				return false;
			}
			in_loop = false;
			out->loop_end = ci;
			ci++;
			continue;
		}
		if (op == CFG_PAD_TO_NEXT_BYTE) {
			if (in_loop) {
				out->object_bits = (out->object_bits + 7) & ~7u;
			} else if (out->has_loop) {
				out->post_bits = (out->post_bits + 7) & ~7u;
			}
			ci++;
			continue;
		}
		/* every other opcode is a field: (opcode, bit-width) */
		if (ci + 1 >= length) {
			return false;
		}
		unsigned width = config[ci + 1];

		if (width == 0 || width > 64) {
			return false;
		}
		if (op == CFG_X) {
			has_x = true;
		}
		if (op == CFG_Y) {
			has_y = true;
		}
		total_bits += width;
		if (in_loop) {
			out->object_bits += width;
		} else if (out->has_loop) {
			out->post_bits += width;
		}
		ci += 2;
	}
	if (in_loop || !has_x || !has_y) {
		return false;
	}
	if (!out->has_loop) {
		out->loop_start = 0;
		if (out->loop_end == 0) {
			out->loop_end = length;
		}
		out->object_bits = total_bits;
		out->post_bits = 0;
	}
	return out->object_bits != 0;
}

/* LSB-first bit extraction: bit i of the value is payload bit
 * (bitpos + i), payload bits counted from the LSB of byte 0. */
static bool
extract_bits(const uint8_t *payload, uint32_t length, uint32_t *bitpos,
    unsigned width, uint32_t *value)
{
	uint32_t v = 0;

	if (width > 64 || *bitpos + width > length * 8) {
		return false;
	}
	for (unsigned i = 0; i < width; i++) {
		uint32_t bit = *bitpos + i;

		if (i < 32 && (payload[bit / 8] >> (bit % 8) & 1)) {
			v |= 1u << i;
		}
	}
	*bitpos += width;
	*value = v;
	return true;
}

static void
handle_touch(const uint8_t *payload, uint32_t length)
{
	struct synaptics_contact now[SYNAPTICS_CONTACTS] = { 0 };
	static uint32_t nonzero_raw_logged;
	bool nonzero = false;

	seen.reports++;
	for (uint32_t i = 0; i < length; i++) {
		nonzero |= payload[i] != 0;
	}
	/* full raw of the first reports and the first non-zero ones */
	if (seen.reports <= 4 || (nonzero && nonzero_raw_logged < 4)) {
		if (nonzero) {
			nonzero_raw_logged++;
		}
		log_full("touch", payload, length);
	}
	if (length == 0 || !nonzero) {
		/* empty frame: every contact down lifts */
		post_contacts(now);
		return;
	}
	if (!report_config_known) {
		if (unknown_config_logged < 8) {
			unknown_config_logged++;
			printf("synaptics: gate v89 touch report %u bytes, parser config unknown: raw only, not posted\n",
			    length);
			log_full("touch-unknown-config", payload, length);
		}
		return;
	}

	struct config_layout layout;
	uint32_t bitpos = 0;
	int32_t num_active = -1;
	unsigned seen_ids = 0;
	bool valid = config_layout_parse(report_config, report_config_len, &layout);
	bool have_first = false;
	unsigned first_id = 0, first_class = 0;
	uint32_t first_x = 0, first_y = 0, first_sx = 0, first_sy = 0;
	/* a config with no loop describes a single object */
	unsigned single_id = 0, single_class = 1;
	uint32_t single_x = 0, single_y = 0;
	bool single_has_x = false, single_has_y = false;

	for (uint32_t ci = 0; valid && ci < report_config_len;) {
		uint8_t op = report_config[ci];

		if (op == CFG_END) {
			break;
		}
		if (op == CFG_FOREACH_ACTIVE_OBJECT || op == CFG_FOREACH_OBJECT) {
			unsigned count;

			if (op == CFG_FOREACH_OBJECT) {
				count = SYNAPTICS_CONTACTS;
			} else if (num_active >= 0) {
				if (num_active > SYNAPTICS_CONTACTS) {
					valid = false;
					break;
				}
				count = (unsigned)num_active;
			} else {
				uint32_t used = bitpos + layout.post_bits;
				uint32_t remaining = length * 8 > used ? length * 8 - used : 0;

				count = layout.object_bits ? remaining / layout.object_bits : 0;
				if (count > SYNAPTICS_CONTACTS) {
					/* fixed-size padding after the real
					 * objects; trailing bits are checked
					 * (and logged) below, not posted */
					count = SYNAPTICS_CONTACTS;
				}
			}
			for (unsigned obj = 0; obj < count && valid; obj++) {
				unsigned id = obj, classification = 1;
				uint32_t x = 0, y = 0;
				bool has_x = false, has_y = false;

				for (uint32_t cj = layout.loop_start; cj < layout.loop_end && valid;) {
					uint8_t fop = report_config[cj];
					uint32_t value = 0;

					if (fop == CFG_PAD_TO_NEXT_BYTE) {
						bitpos = (bitpos + 7) & ~7u;
						cj++;
						continue;
					}
					if (!extract_bits(payload, length, &bitpos,
					    report_config[cj + 1], &value)) {
						valid = false;
						break;
					}
					switch (fop) {
					case CFG_OBJECT_INDEX:
						id = value;
						break;
					case CFG_CLASSIFICATION:
						classification = value;
						break;
					case CFG_X:
						x = value;
						has_x = true;
						break;
					case CFG_Y:
						y = value;
						has_y = true;
						break;
					default:
						break;	/* z, widths, ... skipped */
					}
					cj += 2;
				}
				if (!valid || classification == 0) {
					continue;	/* lift: stale coords ignored */
				}
				if (!has_x || !has_y || id >= SYNAPTICS_CONTACTS ||
				    x > panel_x || y > panel_y || (seen_ids & (1u << id))) {
					valid = false;
					break;
				}
				seen_ids |= 1u << id;
				uint32_t sx = panel_x ? (uint32_t)((uint64_t)x * 65535 / panel_x) : 0;
				uint32_t sy = panel_y ? (uint32_t)((uint64_t)y * 65535 / panel_y) : 0;

				now[id].active = true;
				now[id].x = (uint16_t)sx;
				now[id].y = (uint16_t)sy;
				if (!have_first) {
					have_first = true;
					first_id = id;
					first_class = classification;
					first_x = x;
					first_y = y;
					first_sx = sx;
					first_sy = sy;
				}
			}
			ci = layout.loop_end + 1;	/* past FOREACH_END */
			continue;
		}
		if (op == CFG_PAD_TO_NEXT_BYTE) {
			bitpos = (bitpos + 7) & ~7u;
			ci++;
			continue;
		}
		if (op == CFG_FOREACH_END) {
			valid = false;
			break;
		}
		/* a field outside the loop: header/footer, or the single
		 * object of a loop-less config */
		uint32_t value = 0;

		if (!extract_bits(payload, length, &bitpos, report_config[ci + 1], &value)) {
			valid = false;
			break;
		}
		switch (op) {
		case CFG_NUM_ACTIVE:
			num_active = (int32_t)value;
			break;
		case CFG_OBJECT_INDEX:
			single_id = value;
			break;
		case CFG_CLASSIFICATION:
			single_class = value;
			break;
		case CFG_X:
			single_x = value;
			single_has_x = true;
			break;
		case CFG_Y:
			single_y = value;
			single_has_y = true;
			break;
		default:
			break;	/* timestamp and friends skipped */
		}
		ci += 2;
	}
	if (valid && !layout.has_loop && single_class != 0) {
		if (!single_has_x || !single_has_y || single_id >= SYNAPTICS_CONTACTS ||
		    single_x > panel_x || single_y > panel_y) {
			valid = false;
		} else {
			uint32_t sx = panel_x ? (uint32_t)((uint64_t)single_x * 65535 / panel_x) : 0;
			uint32_t sy = panel_y ? (uint32_t)((uint64_t)single_y * 65535 / panel_y) : 0;

			seen_ids |= 1u << single_id;
			now[single_id].active = true;
			now[single_id].x = (uint16_t)sx;
			now[single_id].y = (uint16_t)sy;
			have_first = true;
			first_id = single_id;
			first_class = single_class;
			first_x = single_x;
			first_y = single_y;
			first_sx = sx;
			first_sy = sy;
		}
	}
	if (valid && bitpos < length * 8) {
		bool trailing_nonzero = false;

		for (uint32_t bit = bitpos; bit < length * 8; bit++) {
			trailing_nonzero |= (payload[bit / 8] >> (bit % 8) & 1) != 0;
		}
		if ((trailing_nonzero || length * 8 - bitpos >= 8) && trailing_logged < 4) {
			trailing_logged++;
			printf("synaptics: gate v89 touch report %u bytes: %u trailing bits past the config, %s, ignored\n",
			    length, length * 8 - bitpos,
			    trailing_nonzero ? "non-zero" : "zero");
		}
	}
	if (!valid) {
		seen.bad++;
		if (seen.bad <= 8) {
			printf("synaptics: gate v89 touch report %u bytes invalid under parser config (active mask %#x, bitpos %u, panel %ux%u): not posted\n",
			    length, seen_ids, bitpos, panel_x, panel_y);
			log_full("touch-invalid", payload, length);
		}
		return;
	}
	if (have_first && !first_decoded_logged) {
		first_decoded_logged = true;
		printf("synaptics: gate v89 first decoded finger id %u class %u raw %u,%u scaled %u,%u panel %ux%u report %u bytes active mask %#x\n",
		    first_id, first_class, first_x, first_y, first_sx, first_sy,
		    panel_x, panel_y, length, seen_ids);
	}
	post_contacts(now);
}

static void
syn_reset_ms(uint32_t active_ms, uint32_t delay_ms)
{
	/* DTB: reset-active-ms 10, reset-delay-ms 80; DT reset state is
	 * drive 8, bias-disable, output-high (ts_reset_active). */
	gpio_output(PIN_RESET, false, PULL_NONE, 8);
	syn_sleep_ms(active_ms);
	gpio_output(PIN_RESET, true, PULL_NONE, 8);
	syn_sleep_ms(delay_ms);
	printf("synaptics: gate reset OK: reset gpio%u pulsed low %u ms + %u ms, irq gpio%u %s, reset level %u\n",
	    PIN_RESET, active_ms, delay_ms, PIN_INT, gpio_get(PIN_INT) ? "high" : "low",
	    gpio_get(PIN_RESET));
}

static void
syn_reset(void)
{
	syn_reset_ms(10, 80);
}

/* v84 pull probe, bitbang pins: does the controller drive MISO/IRQ, or do the
 * lines just follow our pull (dead / held in reset / tri-stated)? CS high
 * first (controller should tri-state MISO), then CS low with the clock idle. */
static void
probe_lines(const char *when)
{
	unsigned miso_up, miso_down, miso_cs_low, irq_up, irq_down;

	bitbang_init();
	pin_configure_egpio("probe miso pull-up", PIN_DATA0, 0, PULL_UP, 2, false);
	syn_sleep_ms(2);
	miso_up = gpio_get(PIN_DATA0);
	pin_configure_egpio("probe miso pull-down", PIN_DATA0, 0, PULL_DOWN, 2, false);
	syn_sleep_ms(2);
	miso_down = gpio_get(PIN_DATA0);
	pin_configure_egpio("probe miso pull-up", PIN_DATA0, 0, PULL_UP, 2, false);
	gpio_set(PIN_CS, false);
	syn_sleep_ms(2);
	miso_cs_low = gpio_get(PIN_DATA0);
	gpio_set(PIN_CS, true);
	gpio_configure(PIN_INT, 0, PULL_UP, 8, false);
	syn_sleep_ms(2);
	irq_up = gpio_get(PIN_INT);
	gpio_configure(PIN_INT, 0, PULL_DOWN, 8, false);
	syn_sleep_ms(2);
	irq_down = gpio_get(PIN_INT);
	gpio_configure(PIN_INT, 0, PULL_UP, 8, false);
	pin_configure_egpio("probe miso restore", PIN_DATA0, 0, PULL_NONE, 2, false);
	printf("synaptics: gate probe %s: miso pull-up %u pull-down %u cs-low+pull-up %u; irq pull-up %u pull-down %u (following the pull = not driven)\n",
	    when, miso_up, miso_down, miso_cs_low, irq_up, irq_down);
}

/* v87: drain whatever message already waits (irq low) before identify, so a
 * stale status/report cannot be mistaken for the identify answer. Bounded;
 * an unframed read ends the drain. v88: a drained identify message (code
 * 0x10, or code 0x01 with the >=24-byte identify payload - v87 drained
 * exactly that, 28 bytes naming S3910VA0A0) is identify success itself:
 * stop draining at once, keep it in msg_buf, and let the caller skip the
 * IDENTIFY command and every further attempt. A drained touch report is
 * decoded, not discarded. */
static bool
drain_pending(const char *how)
{
	for (int i = 0; i < 8 && !gpio_get(PIN_INT); i++) {
		uint32_t len = 0;
		int code = read_message(&len);

		printf("synaptics: gate v87 drain %s: pending code %#x, %u bytes, irq %s\n",
		    how, code, len, gpio_get(PIN_INT) ? "high" : "low");
		if ((code == REPORT_IDENTIFY || code == 0x01) && len >= 24) {
			printf("synaptics: gate v88 drain %s identify OK: code %#x, %u bytes, no IDENTIFY command or further attempt/reset/VIN\n",
			    how, code, len);
			return true;
		}
		if (code == REPORT_TOUCH) {
			handle_touch(msg_buf + 4, len);
		}
		if (code < 0) {
			break;
		}
	}
	return false;
}

/* One identify attempt, v87 reference order: drain pending, IDENTIFY (0x02);
 * if that brought a status (or nothing) instead of the identify message,
 * RUN_APPLICATION (0x14), then IDENTIFY again. command_wait keeps waiting
 * for the identify message after a status, so a status-then-identify
 * answer succeeds inside the first wait. True only on a real identify. */
static bool
try_identify(const char *how)
{
	uint32_t len = 0;
	int code;

	if (drain_pending(how)) {
		char part[17] = { 0 };

		memcpy(part, msg_buf + 4 + 2, 16);
		printf("synaptics: gate identify OK (%s, drained): version %u mode %u part '%s'\n", how,
		    msg_buf[4], msg_buf[5], part);
		return true;
	}
	code = command_wait(TCM_IDENTIFY, NULL, 0, REPORT_IDENTIFY, &len);
	if (code != REPORT_IDENTIFY) {
		printf("synaptics: gate identify %s: identify code %#x, trying run-application 0x14\n",
		    how, code);
		code = command_wait(TCM_RUN_APPLICATION, NULL, 0, REPORT_IDENTIFY, &len);
	}
	if (code != REPORT_IDENTIFY) {
		printf("synaptics: gate identify %s: run-application code %#x, trying identify 0x2 again\n",
		    how, code);
		code = command_wait(TCM_IDENTIFY, NULL, 0, REPORT_IDENTIFY, &len);
	}
	if (code == REPORT_IDENTIFY && len >= 24) {
		char part[17] = { 0 };
		memcpy(part, msg_buf + 4 + 2, 16);
		printf("synaptics: gate identify OK (%s): version %u mode %u part '%s'\n", how,
		    msg_buf[4], msg_buf[5], part);
		return true;
	}
	printf("synaptics: gate identify FAIL (%s): code %#x, %u bytes\n", how, code, len);
	return false;
}

/* v87 GENI pin mux with eGPIO enable. Attempt (a) OE=1: miso 0x1844,
 * mosi/clk/cs 0x1a44. Attempt (c) OE=0: 0x1844 on all four (the engine may
 * drive the remote pad itself and want the local output off). Function 1 is
 * qup4_se0 (pinctrl-kaanapali gpio48-51), drive 4 mA, bias-disable per DTB. */
static void
geni_pins(bool output_enable)
{
	pin_configure_egpio("geni miso", PIN_DATA0, 1, PULL_NONE, 4, false);
	pin_configure_egpio("geni mosi", PIN_DATA1, 1, PULL_NONE, 4, output_enable);
	pin_configure_egpio("geni clk", PIN_CLK, 1, PULL_NONE, 4, output_enable);
	pin_configure_egpio("geni cs", PIN_CS, 1, PULL_NONE, 4, output_enable);
	log_pin_cfg(output_enable ? "geni-egpio-oe1" : "geni-egpio-oe0");
	printf("synaptics: gate v87 geni egpio enable, oe %u\n", output_enable);
}

/* v89: read the firmware touch-report-config (GET 0x25), set the
 * reference default config (SET 0x26: FOREACH_ACTIVE_OBJECT, then
 * index 4, classification 4, x 16, y 16, z 8, x-width 12, y-width 12,
 * FOREACH_END, END - 9 bytes an object), then read it back (GET 0x25)
 * and verify it matches byte for byte. The verified default becomes
 * the parser config; on any SET/verify failure the firmware config
 * from the first GET is the parser config instead (the generic parser
 * decodes either). If neither is known, reports are raw-logged only. */
static void
configure_touch_report(void)
{
	static const uint8_t default_config[] = {
		CFG_FOREACH_ACTIVE_OBJECT,
		CFG_OBJECT_INDEX, 4,
		CFG_CLASSIFICATION, 4,
		CFG_X, 16,
		CFG_Y, 16,
		CFG_Z, 8,
		CFG_X_WIDTH, 12,
		CFG_Y_WIDTH, 12,
		CFG_FOREACH_END,
		CFG_END,
	};
	uint8_t fw_config[128] = { 0 };
	uint8_t got_config[128] = { 0 };
	uint32_t fw_len = 0, got_len = 0, len = 0;
	bool fw_known = false, got_known = false;
	struct config_layout layout;
	int code;

	code = command_wait(TCM_GET_TOUCH_REPORT_CONFIG, NULL, 0, 0x01, &len);
	if (code == 0x01 && len > 0 && len <= sizeof(fw_config)) {
		memcpy(fw_config, msg_buf + 4, len);
		fw_len = len;
		fw_known = config_layout_parse(fw_config, fw_len, &layout);
		printf("synaptics: gate v89 get config OK: code %#x, %u bytes, valid %d, loop kind %u, object %u bits\n",
		    code, fw_len, fw_known, layout.loop_kind, layout.object_bits);
		log_config_bytes("firmware", fw_config, fw_len);
	} else {
		printf("synaptics: gate v89 get config FAIL: code %#x, %u bytes\n", code, len);
	}

	code = command_wait(TCM_SET_TOUCH_REPORT_CONFIG, default_config,
	    sizeof(default_config), 0x01, &len);
	printf("synaptics: gate v89 set config default %u bytes answered code %#x, %u bytes\n",
	    (unsigned)sizeof(default_config), code, len);

	len = 0;
	code = command_wait(TCM_GET_TOUCH_REPORT_CONFIG, NULL, 0, 0x01, &len);
	/* v90: the read-back is the controller's fixed 128-byte buffer
	 * (v89 proved it: first 17 bytes exactly the default config,
	 * stale non-zero tail after CFG_END), so len >= the default
	 * with the first sizeof(default_config) bytes matching is
	 * verify OK - v89's len == 17 check called that a mismatch
	 * and left the parser config unknown. */
	if (code == 0x01 && len >= sizeof(default_config) &&
	    memcmp(msg_buf + 4, default_config, sizeof(default_config)) == 0) {
		memcpy(report_config, default_config, sizeof(default_config));
		report_config_len = sizeof(default_config);
		report_config_known = true;
		printf("synaptics: gate v90 verify config OK: read-back %u bytes, first %u match the default config (fixed-buffer stale tail ignored), parser config is the default\n",
		    len, (unsigned)sizeof(default_config));
		log_config_bytes("parser(default)", report_config, report_config_len);
		return;
	}
	printf("synaptics: gate v90 verify config mismatch: code %#x, %u bytes (expected the %u-byte default at the head of the read-back)\n",
	    code, len, (unsigned)sizeof(default_config));
	if (code == 0x01 && len > 0 && len <= sizeof(got_config)) {
		memcpy(got_config, msg_buf + 4, len);
		got_len = len;
		got_known = config_layout_parse(got_config, got_len, &layout);
		printf("synaptics: gate v89 verify-got config valid %d, loop kind %u, object %u bits\n",
		    got_known, layout.loop_kind, layout.object_bits);
		log_config_bytes("verify-got", got_config, got_len);
	}

	/* SET/verify failed: the firmware config is the parser config;
	 * only if that was never read does a valid read-back config
	 * (whatever the controller actually holds now) take its place. */
	const uint8_t *src = NULL;
	uint32_t src_len = 0;
	const char *src_name = NULL;

	if (fw_known) {
		src = fw_config;
		src_len = fw_len;
		src_name = "firmware";
	} else if (got_known) {
		src = got_config;
		src_len = got_len;
		src_name = "verify-got";
	}
	if (src != NULL) {
		memcpy(report_config, src, src_len);
		report_config_len = src_len;
		report_config_known = true;
		printf("synaptics: gate v89 parser config fallback: %s config, %u bytes\n",
		    src_name, src_len);
		log_config_bytes("parser(fallback)", report_config, report_config_len);
	} else {
		report_config_len = 0;
		report_config_known = false;
		printf("synaptics: gate v89 parser config unknown: touch reports raw only, not posted\n");
	}
}

static bool
bring_up(void)
{
	printf("synaptics: gate start: engine %#x, MISO gpio%u MOSI gpio%u CLK gpio%u CS gpio%u, irq gpio%u, reset gpio%u, io supply %s, coordinates %ux%u\n",
	    WIRED->serial_engine, PIN_DATA0, PIN_DATA1, PIN_CLK, PIN_CS, PIN_INT, PIN_RESET,
	    WIRED->io_supply, panel_x, panel_y);
	printf("synaptics: pins as found cfg miso %#x mosi %#x clk %#x cs %#x int %#x reset %#x\n",
	    rd(GPIO_CFG(PIN_DATA0)), rd(GPIO_CFG(PIN_DATA1)), rd(GPIO_CFG(PIN_CLK)), rd(GPIO_CFG(PIN_CS)),
	    rd(GPIO_CFG(PIN_INT)), rd(GPIO_CFG(PIN_RESET)));
	/* v87 power order per reference, reset held low throughout: VDDI
	 * (I/O supply) vote first, then AVDD, then the DTB 200 ms
	 * power-delay settle before reset is released. v81-v86 switched
	 * AVDD before the VDDI vote and settled after the pin mux. */
	gpio_output(PIN_RESET, false, PULL_UP, 8);
	gpio_configure(PIN_INT, 0, PULL_UP, 8, false);
	printf("synaptics: gate v87 power: reset held low, VDDI vote first, then AVDD, 200 ms settle\n");
	if (WIRED->io_supply != NULL && !supply_on(WIRED->io_supply, 1800)) {
		printf("synaptics: continuing without the supply vote (it may already be on)\n");
	}
	if (!avdd_on()) {
		printf("synaptics: continuing without AVDD switched (gate avdd FAIL above)\n");
	}
	syn_sleep_ms(200);

	/* v87 attempts, in order, one run: (a) GENI+eGPIO+OE=1, (b) bitbang+
	 * eGPIO+OE=1 (drive 4 mA, CS setup/hold 60 us), (c) GENI+eGPIO+OE=0.
	 * GENI setup: v77 found the pins as GPIO (function 0) and never muxed
	 * them; pinctrl-kaanapali.c gpio48-51 funcs are [gpio, qup4_se0, ...],
	 * so qup4_se0 is function 1; DTB drive-strength 4 mA, bias-disable.
	 * Each attempt resets the controller before identify; the transport
	 * that identifies stays selected for polling. */
	using_geni = false;
	bool geni_ready = false;

	if (clocks_on()) {
		const char *problem = geni_spi_init(6000000);
		printf("synaptics: gate engine: fw %#x if-disable %#x hw-param %#x -> %s\n",
		    rd(GENI_FW_REVISION_RO), rd(GENI_IF_DISABLE_RO), rd(SE_HW_PARAM_0),
		    problem ? problem : "ready");
		if (problem == NULL) {
			geni_ready = true;
			printf("synaptics: gate spi regs: cpol %#x cpha %#x demux-sel %#x demux-inv %#x trans-cfg %#x delay %#x clk-cfg %#x output-ctrl %#x\n",
			    rd(SPI_CPOL), rd(SPI_CPHA), rd(SPI_DEMUX_SEL), rd(SPI_DEMUX_OUTPUT_INV),
			    rd(SPI_TRANS_CFG), rd(SPI_DELAY_COUNTERS), rd(GENI_SER_M_CLK_CFG),
			    rd(GENI_OUTPUT_CTRL));
			printf("synaptics: gate spi OK: GENI FIFO ready, source %u Hz\n",
			    se_source_hz);
		}
	}

	uint32_t len = 0;
	int code;
	bool identified = false;

	if (geni_ready) {
		printf("synaptics: gate v87 attempt a: GENI + egpio + oe1\n");
		geni_pins(true);
		spi_transfer = geni_transfer;
		using_geni = true;
		syn_reset();
		identified = try_identify("GENI egpio oe1");
	}
	if (!identified) {
		printf("synaptics: gate v87 attempt b: bitbang + egpio + oe1, drive 4 mA, CS 60 us\n");
		using_geni = false;
		bitbang_init();
		spi_transfer = bitbang_transfer;
		printf("synaptics: gate spi OK: SPI mode 0 by hand on gpio%u/%u/%u/%u\n",
		    PIN_DATA0, PIN_DATA1, PIN_CLK, PIN_CS);
		syn_reset();
		identified = try_identify("bitbang egpio oe1");
	}
	if (!identified && geni_ready) {
		printf("synaptics: gate v87 attempt c: GENI + egpio + oe0\n");
		geni_pins(false);
		spi_transfer = geni_transfer;
		using_geni = true;
		syn_reset();
		identified = try_identify("GENI egpio oe0");
	}
	if (!identified) {
		/* v84: every remaining plausible gate in this same run, in order:
		 * line-drive probe, long reset, as-found AVDD VIN. v88: these
		 * run on bitbang pins, so the transport flag and transfer
		 * function say bitbang too (v87 left GENI polling over
		 * bitbang pins). */
		probe_lines("after identify FAIL");
		using_geni = false;
		spi_transfer = bitbang_transfer;
		syn_reset_ms(20, 200);
		identified = try_identify("bitbang, long reset");
	}
	if (!identified && avdd_found_vin >= 0 && avdd_found_vin != 1) {
		printf("synaptics: gate avdd: DT power-source VIN 1 got no answer; retrying with as-found VIN %d\n",
		    avdd_found_vin);
		if (avdd_set_vin(avdd_found_vin)) {
			syn_sleep_ms(200);
			syn_reset();
			identified = try_identify("bitbang, as-found VIN");
			if (!identified) {
				avdd_set_vin(1);
				printf("synaptics: gate avdd: as-found VIN also silent; VIN restored to DT 1\n");
			}
		}
	}
	if (!identified) {
		probe_lines("final");
		if (geni_ready) {
			/* v88: GENI+eGPIO+OE=1 is the transport proven to
			 * answer (v87); restore its pin mux so app-info,
			 * enable and polling run on GENI pins with the GENI
			 * transfer, never GENI polling over bitbang pins. */
			geni_pins(true);
			spi_transfer = geni_transfer;
			using_geni = true;
			printf("synaptics: gate v88 identify FAIL: GENI egpio oe1 pins/transport restored for app-info/enable/polling\n");
		}
		printf("synaptics: gate identify FAIL: no framed answer on either transport; polling anyway\n");
	} else {
		/* v88: identified - no further attempt, reset or VIN change;
		 * app-info, enable and polling stay on this transport and
		 * pin mux exactly as they are. */
		printf("synaptics: gate v88 identify OK: app-info/enable/polling stay on %s transport, pins unchanged\n",
		    using_geni ? "GENI" : "bitbang");
	}

	code = command_wait(TCM_GET_APPLICATION_INFO, NULL, 0, 0x01, &len);
	if (code >= 0) {
		log_full("app-info", msg_buf + 4, len);
	}
	if (code >= 0 && len >= 36) {
		const uint8_t *p = msg_buf + 4;
		unsigned mx = p[32] | ((unsigned)p[33] << 8);
		unsigned my = p[34] | ((unsigned)p[35] << 8);
		printf("synaptics: gate app-info: code %#x status %u, max %ux%u\n", code,
		    p[2] | ((unsigned)p[3] << 8), mx, my);
		if (mx >= 100 && my >= 100) {
			panel_x = mx;
			panel_y = my;
		}
	} else {
		printf("synaptics: gate app-info: code %#x, %u bytes (board coordinates kept)\n", code, len);
	}

	/* v89: touch-report-config get/set/verify before enabling, so
	 * the first report already decodes under a known layout */
	configure_touch_report();

	/* enable touch reporting: with the report id, then bare if refused */
	const uint8_t report_id = REPORT_TOUCH;
	code = command_wait(TCM_ENABLE_REPORT, &report_id, 1, 0x01, &len);
	if (code != 0x01) {
		printf("synaptics: gate enable: with report id answered %#x, trying bare\n", code);
		code = command_wait(TCM_ENABLE_REPORT, NULL, 0, 0x01, &len);
	}
	printf("synaptics: gate enable %s: status %#x; touchscreen ready, polling irq gpio%u\n",
	    code == 0x01 ? "OK" : "unconfirmed", code, PIN_INT);
	return true;
}

static bool looking_only;

static void
syn_thread(__unused void *parameter, __unused wait_result_t result)
{
	tlmm = ml_io_map(hakios_board()->pins.tlmm, TLMM_SIZE);
	gcc = ml_io_map(GCC_PHYS, GCC_SIZE);
	se = ml_io_map(WIRED->serial_engine, 0x4000);
	rsc = ml_io_map(RSC_PHYS, RSC_SIZE);
	cmd_db = ml_io_map_wcomb(CMD_DB_PHYS, CMD_DB_SIZE);
	if (!tlmm || !gcc || !se || !rsc || !cmd_db) {
		printf("synaptics: gate map FAIL: tlmm %p gcc %p se %p rsc %p cmd_db %p\n",
		    (void *)tlmm, (void *)gcc, (void *)se, (void *)rsc, (void *)cmd_db);
		thread_terminate(current_thread());
		return;
	}
	if (looking_only) {
		printf("synaptics: looking only (touchscreen=-1): votes %#x, pins cfg clk %#x cs %#x int %#x reset %#x; nothing powered or sent\n",
		    rd(GCC_VOTE), rd(GPIO_CFG(PIN_CLK)), rd(GPIO_CFG(PIN_CS)), rd(GPIO_CFG(PIN_INT)),
		    rd(GPIO_CFG(PIN_RESET)));
		thread_terminate(current_thread());
		return;
	}
	/* v78: stay out of SpringBoard's startup race. v76's exact config gave both a
	 * steady lock screen and logo blink (per-boot main-queue/synchronous-XPC race);
	 * v77's bring-up ran through that window. Touch is not needed until the lock
	 * screen is up, so wait 45 s before touching supplies, clocks or pins. */
	printf("synaptics: gate defer: waiting 45 s before bring-up (lock screen first)\n");
	for (int i = 0; i < 45 && !__atomic_load_n(&leaving, __ATOMIC_SEQ_CST); i++) {
		syn_sleep_ms(1000);
	}
	__atomic_store_n(&busy, true, __ATOMIC_SEQ_CST);
	bring_up();
	__atomic_store_n(&busy, false, __ATOMIC_SEQ_CST);

	{
		int32_t buttons = 0;
		bool asked = PE_parse_boot_argn("buttons", &buttons, sizeof(buttons));

		printf("synaptics: gate buttons: buttons bootarg %s (%d); button events %s\n",
		    asked ? "present" : "absent", buttons,
		    asked && buttons == 1 ? "from the buttons driver" :
		    "will not appear (bootargs unchanged)");
	}
	for (unsigned tick = 1, irq_low_ticks = 0; !__atomic_load_n(&leaving, __ATOMIC_SEQ_CST); tick++) {
		bool pending = !gpio_get(PIN_INT), active = false;
		if (pending) {
			irq_low_ticks++;
		}
		for (unsigned id = 0; id < SYNAPTICS_CONTACTS; id++) {
			active |= contact[id].down;
		}
		if (pending || active || tick % 250 == 0) { /* v78: irq-driven; 2 s fallback read only */
			__atomic_store_n(&busy, true, __ATOMIC_SEQ_CST);
			seen.polls++;
			uint32_t len = 0;
			int code = read_message(&len);
			if (code == REPORT_TOUCH) {
				handle_touch(msg_buf + 4, len);
			} else if (code >= 0 && seen.reports == 0) {
				printf("synaptics: message code %#x, %u bytes, while polling\n", code, len);
			}
			__atomic_store_n(&busy, false, __ATOMIC_SEQ_CST);
		}
		if (tick % (125 * 30) == 0) {
			printf("synaptics: polls %u, messages %u, touch reports %u, undecodable %u, posted %u, irq %s (low ticks %u), miso %u reset %u, transport %s\n",
			    seen.polls, seen.messages, seen.reports, seen.bad, seen.posted,
			    gpio_get(PIN_INT) ? "high" : "low", irq_low_ticks,
			    gpio_get(PIN_DATA0), gpio_get(PIN_RESET), using_geni ? "GENI" : "by hand");
			printf("synaptics: gate v91 gestures %u (swipe-up %u, swipe-down %u, tap %u, drag %u, bottom-edge start %u, logged %u)\n",
			    seen.gestures, seen.swipe_up, seen.swipe_down, seen.tap,
			    seen.drag, seen.bottom_edge, seen.gesture_logged);
		}
		syn_sleep_ms(8);
	}
	thread_terminate(current_thread());
}

void
hakios_synaptics_init(void)
{
	int32_t enabled = 1;
	thread_t thread;

	/* on by the board feature alone; touchscreen=0 off, -1 looks only */
	if (PE_parse_boot_argn("touchscreen", &enabled, sizeof(enabled)) && enabled == 0) {
		printf("synaptics: touchscreen=0, not started\n");
		return;
	}
	looking_only = enabled == -1;
	if (hakios_board()->pins.tlmm == 0 || hakios_board()->clocks.gcc == 0 ||
	    hakios_board()->rpmh.cmd_db == 0 || WIRED->serial_engine == 0) {
		printf("synaptics: disabled: board/SoC file does not say pins, clocks, RPMh or the engine\n");
		return;
	}
	panel_x = WIRED->max_x ? WIRED->max_x : 1271;
	panel_y = WIRED->max_y ? WIRED->max_y : 2771;
	if (kernel_thread_start(syn_thread, NULL, &thread) == KERN_SUCCESS) {
		thread_deallocate(thread);
		printf("synaptics: thread started (gate thread OK)\n");
	} else {
		printf("synaptics: gate thread FAIL: cannot start\n");
	}
}

void
hakios_synaptics_quiesce(void)
{
	__atomic_store_n(&leaving, true, __ATOMIC_SEQ_CST);
	for (int i = 0; i < 100 && __atomic_load_n(&busy, __ATOMIC_SEQ_CST); i++) {
		spin_us(1000);
	}
	if (__atomic_load_n(&in_transfer, __ATOMIC_SEQ_CST) && using_geni && se) {
		geni_recover();
	}
}
