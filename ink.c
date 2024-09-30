#include "raster.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void usage(FILE *out) {
  fputs("ink-raster [--method floyd|atkinson|bayer|threshold] [--serpentine]\n"
        "           [--gamma EXP] [--invert] [--png | --packed] < image.pgm\n",
        out);
}
int main(int argc, char **argv) {
  Kernel method = FLOYD;
  Output mode = PLAIN;
  bool serpentine = false, invert = false;
  double gamma = 1;
  for (int i = 1; i < argc; i++) {
    if (!strcmp(argv[i], "--help")) {
      usage(stdout);
      return 0;
    }
    if (!strcmp(argv[i], "--serpentine"))
      serpentine = true;
    else if (!strcmp(argv[i], "--invert"))
      invert = true;
    else if (!strcmp(argv[i], "--packed") && mode == PLAIN)
      mode = PACKED;
    else if (!strcmp(argv[i], "--png") && mode == PLAIN)
      mode = PNG;
    else if (!strcmp(argv[i], "--gamma")) {
      if (++i == argc)
        goto invalid;
      char *end = NULL;
      gamma = strtod(argv[i], &end);
      if (*end || !isfinite(gamma) || gamma <= 0 || gamma > 10)
        goto invalid;
    } else if (!strcmp(argv[i], "--method")) {
      if (++i == argc)
        goto invalid;
      if (!strcmp(argv[i], "floyd"))
        method = FLOYD;
      else if (!strcmp(argv[i], "atkinson"))
        method = ATKINSON;
      else if (!strcmp(argv[i], "bayer"))
        method = BAYER;
      else if (!strcmp(argv[i], "threshold"))
        method = THRESHOLD;
      else
        goto invalid;
    } else
      goto invalid;
  }
  Image im;
  if (!header(&im)) {
    fprintf(stderr, "invalid P2, P3, P5 or P6 header\n");
    return 1;
  }
  double *data = calloc(4 * (im.width + 4), sizeof(*data));
  unsigned char *bits = malloc(im.width);
  int result = 1;
  if (!data || !bits || !begin_output(mode, &im)) {
    fprintf(stderr, "cannot initialize output\n");
    goto done;
  }
  Rows rows = {.width = im.width};
  for (int i = 0; i < 3; i++)
    rows.errors[i] = data + im.width + i * (im.width + 4);
  for (int y = 0; y < im.height; y++) {
    if (!read_row(&im, data)) {
      fprintf(stderr, "invalid raster at row %d\n", y + 1);
      end_output(false);
      goto done;
    }
    quantize(&rows, data, bits, y, method, gamma, serpentine);
    if (!write_row(bits, invert)) {
      fprintf(stderr, "write failed\n");
      end_output(false);
      goto done;
    }
  }
  result = !end_output(true);
done:
  free(bits);
  free(data);
  return result;
invalid:
  usage(stderr);
  return 2;
}
