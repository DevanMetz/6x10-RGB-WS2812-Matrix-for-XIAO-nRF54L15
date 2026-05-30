/*
 * Bit-bang WS2812 driver for the Seeed 6x10 RGB Matrix on the XIAO nRF54L15.
 *
 * Why bit-bang? On this SoC the stock worldsemi,ws2812-spi driver did not light
 * the panel, while a direct GPIO bit-bang on P1.04 is reliable. The comments
 * below explain each WS2812 quirk this code handles.
 *
 * SPDX-License-Identifier: MIT
 */

#include "ws2812_matrix.h"

#include <errno.h>
#include <string.h>

#include <zephyr/kernel.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/sys/util.h>
#include <zephyr/sys/util_macro.h>

#include <hal/nrf_gpio.h>

/*
 * Data line. XIAO D0/A0 == P1.04 == gpio1 pin 4.
 *
 * The one-time pin configuration goes through this devicetree spec, but the
 * timed waveform writes the GPIO port registers directly for cycle accuracy.
 * If you move the data line: update the zephyr,user node in app.overlay AND the
 * port/pin below (a different pin on port 1 only needs MATRIX_DIN_PIN changed;
 * a port-0 pin needs NRF_P0 instead of NRF_P1).
 */
#define MATRIX_DIN_PORT  NRF_P1
#define MATRIX_DIN_PIN   4
#define MATRIX_DIN_MASK  BIT(MATRIX_DIN_PIN)

static const struct gpio_dt_spec din =
	GPIO_DT_SPEC_GET(DT_PATH(zephyr_user), matrix_din_gpios);

struct rgb {
	uint8_t r;
	uint8_t g;
	uint8_t b;
};

static struct rgb framebuf[WS2812_MATRIX_PIXELS];
static struct rgb shadow[WS2812_MATRIX_PIXELS];
static bool have_shadow;

/*
 * WS2812 ~800 kHz bit timing in CPU NOPs (~1 cycle each; ~7.8 ns at 128 MHz on
 * the nRF54L15 app core). Roughly T0H ~0.3 us, T1H ~0.73 us. The "1" high time
 * is held a little above the part's minimum for margin -- a shorter value made
 * occasional bits read low and dimmed pixels. Field-tested values; if you must
 * change them, change ONE at a time and re-test (it is easy to over-correct).
 */
#define WS_T0H_NOPS 36
#define WS_T0L_NOPS 86
#define WS_T1H_NOPS 94
#define WS_T1L_NOPS 36

#define NOPS(i, _) "nop\n"
#define NOP_N_TIMES(n) LISTIFY(n, NOPS, ())

/*
 * The timed senders MUST run from RAM. Running from flash lets a cache miss
 * stall the first instruction of a frame, stretching pixel 0's first bit and
 * latching it on. __ramfunc places these in RAM at boot.
 */
__ramfunc static inline void ws_send_zero(void)
{
	__asm volatile(
		"str %[mask], [%[outset]]\n"
		NOP_N_TIMES(WS_T0H_NOPS)
		"str %[mask], [%[outclr]]\n"
		NOP_N_TIMES(WS_T0L_NOPS)
		:
		: [outset] "r" (&MATRIX_DIN_PORT->OUTSET),
		  [outclr] "r" (&MATRIX_DIN_PORT->OUTCLR),
		  [mask] "r" (MATRIX_DIN_MASK)
		: "memory");
}

__ramfunc static inline void ws_send_one(void)
{
	__asm volatile(
		"str %[mask], [%[outset]]\n"
		NOP_N_TIMES(WS_T1H_NOPS)
		"str %[mask], [%[outclr]]\n"
		NOP_N_TIMES(WS_T1L_NOPS)
		:
		: [outset] "r" (&MATRIX_DIN_PORT->OUTSET),
		  [outclr] "r" (&MATRIX_DIN_PORT->OUTCLR),
		  [mask] "r" (MATRIX_DIN_MASK)
		: "memory");
}

__ramfunc static void ws_send_byte(uint8_t value)
{
	for (int bit = 7; bit >= 0; bit--) {
		if ((value & BIT(bit)) != 0) {
			ws_send_one();
		} else {
			ws_send_zero();
		}
	}
}

/* Shift the whole framebuffer out in GRB order. */
__ramfunc static int ws_transmit(void)
{
	if (!gpio_is_ready_dt(&din)) {
		return -ENODEV;
	}

	/* Hold low >50 us to reset/latch before clocking the new frame. */
	MATRIX_DIN_PORT->OUTCLR = MATRIX_DIN_MASK;
	k_busy_wait(80);

	unsigned int key = irq_lock();

	for (size_t i = 0; i < WS2812_MATRIX_PIXELS; i++) {
		ws_send_byte(framebuf[i].g);
		ws_send_byte(framebuf[i].r);
		ws_send_byte(framebuf[i].b);
	}

	irq_unlock(key);
	k_busy_wait(80);

	return 0;
}

int ws2812_matrix_init(void)
{
	if (!gpio_is_ready_dt(&din)) {
		return -ENODEV;
	}

	/* Configure once. Reconfiguring per frame can glitch the line high
	 * just before data and corrupt pixel 0.
	 */
	return gpio_pin_configure_dt(&din, GPIO_OUTPUT_INACTIVE);
}

void ws2812_matrix_clear(void)
{
	memset(framebuf, 0, sizeof(framebuf));
}

void ws2812_matrix_set_index(int index, uint8_t r, uint8_t g, uint8_t b)
{
	if (index < 0 || index >= WS2812_MATRIX_PIXELS) {
		return;
	}

	framebuf[index].r = r;
	framebuf[index].g = g;
	framebuf[index].b = b;
}

void ws2812_matrix_set_xy(int x, int y, uint8_t r, uint8_t g, uint8_t b)
{
	if (x < 0 || x >= WS2812_MATRIX_COLS || y < 0 || y >= WS2812_MATRIX_ROWS) {
		return;
	}

	/*
	 * (x, y) is a viewer coordinate: x increases left->right and y top->
	 * bottom as you read the panel. The chain is wired as 10 runs of 6 (no
	 * serpentine), so the raw electrical index is col * ROWS + y; we flip x
	 * into that col so the coordinate matches reading orientation. If your
	 * panel is mounted the other way, drop the (COLS-1 - x) flip.
	 * See docs/pixel-mapping.md.
	 */
	int col = (WS2812_MATRIX_COLS - 1) - x;

	ws2812_matrix_set_index((col * WS2812_MATRIX_ROWS) + y, r, g, b);
}

int ws2812_matrix_show(void)
{
	if (have_shadow &&
	    memcmp(shadow, framebuf, sizeof(framebuf)) == 0) {
		return 0;
	}

	memcpy(shadow, framebuf, sizeof(framebuf));
	have_shadow = true;

	return ws_transmit();
}

int ws2812_matrix_force_show(void)
{
	memcpy(shadow, framebuf, sizeof(framebuf));
	have_shadow = true;

	return ws_transmit();
}
