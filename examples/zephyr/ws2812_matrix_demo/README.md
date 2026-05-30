# ws2812_matrix_demo (Zephyr / nRF Connect SDK)

A buildable nRF Connect SDK application that drives the Seeed 6x10 RGB WS2812
matrix from a XIAO nRF54L15 using a GPIO bit-bang. It contains:

- `src/ws2812_matrix.c` / `.h` — a small, reusable bit-bang driver you can drop
  into your own project.
- `src/main.c` — a demo (scrolling dot + color fills).

## Prerequisites

- nRF Connect SDK **v3.1.0** and its toolchain (the version used here; other
  versions untested).
- The **Seeed board package** that provides the `xiao_nrf54l15` board target,
  passed to the build as `BOARD_ROOT`. (Search "platform-seeedboards" / Seeed's
  XIAO nRF54L15 software setup.)

## Wiring

| Panel | XIAO |
|---|---|
| `DIN` | `D0` / `A0` (P1.04) |
| `VCC` | `5V` (or `3V3`) |
| `GND` | `GND` |

See [../../../docs/hardware.md](../../../docs/hardware.md) for power notes.

## Build

From this directory (adjust `BOARD_ROOT` to wherever your Seeed board package
lives):

```sh
west build -b xiao_nrf54l15/nrf54l15/cpuapp . \
  -- -DBOARD_ROOT=/path/to/platform-seeedboards/zephyr
```

On Windows PowerShell:

```powershell
west build -b xiao_nrf54l15/nrf54l15/cpuapp . `
  -- -DBOARD_ROOT="C:\path\to\platform-seeedboards\zephyr"
```

> **Windows path-length gotcha:** this board pulls in `nrf_security`, whose
> build paths are deep. Combined with a long source path you can hit Windows'
> 260-character limit and see an error like
> `fatal error: opening dependency file ...constant_time.c.obj.d: No such file
> or directory`. Fix it by building into a short directory, e.g.
> `west build ... -d C:\mxb`, or enable Win32 long paths.

## Flash

Standard:

```sh
west flash
```

If `west flash` picks a runner/options combo that fails for this board, flashing
the merged hex with **OpenOCD** works well. Example (adjust paths and the
adapter serial for your probe):

```sh
openocd \
  -s /path/to/platform-seeedboards/zephyr/boards/arm/xiao_nrf54l15/support \
  -s /usr/share/openocd/scripts \
  -f /path/to/platform-seeedboards/zephyr/boards/arm/xiao_nrf54l15/support/openocd.cfg \
  -c "init" -c "reset init" \
  -c "nrf54l-load build/merged.hex" \
  -c "reset run" -c "shutdown"
```

## Expected result

`# 6x10 WS2812 matrix demo running` on the serial console, then the panel runs
a looping gallery: a scrolling green dot, red/green/blue fills, a column wipe, a
scrolling rainbow, a bouncing dot, a breathing fade, and a 0–10 counter.

## Demo patterns

Each is a small, independent function in `src/main.c` you can reuse:

| Function | Pattern |
|---|---|
| `demo_scroll_dot()` | One pixel sweeps each 10-LED row |
| `demo_color_fill()` | Full-panel red, green, blue |
| `demo_column_wipe()` | Fill then clear, column by column |
| `demo_rainbow()` | Scrolling hue gradient across the columns |
| `demo_bounce()` | A dot ping-pongs along the middle row |
| `demo_breathe()` | A solid color fades in and out |
| `demo_counter()` | Counts 0 to 10 using a small 3×5 digit font |

If the panel looks mirrored or rotated for your mounting, flip an axis when you
draw — see [../../../docs/pixel-mapping.md](../../../docs/pixel-mapping.md).

## Using the driver in your own app

```c
#include "ws2812_matrix.h"

ws2812_matrix_init();
ws2812_matrix_clear();
ws2812_matrix_set_xy(0, 0, 40, 0, 0);   /* corner pixel, dim red */
ws2812_matrix_show();                    /* only transmits on change */
```
