/*
 * Demo gallery for the 6x10 RGB WS2812 Matrix on the XIAO nRF54L15.
 *
 * Cycles through several small, self-contained patterns. Each demo_* function
 * is independent -- copy whichever one you like into your own project. They all
 * use the tiny driver in ws2812_matrix.c / .h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "ws2812_matrix.h"

#include <zephyr/kernel.h>

/* 0..255 per channel. 60 LEDs at full white is ~3.6 A, so stay dim on USB. */
#define BRIGHT 40

/* Simple hue -> RGB. h in degrees (wraps), output scaled to peak value v. */
static void hue_rgb(int h, uint8_t v, uint8_t *r, uint8_t *g, uint8_t *b)
{
	h = ((h % 360) + 360) % 360;

	int region = h / 60;
	int rise = (v * (h % 60)) / 60;
	int fall = v - rise;

	switch (region) {
	case 0:  *r = v;    *g = rise; *b = 0;    break;
	case 1:  *r = fall; *g = v;    *b = 0;    break;
	case 2:  *r = 0;    *g = v;    *b = rise; break;
	case 3:  *r = 0;    *g = fall; *b = v;    break;
	case 4:  *r = rise; *g = 0;    *b = v;    break;
	default: *r = v;    *g = 0;    *b = fall; break;
	}
}

/* 3x5 pixel font for digits 0-9. One byte per row, low 3 bits, MSB = left. */
static const uint8_t digit_font[10][5] = {
	{ 0b111, 0b101, 0b101, 0b101, 0b111 }, /* 0 */
	{ 0b010, 0b110, 0b010, 0b010, 0b111 }, /* 1 */
	{ 0b111, 0b001, 0b111, 0b100, 0b111 }, /* 2 */
	{ 0b111, 0b001, 0b111, 0b001, 0b111 }, /* 3 */
	{ 0b101, 0b101, 0b111, 0b001, 0b001 }, /* 4 */
	{ 0b111, 0b100, 0b111, 0b001, 0b111 }, /* 5 */
	{ 0b111, 0b100, 0b111, 0b101, 0b111 }, /* 6 */
	{ 0b111, 0b001, 0b010, 0b100, 0b100 }, /* 7 */
	{ 0b111, 0b101, 0b111, 0b101, 0b111 }, /* 8 */
	{ 0b111, 0b101, 0b111, 0b001, 0b111 }, /* 9 */
};

/* Draw one digit with its top-left corner at (x0, y0). */
static void draw_digit(int d, int x0, int y0, uint8_t r, uint8_t g, uint8_t b)
{
	if (d < 0 || d > 9) {
		return;
	}

	for (int row = 0; row < 5; row++) {
		for (int col = 0; col < 3; col++) {
			if (digit_font[d][row] & (1 << (2 - col))) {
				ws2812_matrix_set_xy(x0 + col, y0 + row, r, g, b);
			}
		}
	}
}

/* Draw 0-9 as a centered glyph, or 10-99 as a two-digit pair. */
static void draw_number(int value, uint8_t r, uint8_t g, uint8_t b)
{
	int y0 = (WS2812_MATRIX_ROWS - 5) / 2;

	if (value < 10) {
		draw_digit(value, (WS2812_MATRIX_COLS - 3) / 2, y0, r, g, b);
	} else {
		draw_digit((value / 10) % 10, 1, y0, r, g, b);
		draw_digit(value % 10, 5, y0, r, g, b);
	}
}

/* A single dot that walks each 10-LED row, then drops to the next row. */
static void demo_scroll_dot(void)
{
	for (int y = 0; y < WS2812_MATRIX_ROWS; y++) {
		for (int x = 0; x < WS2812_MATRIX_COLS; x++) {
			ws2812_matrix_clear();
			ws2812_matrix_set_xy(x, y, 0, BRIGHT, 0);
			ws2812_matrix_show();
			k_msleep(60);
		}
	}
}

