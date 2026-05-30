# 6x10 RGB WS2812 Matrix for XIAO nRF54L15

[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)

![The 6x10 RGB WS2812 matrix running the rainbow demo on a XIAO nRF54L15](docs/images/rainbow-demo.jpg)

Open-source examples and documentation for driving the **Seeed Studio 6x10 RGB
Matrix for XIAO** (60 WS2812 LEDs) from a **Seeed Studio XIAO nRF54L15 / nRF54L15
Sense** using **Zephyr / the nRF Connect SDK**.

Seeed's own material covers the Arduino + Adafruit NeoPixel path well, but there
is almost nothing out there about driving this panel from Zephyr on the
nRF54L15 — and the parts that bite you (the stock WS2812 SPI driver not lighting
the panel, the exact pixel wiring, first-pixel corruption, flicker, dim pixels)
are undocumented. This repo fills that gap with a small, reusable bit-bang
driver that handles those quirks — each one is explained in the driver's source
comments — plus a runnable demo gallery and hardware/pixel-mapping docs.

> **Status:** community resource, reverse-engineered from a working build. The
> pixel mapping in particular was determined empirically — corrections via
> issues/PRs are very welcome.

## The short version

| | |
|---|---|
| LEDs | 60 × WS2812 (WS2812B-compatible), GRB, 800 kHz |
| Layout | 6 rows × 10 columns, wired as 10 runs of 6 (plain raster, **not** serpentine) |
| Data pin on XIAO | `A0` / `D0` → on the nRF54L15 that is **`P1.04`** (`gpio1`, pin 4) |
| Power | 5 V recommended; runs at 3.3 V at reduced brightness |
| Working Zephyr driver | **GPIO bit-bang** (the stock `worldsemi,ws2812-spi` driver did *not* light this panel on nRF54L15) |
| Built with | nRF Connect SDK **v3.1.0** (the version used here; other versions untested) |

## What's here

```
docs/
  hardware.md         Specs, pinout, power, wiring, chaining
  pixel-mapping.md    How the 60 LEDs map to (x, y) — the part Seeed doesn't publish
  wiring.svg          Wiring diagram
examples/
  zephyr/
    ws2812_matrix_demo/   A buildable nRF Connect SDK app: reusable bit-bang
                          driver (ws2812_matrix.c/.h) + a gallery of demo patterns
```

## Quick start (Zephyr / nRF Connect SDK)

![Wiring diagram: XIAO nRF54L15 to the 6x10 matrix — 5V to VCC, GND to GND, D0/A0 to DIN](docs/wiring.svg)

1. Wire the panel's `DIN` to XIAO `D0` (`P1.04`), plus `5V`/`VCC` and `GND`.
2. Build and flash the demo (nRF Connect SDK v3.1.0, board target
   `xiao_nrf54l15/nrf54l15/cpuapp`):

   ```sh
   west build -b xiao_nrf54l15/nrf54l15/cpuapp examples/zephyr/ws2812_matrix_demo \
     -- -DBOARD_ROOT=/path/to/platform-seeedboards/zephyr
   west flash
   ```

   See [examples/zephyr/ws2812_matrix_demo/README.md](examples/zephyr/ws2812_matrix_demo/README.md)
   for board-package setup and flashing notes (incl. an OpenOCD path).

3. You should see a green dot scroll across the panel, then a gallery of
   patterns (color fills, a column wipe, a rainbow, a bouncing dot, a breathe,
   and a 0–10 counter).

Use the driver in your own app:

```c
#include "ws2812_matrix.h"

ws2812_matrix_init();
ws2812_matrix_clear();
ws2812_matrix_set_xy(3, 2, 0, 40, 0);  /* column 3, row 2, dim green */
ws2812_matrix_show();
```

## Examples

The demo app cycles through a gallery of patterns — each is a short,
well-commented function you can lift straight into your own project:

| Pattern | What it does |
|---|---|
| Scrolling dot | A single pixel sweeps each 10-LED row, then drops to the next |
| Color fills | Full-panel red, then green, then blue |
| Column wipe | Fills and clears the panel column by column |
| Rainbow | A scrolling hue gradient across the columns |
| Bounce | A dot ping-pongs along the middle row |
| Breathe | A solid color fades in and out |
| Counter | Counts 0 to 10, with a small 3×5 digit font |

They all use the same little driver (`ws2812_matrix.c` / `.h`). See
[examples/zephyr/ws2812_matrix_demo/](examples/zephyr/ws2812_matrix_demo/).

## Good to know

- This panel is driven with a **GPIO bit-bang on `P1.04`**, not the stock
  `worldsemi,ws2812-spi` driver (which didn't light it on the nRF54L15). The
  driver handles the WS2812 timing quirks for you — it runs from RAM, configures
  the pin once, and only re-transmits when the image changes.
- The panel is a **plain raster, not serpentine**: `index = x * 6 + y`. See
  [docs/pixel-mapping.md](docs/pixel-mapping.md).

## Hardware

- [Seeed Studio 6x10 RGB Matrix for XIAO product page](https://www.seeedstudio.com/6x10-RGB-MATRIX-for-XIAO-p-5771.html)
- [Seeed wiki: Getting Started with 6x10 RGB MATRIX for XIAO](https://wiki.seeedstudio.com/rgb_matrix_for_xiao/)
- [Seeed Studio XIAO nRF54L15 product page](https://www.seeedstudio.com/XIAO-nRF54L15-p-6493.html) (Sense variant adds an IMU)
- [Seeed wiki: XIAO nRF54L15 Sense getting started](https://wiki.seeedstudio.com/xiao_nrf54l15_sense_getting_started/)

## Contributing

Found a different panel revision, a better timing value, or a correction to the
pixel map? Please open an issue or PR. Real measurements (especially from a
logic analyzer) are gold.

## License

MIT — see [LICENSE](LICENSE). This is an independent community project and is
not affiliated with or endorsed by Seeed Studio or Nordic Semiconductor.
