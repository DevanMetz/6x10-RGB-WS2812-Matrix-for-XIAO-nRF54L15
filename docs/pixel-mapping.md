# Pixel mapping

WS2812 panels are just a single chain of LEDs folded into a grid, and the
folding pattern is not standardized. Seeed does not publish the (x, y) → index
mapping for this panel, and the example code only ever lights LEDs by linear
index. This page documents the mapping **reverse-engineered from a working
board** so you can address pixels by coordinate.

> Determined empirically, not from a datasheet. If your board behaves
> differently, please open an issue — see the verification steps at the end.

## The chain

The 60 LEDs form one chain, index `0` (nearest `DIN`) to `59`. Data is shifted
in GRB order, 24 bits per LED.

## The electrical layout (chain order)

The panel is wired as **10 runs of 6 LEDs**, and each run goes the **same
direction** — it is a **plain raster, not a serpentine/boustrophedon** layout.
(Many matrices reverse every other run; this one does **not**. Assuming
serpentine here produces a tell-tale zig-zag.)

So the raw chain index, in `DIN` order, is:

```
chain_index = run * 6 + row     // run 0..9, row 0..5, 6 == WS2812_MATRIX_ROWS
```

Chain index `0..5` is the first run, `6..11` the second, and so on:

```
       run=0  run=1 run=2 run=3 run=4 run=5 run=6 run=7 run=8 run=9
row=0 [   0  ][  6  ][ 12 ][ 18 ][ 24 ][ 30 ][ 36 ][ 42 ][ 48 ][ 54 ]
row=1 [   1  ][  7  ][ 13 ][ 19 ][ 25 ][ 31 ][ 37 ][ 43 ][ 49 ][ 55 ]
row=2 [   2  ][  8  ][ 14 ][ 20 ][ 26 ][ 32 ][ 38 ][ 44 ][ 50 ][ 56 ]
row=3 [   3  ][  9  ][ 15 ][ 21 ][ 27 ][ 33 ][ 39 ][ 45 ][ 51 ][ 57 ]
row=4 [   4  ][ 10 ][ 16 ][ 22 ][ 28 ][ 34 ][ 40 ][ 46 ][ 52 ][ 58 ]
row=5 [   5  ][ 11 ][ 17 ][ 23 ][ 29 ][ 35 ][ 41 ][ 47 ][ 53 ][ 59 ]
```

`ws2812_matrix_set_index()` addresses pixels by this raw chain index.

## The viewer coordinate (`set_xy`)

`run`/`row` is the *wiring* order, not necessarily how the panel reads to you.
`ws2812_matrix_set_xy(x, y)` provides a coordinate oriented for **reading** —
`x` left → right, `y` top → bottom — and maps it onto the chain. On the panel
this was developed against, the runs are wired right-to-left as viewed, so `x`
is flipped onto `run`:

```c
void ws2812_matrix_set_xy(int x, int y, uint8_t r, uint8_t g, uint8_t b)
{
    int run = (WS2812_MATRIX_COLS - 1) - x;          /* flip for orientation */
    ws2812_matrix_set_index(run * WS2812_MATRIX_ROWS + y, r, g, b);
}
```

This is why `set_index` (raw chain order) and `set_xy` (reading order) differ
by a mirror — the wiring is fixed, but the *viewing* orientation is a choice.

## Orientation (mounting it differently)

Which corner is "top-left" and which way is "up" depend on how you physically
mount the panel. The wiring never changes, but the viewer flip might. If your
text comes out mirrored or upside-down, adjust the mapping in `set_xy`:

```c
/* no left-right flip (x maps straight onto run) */
int run = x;

/* flip top-bottom as well */
ws2812_matrix_set_index(run * WS2812_MATRIX_ROWS + (WS2812_MATRIX_ROWS - 1 - y), ...);
```

Pick whichever makes a known test pattern (e.g. the demo's 0–10 counter) read
correctly in your mounting.

## Verifying on your board

1. Light **index 0** only. Note which physical LED lights — that is the end
   nearest `DIN`.
2. Walk a single lit pixel by **chain index** `0 → 59` (`set_index`). If it
   advances in straight runs of 6 and jumps cleanly to the next run (no
   zig-zag), your board matches the plain-raster wiring above.
3. Walk a dot by `set_xy` along `x` with `y` fixed; it should travel in a
   straight horizontal line. A zig-zag means your panel *is* serpentine — reverse
   the row on odd runs inside `set_xy`:
   ```c
   int run = (WS2812_MATRIX_COLS - 1) - x;
   if (run & 1) y = WS2812_MATRIX_ROWS - 1 - y;   // only if your panel zig-zags
   ws2812_matrix_set_index(run * WS2812_MATRIX_ROWS + y, r, g, b);
   ```
