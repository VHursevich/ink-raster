#ifndef RASTER_H
#define RASTER_H
#include <stdbool.h>

typedef struct {
  int width, height, max, channels;
  bool binary;
} Image;

typedef enum { FLOYD, ATKINSON, BAYER, THRESHOLD } Kernel;
typedef enum { PLAIN, PACKED, PNG } Output;
typedef struct {
  double *errors[3];
  int width;
} Rows;

bool header(Image *im);
bool read_row(const Image *im, double *out);
void quantize(Rows *rows, const double *input, unsigned char *white, int y,
              Kernel method, double gamma, bool serpentine);
bool begin_output(Output mode, const Image *im);
bool write_row(const unsigned char *white, bool invert);
bool end_output(bool complete);
#endif
