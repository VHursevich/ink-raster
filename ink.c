#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
static int number(void) {
  int c;
  do {
    c = getchar();
    if (c == '#') {
      while (c != EOF && c != '\n')
        c = getchar();
    }
  } while (isspace(c));
  if (!isdigit(c))
    return -1;
  int n = 0;
  while (isdigit(c)) {
    n = 10 * n + c - '0';
    if (n > 65535)
      return -1;
    c = getchar();
  }
  if (c != EOF && !isspace(c))
    return -1;
  return n;
}
int main(void) {
  if (getchar() != 'P' || getchar() != '2' || !isspace(getchar()))
    return 1;
  int w = number(), h = number(), max = number();
  if (w < 1 || w > 32768 || h < 1 || h > 32768 || max < 1)
    return 1;
  double *a = calloc(w + 2, sizeof(double)), *b = calloc(w + 2, sizeof(double));
  if (!a || !b) {
    free(a);
    free(b);
    return 1;
  }
  printf("P1\n%d %d\n", w, h);
  int err = 0;
  for (int y = 0; y < h && !err; y++) {
    for (int x = 1; x <= w; x++) {
      int s = number();
      if (s < 0 || s > max) {
        err = 1;
        break;
      }
      double g = (double)s / max + a[x];
      int white = g >= .5;
      printf("%d%c", !white, x == w ? '\n' : ' ');
      double e = (g - white) / 16;
      a[x + 1] += 7 * e;
      b[x - 1] += 3 * e;
      b[x] += 5 * e;
      b[x + 1] += e;
    }
    double *tmp = a;
    a = b;
    b = tmp;
    for (int i = 0; i < w + 2; ++i)
      b[i] = 0;
  }
  free(a);
  free(b);
  return err || ferror(stdout);
}
