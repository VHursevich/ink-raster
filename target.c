// A tilted frequency sweep. Horizontal position increases spatial frequency,
// vertical position fades the pattern into an unmodulated gray ramp.
#include <math.h>
#include <stdio.h>
int main(void) {
  enum { W = 768, H = 186 };
  const double tau = 6.283185307179586;
  printf("P5\n%d %d\n255\n", W, H);
  for (int j = 0; j < H; j++) {
    for (int i = 0; i < W; i++) {
      double x = i / (W - 1.), y = j / (H - 1.);
      double phase = 160 * x * x + 16 * y * (1 + x) - 5 * sin(tau * x);
      double wave = .5 + .5 * cos(tau * phase);
      double mix = y * y;
      double level = (1 - mix) * wave + mix * x;
      putchar((int)(255 * level + .5));
    }
  }
  return ferror(stdout);
}
