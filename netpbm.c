#include "raster.h"
#include <ctype.h>
#include <stdio.h>

// A binary raster may start with a space, newline, or '#'. Never scan ahead
// after the single delimiter following maxval.
static int number(bool delimiter_required) {
  int c;
  do {
    c = getchar();
    if (c == '#')
      while (c != EOF && c != '\n')
        c = getchar();
  } while (isspace(c));
  if (!isdigit(c))
    return -1;
  int n = 0;
  while (isdigit(c)) {
    n = n * 10 + c - '0';
    if (n > 65535)
      return -1;
    c = getchar();
  }
  if (!isspace(c) && (c != EOF || delimiter_required))
    return -1;
  return n;
}
bool header(Image *im) {
  if (getchar() != 'P')
    return false;
  int kind = getchar();
  if ((kind != '2' && kind != '3' && kind != '5' && kind != '6') ||
      !isspace(getchar()))
    return false;
  im->channels = kind == '3' || kind == '6' ? 3 : 1;
  im->binary = kind >= '5';
  im->width = number(true);
  im->height = number(true);
  im->max = number(true);
  return im->width >= 1 && im->width <= 32768 && im->height >= 1 &&
         im->height <= 32768 && im->max >= 1;
}

static int sample(const Image *im) {
  if (!im->binary)
    return number(false);
  int hi = getchar();
  if (hi == EOF || im->max <= 255)
    return hi;
  int lo = getchar();
  return lo == EOF ? -1 : (hi << 8) | lo;
}
bool read_row(const Image *im, double *out) {
  static const double weights[] = {0.2126, 0.7152, 0.0722};
  for (int x = 0; x < im->width; x++) {
    double value = 0;
    for (int k = 0; k < im->channels; k++) {
      int n = sample(im);
      if (n < 0 || n > im->max)
        return false;
      value += n * (im->channels == 1 ? 1.0 : weights[k]);
    }
    out[x] = value / im->max;
  }
  return !ferror(stdin);
}