/* Fill the whole panel red, then green, then blue. */
static void demo_color_fill(void)
{
	static const uint8_t colors[][3] = {
		{ BRIGHT, 0, 0 },
		{ 0, BRIGHT, 0 },
		{ 0, 0, BRIGHT },
	};

	for (size_t c = 0; c < ARRAY_SIZE(colors); c++) {
		ws2812_matrix_clear();
		for (int x = 0; x < WS2812_MATRIX_COLS; x++) {
			for (int y = 0; y < WS2812_MATRIX_ROWS; y++) {
				ws2812_matrix_set_xy(x, y, colors[c][0],
						     colors[c][1], colors[c][2]);
			}
		}
		ws2812_matrix_show();
		k_msleep(600);
	}
}

/* Fill the panel column by column, then clear it the same way. */
static void demo_column_wipe(void)
{
	for (int pass = 0; pass < 2; pass++) {
		uint8_t b = (pass == 0) ? BRIGHT : 0;

		for (int x = 0; x < WS2812_MATRIX_COLS; x++) {
			for (int y = 0; y < WS2812_MATRIX_ROWS; y++) {
				ws2812_matrix_set_xy(x, y, 0, 0, b);
			}
			ws2812_matrix_show();
			k_msleep(60);
		}
	}
}

/* A hue gradient across the columns that scrolls sideways over time. */
static void demo_rainbow(void)
{
	for (int t = 0; t < 120; t++) {
		ws2812_matrix_clear();
		for (int x = 0; x < WS2812_MATRIX_COLS; x++) {
			uint8_t r, g, b;

			hue_rgb((x * 36) + (t * 6), BRIGHT, &r, &g, &b);
			for (int y = 0; y < WS2812_MATRIX_ROWS; y++) {
				ws2812_matrix_set_xy(x, y, r, g, b);
			}
		}
		ws2812_matrix_show();
		k_msleep(40);
	}
}

/* A dot that ping-pongs back and forth along the middle row. */
static void demo_bounce(void)
{
	int y = WS2812_MATRIX_ROWS / 2;
	int x = 0;
	int dir = 1;

	for (int t = 0; t < 60; t++) {
		ws2812_matrix_clear();
		ws2812_matrix_set_xy(x, y, BRIGHT, 0, BRIGHT);
		ws2812_matrix_show();
		k_msleep(70);

		x += dir;
		if (x == 0 || x == WS2812_MATRIX_COLS - 1) {
			dir = -dir;
		}
	}
}

/* A solid color that fades up and back down ("breathing"). */
static void demo_breathe(void)
{
	for (int step = 0; step < 64; step++) {
		int level = (step < 32) ? (step * 2) : ((63 - step) * 2);

		ws2812_matrix_clear();
		for (int x = 0; x < WS2812_MATRIX_COLS; x++) {
			for (int y = 0; y < WS2812_MATRIX_ROWS; y++) {
				ws2812_matrix_set_xy(x, y, 0, level, level / 3);
			}
		}
		ws2812_matrix_show();
		k_msleep(40);
	}
}

/* Count up 0..10, holding each number on screen for a moment. */
static void demo_counter(void)
{
	for (int n = 0; n <= 10; n++) {
		ws2812_matrix_clear();
		draw_number(n, 0, 0, BRIGHT);
		ws2812_matrix_show();
		k_msleep(700);
	}
}

int main(void)
{
	int err = ws2812_matrix_init();

	if (err) {
		printk("ws2812_matrix_init failed: %d\n", err);
		return 0;
	}

	printk("6x10 WS2812 matrix demo running\n");

	ws2812_matrix_clear();
	ws2812_matrix_show();

	while (1) {
		demo_scroll_dot();
		demo_color_fill();
		demo_column_wipe();
		demo_rainbow();
		demo_bounce();
		demo_breathe();
		demo_counter();
	}

	return 0;
}
