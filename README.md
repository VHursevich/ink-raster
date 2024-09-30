# Ink raster

Turn gray or RGB samples into a one-bit print. The filter keeps three rows of error and sends the page to stdout as it goes. Piping into a PNG file produces a real one-bit grayscale image.

```sh
make
./ink-raster --serpentine --png < scan.pgm > print.png
./ink-raster --method bayer --packed < color.ppm > plate.pbm
```

Build with a C11 compiler, Make and zlib development headers. The default output is plain PBM (P1). Use `--packed` for binary PBM (P4).

## Which screen?

`make demo` runs the same [frequency sweep](target.c) through three methods. Open the prints at native size. The top gets progressively finer to the right, and the bottom fades into a gray ramp. Resizing can add patterns of its own.

| Method | Where to look |
| --- | --- |
| [Floyd–Steinberg](examples/floyd.png) | At the lower left, the remaining white dots spread out. The example reverses scan direction on alternate rows. |
| [Bayer](examples/bayer.png) | The regular 8 × 8 grid interferes with the fine lines toward the right. |
| [Atkinson](examples/atkinson.png) | The sweep has stronger blacks and whites. Only six eighths of each error reach later pixels. |
| `threshold` | Each sample rounds at 0.5. Useful for comparing line art against the other screens. |

Select with `--method floyd|bayer|atkinson|threshold`. Floyd is the default. `--serpentine` mirrors the two diffusion kernels on odd rows. `--gamma 1.4` raises normalized samples to that power before screening, making midtones darker. `--invert` swaps black and white after quantization.

## Format details

The reader accepts one P2/P5 graymap or P3/P6 pixmap with dimensions up to 32768 per side and maxval from 1 through 65535. Binary samples above eight bits use big-endian byte order. Leave exactly one whitespace byte after binary maxval. Further whitespace, including a second line break, is a pixel.

RGB becomes gray using weights 0.2126, 0.7152 and 0.0722 directly on the encoded values. No color profiles are applied. A bad row can leave an incomplete file, so check the exit code before keeping a print.

Run `make check` with Python 3 to compare the streaming kernels to an independent full-frame implementation. The tests also unpack PNG scanlines, verify CRCs and check PBM polarity and row padding.
