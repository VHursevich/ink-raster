#include "raster.h"
#include <math.h>
#include <string.h>

// The lower bits of (x,y) choose the most significant rank. Expanding one
// quadrant at a time gives every integer 0..63 exactly once per tile.
static double bayer(int x, int y) {
  const int quadrant[2][2] = {{0, 2}, {3, 1}};
  int rank = 0;
  for (int bit = 0; bit < 3; bit++)
    rank = 4 * rank + quadrant[(y >> bit) & 1][(x >> bit) & 1];
  return (rank + .5) / 64.;
}

void quantize(Rows *rows, const double *input, unsigned char *white, int y,
              Kernel method, double gamma, bool serpentine) {
  int w = rows->width;
  int dir = serpentine && y % 2 ? -1 : 1;
  // Two unused columns on each side absorb spill at the image boundary.
  double *now = rows->errors[0] + 2, *next = rows->errors[1] + 2,
         *later = rows->errors[2] + 2;
  for (int x = dir == 1 ? 0 : w - 1; x >= 0 && x < w; x += dir) {
    double tone = (gamma == 1 ? input[x] : pow(input[x], gamma)) + now[x];
    white[x] = tone >= (method == BAYER ? bayer(x, y) : .5);
    double error = tone - white[x];
    if (method == FLOYD) {
      double e = error / 16;
      now[x + dir] += 7 * e;
      next[x - dir] += 3 * e;
      next[x] += 5 * e;
      next[x + dir] += e;
    } else if (method == ATKINSON) {
      double e = error / 8;
      now[x + dir] += e;
      now[x + 2 * dir] += e;
      next[x - dir] += e;
      next[x] += e;
      next[x + dir] += e;
      later[x] += e;
    }
  }
  double *old = rows->errors[0];
  rows->errors[0] = rows->errors[1];
  rows->errors[1] = rows->errors[2];
  rows->errors[2] = old;
  memset(old, 0, (w + 4) * sizeof(double));
}
