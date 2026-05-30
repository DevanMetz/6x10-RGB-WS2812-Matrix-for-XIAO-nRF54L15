/*
 * Minimal bit-bang driver for the Seeed 6x10 RGB WS2812 Matrix for XIAO,
 * targeting the XIAO nRF54L15 (data on P1.04 = XIAO D0/A0).
 *
 * SPDX-License-Identifier: MIT
 */

/**
 * @file
 * @brief Bit-bang driver for the Seeed 6x10 RGB WS2812 matrix on XIAO nRF54L15.
 *
 * Usage: call ws2812_matrix_init() once, draw into the framebuffer with
 * ws2812_matrix_clear() / ws2812_matrix_set_xy() / ws2812_matrix_set_index(),
 * then push to the panel with ws2812_matrix_show().
 */

#ifndef WS2812_MATRIX_H_
#define WS2812_MATRIX_H_

#include <stdint.h>

/**
 * @defgroup ws2812_matrix WS2812 6x10 matrix driver
 * @{
 */

/** Number of columns (the 10-LED axis). */
#define WS2812_MATRIX_COLS 10
/** Number of rows (the 6-LED axis). */
#define WS2812_MATRIX_ROWS 6
/** Total pixel count (60). */
#define WS2812_MATRIX_PIXELS (WS2812_MATRIX_COLS * WS2812_MATRIX_ROWS)

/**
 * @brief Configure the data GPIO. Call once before any other function.
 *
 * @retval 0 on success.
 * @retval -ENODEV if the data pin (see app.overlay) is not ready.
 */
int ws2812_matrix_init(void);

/**
 * @brief Clear the framebuffer (all pixels off).
 *
 * Only touches the in-memory framebuffer; call ws2812_matrix_show() to push
 * the change to the panel.
 */
void ws2812_matrix_clear(void);

/**
 * @brief Set a pixel by linear chain index.
 *
 * @param index Pixel index, 0 to WS2812_MATRIX_PIXELS-1. Out-of-range values
 *              are ignored.
 * @param r Red channel, 0-255.
 * @param g Green channel, 0-255.
 * @param b Blue channel, 0-255.
 */
void ws2812_matrix_set_index(int index, uint8_t r, uint8_t g, uint8_t b);

/**
 * @brief Set a pixel by viewer coordinate.
 *
 * (x, y) is oriented for reading: x increases left to right, y top to bottom.
 * This maps onto the raw LED chain internally (see docs/pixel-mapping.md);
 * adjust the flip in the implementation if your panel is mounted differently.
 *
 * @param x Column, 0 (left) to WS2812_MATRIX_COLS-1 (right).
 * @param y Row, 0 (top) to WS2812_MATRIX_ROWS-1 (bottom).
 * @param r Red channel, 0-255.
 * @param g Green channel, 0-255.
 * @param b Blue channel, 0-255.
 *
 * Out-of-range coordinates are ignored.
 */
void ws2812_matrix_set_xy(int x, int y, uint8_t r, uint8_t g, uint8_t b);

/**
 * @brief Transmit the framebuffer to the panel, but only if it changed.
 *
 * A WS2812 holds its last latched frame, so re-sending an unchanged image is
 * unnecessary and can make a static frame flicker. This call skips the
 * transmission when nothing changed since the previous show. Use
 * ws2812_matrix_force_show() to transmit unconditionally.
 *
 * @retval 0 on success (including when nothing was sent because it was unchanged).
 * @retval -ENODEV if the data pin is not ready.
 */
int ws2812_matrix_show(void);

/**
 * @brief Transmit the framebuffer unconditionally, even if unchanged.
 *
 * @retval 0 on success.
 * @retval -ENODEV if the data pin is not ready.
 */
int ws2812_matrix_force_show(void);

/** @} */

#endif /* WS2812_MATRIX_H_ */
