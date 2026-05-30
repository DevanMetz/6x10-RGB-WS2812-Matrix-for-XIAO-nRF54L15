# Hardware

## Overview

The Seeed Studio 6x10 RGB Matrix for XIAO is a thumb-sized board carrying
**60 individually-addressable WS2812 RGB LEDs** arranged in a **6-row × 10-column**
grid. Each LED is a single-wire (one-wire) WS2812 / WS2812B-compatible device:
they are daisy-chained, so the whole panel is driven from one data line.

| Spec | Value |
|---|---|
| LED count | 60 |
| LED type | WS2812 / WS2812B-compatible |
| Grid | 6 rows × 10 columns |
| Color order | **GRB** (green byte first) |
| Data rate | ~800 kHz (standard WS2812 timing) |
| Logic level | 3.3 V tolerant data input |
| Supply | 5 V recommended; works at 3.3 V (dimmer, see below) |

## Connections

![Wiring diagram: XIAO nRF54L15 to the 6x10 matrix — 5V to VCC, GND to GND, D0/A0 to DIN](wiring.svg)

The panel mates with a Seeed Studio XIAO through the 2× 7-pin headers, and also
breaks out solder pads for `VCC`, `GND`, and `DIN`.

You only need three signals:

| Panel pad | Connect to | Notes |
|---|---|---|
| `DIN` | XIAO `D0` / `A0` | The WS2812 data line |
| `VCC` | XIAO `5V` (or `3V3`) | See power notes |
| `GND` | XIAO `GND` | Common ground required |

### The data pin on the nRF54L15

This is the detail that matters for Zephyr: on the **XIAO nRF54L15**, the
`A0`/`D0` pad routes to **`P1.04`** — that is **`gpio1`, pin 4** in devicetree
terms. The bit-bang driver in this repo writes that port/pin directly.

```
XIAO A0 / D0  ==  P1.04  ==  <&gpio1 4 ...>
```

If you wire `DIN` to a different XIAO pin, you must update both the devicetree
node and the port/pin constants in the driver — see
[pixel-mapping.md](pixel-mapping.md) and the driver source.

## Power

- **5 V** gives full brightness. 60 WS2812s at full white can draw ~3.6 A, but
  for typical patterns at modest brightness you'll use a small fraction of that.
  The XIAO's `5V` pin (USB `VBUS`) is fine for moderate use; for sustained full
  brightness use an external 5 V supply with a common ground.
- **3.3 V** also works — the LEDs simply run dimmer and slightly off-color.
  Powering the panel at 3.3 V from the same rail as the XIAO sidesteps the
  classic "3.3 V data into a 5 V strip" logic-threshold problem (a 5 V-powered
  WS2812 wants a logic-high around 3.5 V, which a 3.3 V GPIO only marginally
  meets). If you power at 5 V and see sparkle/instability, that threshold is a
  likely culprit — a level shifter on the data line fixes it.
- Add a decoupling capacitor (e.g. 100–1000 µF) across `VCC`/`GND` near the
  panel if you drive long wires or bright patterns.

## Chaining multiple panels

Solder the `DOUT` of one board to the `DIN` of the next, and tie their `VCC`
and `GND` together. Increase the chain length in firmware accordingly (in this
repo, `WS2812_MATRIX_PIXELS` / the per-panel constants).
