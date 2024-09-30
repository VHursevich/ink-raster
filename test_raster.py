"""Verify the screen against a full-frame oracle and inspect the wire formats."""

import random
import struct
import subprocess
import unittest
import zlib


def run(data, *args, status=0):
    p = subprocess.run(
        ["./ink-raster", *args], input=data, capture_output=True, check=False
    )
    assert p.returncode == status, (p.stderr, p.returncode)
    return p.stdout


def reference(width, height, data, atkinson, alternate):
    errors = [0.0] * (width * height)
    bits = bytearray(len(data))
    kernel = [(1, 0, 7 / 16), (-1, 1, 3 / 16), (0, 1, 5 / 16), (1, 1, 1 / 16)]
    if atkinson:
        kernel = [
            (x, y, 1 / 8) for x, y in [(1, 0), (2, 0), (-1, 1), (0, 1), (1, 1), (0, 2)]
        ]
    for y in range(height):
        step = -1 if y % 2 and alternate else 1
        for x in range(width)[::step]:
            i = y * width + x
            value = data[i] / 255 + errors[i]
            white = value >= 0.5
            bits[i] = int(not white)
            for dx, dy, k in kernel:
                xx = x + dx * step
                if 0 <= xx < width and y + dy < height:
                    errors[(y + dy) * width + xx] += (value - white) * k
    return bytes(bits)


def parse_png(data):
    assert data[:8] == b"\x89PNG\r\n\x1a\n"
    pos = 8
    compressed = b""
    while pos < len(data):
        size, name = struct.unpack_from(">I4s", data, pos)
        chunk = data[pos + 8 : pos + 8 + size]
        assert (
            zlib.crc32(name + chunk)
            == struct.unpack_from(">I", data, pos + 8 + size)[0]
        )
        if name == b"IHDR":
            width, height = struct.unpack_from(">II", chunk)
            assert chunk[8:] == b"\1\0\0\0\0"
        elif name == b"IDAT":
            compressed += chunk
        pos += 12 + size
    assert name == b"IEND"
    return width, height, zlib.decompress(compressed)


class RasterTests(unittest.TestCase):
    def test_error_kernels(self):
        rng = random.Random(274)
        for width in [1, 2, 3, 7, 10, 37]:
            height = 15
            data = bytes(rng.randrange(256) for _ in range(width * height))
            pgm = f"P5\n{width} {height}\n255\n".encode() + data
            for method in ["atkinson", "floyd"]:
                for serpentine in [True, False]:
                    extra = ["--serpentine"] if serpentine else []
                    result = run(pgm, "--method", method, *extra)
                    bits = bytes(map(int, result.split()[3:]))
                    self.assertEqual(
                        bits,
                        reference(
                            width, height, data, method == "atkinson", serpentine
                        ),
                    )

    def test_binary_delimiters(self):
        for byte in [9, 10, 13, 32, 35]:
            pgm = b"P5\n# test\n2 1\n255\n" + bytes([byte, 255])
            self.assertEqual(run(pgm, "--packed"), b"P4\n2 1\n\x80")
        self.assertEqual(
            run(b"P5\n2 1\n65535\n\x00\xff\xff\x00", "--packed"), b"P4\n2 1\n\x80"
        )

    def test_color_and_polarity(self):
        for data in [b"P3 3 1 1 1 0 0 0 1 0 0 0 1", b"P6 3 1 1\n\1\0\0\0\1\0\0\0\1"]:
            self.assertEqual(
                run(data, "--method", "threshold", "--packed", "--invert"),
                b"P4\n3 1\n@",
            )

    def test_ordered_screen(self):
        for tone in [0, 1, 17, 32, 63, 64]:
            data = b"P5 8 8 64\n" + bytes([tone]) * 64
            self.assertEqual(
                run(data, "--method", "bayer").split()[3:].count(b"0"), tone
            )

    def test_png_polarity_and_scanline_padding(self):
        # Large enough to force multiple IDAT chunks on a noisy page.
        rng = random.Random(11)
        data = b"P5 513 320 255\n" + bytes(rng.randrange(256) for _ in range(513 * 320))
        pbm = run(data, "--packed").split(b"\n", 2)[-1]
        w, h, rows = parse_png(run(data, "--png", "--invert"))
        self.assertEqual((w, h), (513, 320))
        self.assertEqual(
            rows, b"".join(b"\0" + pbm[i : i + 65] for i in range(0, len(pbm), 65))
        )

    def test_bad_input(self):
        for data in [
            b"",
            b"P5 1 1 255\n",
            b"P5 1 1 300\n\x00",
            b"P2 1 1 5 6",
            b"P2 32769 1 255 0",
            b"P5 1 1 1\n\x02",
            b"P3 1 1 1 1 1",
        ]:
            run(data, status=1)
        for opts in [
            ("--method",),
            ("--gamma",),
            ("--gamma", "nan"),
            ("--png", "--packed"),
        ]:
            run(b"", *opts, status=2)


if __name__ == "__main__":
    unittest.main()
