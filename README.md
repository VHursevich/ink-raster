# Ink raster

A small filter for the plain-text Netpbm formats. Feed a P2 graymap to stdin and save the P1 bitmap from stdout.

```sh
cc -std=c11 -O2 ink.c -o ink-raster
printf 'P2\n4 1\n255\n0 80 160 255\n' | ./ink-raster > strip.pbm
sh check.sh
```

The current pixel rounds to black or white. The remainder moves to the right and to three neighbors on the next row with Floyd–Steinberg weights. Only two error rows are allocated. Width and height must each be between 1 and 32768. The sample maximum may be as high as 65535.

Malformed input can leave a partial image on stdout. Check the exit status before keeping the file.
