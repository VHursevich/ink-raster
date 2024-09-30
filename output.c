#include "raster.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <zlib.h>

static Output mode;
static int width;
static z_stream stream;

static void big_endian(unsigned char *dst, uint32_t n) {
  for (int i = 3; i >= 0; i--) {
    dst[i] = n & 255;
    n >>= 8;
  }
}
static bool chunk(const char *tag, const unsigned char *data, unsigned len) {
  unsigned char bytes[4];
  big_endian(bytes, len);
  if (fwrite(bytes, 1, 4, stdout) != 4 || fwrite(tag, 1, 4, stdout) != 4)
    return false;
  uLong check = crc32(0, (const Bytef *)tag, 4);
  if (len) {
    if (fwrite(data, 1, len, stdout) != len)
      return false;
    check = crc32(check, data, len);
  }
  big_endian(bytes, check);
  return fwrite(bytes, 1, 4, stdout) == 4;
}
static bool compress_rows(unsigned char *data, unsigned count, int flush) {
  unsigned char buffer[16384];
  stream.next_in = data;
  stream.avail_in = count;
  do {
    stream.next_out = buffer;
    stream.avail_out = sizeof(buffer);
    int status = deflate(&stream, flush);
    unsigned produced = sizeof(buffer) - stream.avail_out;
    if (produced && !chunk("IDAT", buffer, produced))
      return false;
    if (status == Z_STREAM_END)
      return flush == Z_FINISH;
    if (status != Z_OK)
      return false;
  } while (stream.avail_in || flush == Z_FINISH);
  return true;
}
bool begin_output(Output kind, const Image *im) {
  mode = kind;
  width = im->width;
  if (mode != PNG)
    return printf("P%d\n%d %d\n", mode == PLAIN ? 1 : 4, width, im->height) > 0;
  unsigned char ihdr[13] = {0};
  big_endian(ihdr, width);
  big_endian(ihdr + 4, im->height);
  ihdr[8] = 1; // One-bit grayscale. Each scanline uses filter type zero.
  return fwrite("\211PNG\r\n\032\n", 1, 8, stdout) == 8 &&
         chunk("IHDR", ihdr, 13) &&
         deflateInit(&stream, Z_DEFAULT_COMPRESSION) == Z_OK;
}
bool write_row(const unsigned char *white, bool invert) {
  unsigned char packed[4097] = {0};
  for (int x = 0; x < width; x++) {
    bool light = (white[x] != 0) != invert;
    if (mode == PLAIN) {
      putchar(light ? '0' : '1');
      putchar((x + 1 == width || (x + 1) % 35 == 0) ? '\n' : ' ');
    } else if (light == (mode == PNG)) {
      // In PBM a set bit means black. Grayscale PNG uses one for white.
      packed[1 + x / 8] |= 0x80 >> (x % 8);
    }
  }
  unsigned count = (width + 7) / 8;
  if (mode == PNG)
    return compress_rows(packed, count + 1, Z_NO_FLUSH);
  if (mode == PACKED)
    return fwrite(packed + 1, 1, count, stdout) == count;
  return !ferror(stdout);
}
bool end_output(bool complete) {
  if (mode == PNG) {
    if (complete)
      complete = compress_rows(NULL, 0, Z_FINISH) && chunk("IEND", NULL, 0);
    if (deflateEnd(&stream) != Z_OK)
      complete = false;
  }
  return complete && fflush(stdout) == 0 && !ferror(stdout);
}
