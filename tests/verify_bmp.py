import struct
import sys

BMP_PATH = sys.argv[1]
WIDTH, HEIGHT, BPP = 480, 272, 24
EXPECTED_SIZE = 54 + WIDTH * HEIGHT * 3

with open(BMP_PATH, "rb") as f:
    data = f.read()

assert len(data) == EXPECTED_SIZE, f"unexpected size: {len(data)}"
sig, file_size, r1, r2, offset = struct.unpack("<2sIHHI", data[:14])
assert sig == b"BM" and file_size == EXPECTED_SIZE and r1 == 0 and r2 == 0 and offset == 54
dib_size, w, h, planes, bpp, comp, img_size = struct.unpack("<IiiHHII", data[14:38])
assert dib_size == 40 and w == WIDTH and h == HEIGHT and planes == 1 and bpp == BPP and comp == 0
assert img_size == WIDTH * HEIGHT * 3

def pixel_bgr(x, y):
    # Bottom-up orientation: row 0 in file is bottom row (y = HEIGHT - 1)
    file_row = (HEIGHT - 1) - y
    pos = 54 + (file_row * WIDTH + x) * 3
    return tuple(data[pos:pos + 3])

# Expected BGR tuples matching dump_frame in tests/test_bitmap.c
assert pixel_bgr(0, 0) == (0x11, 0x22, 0x33), f"top-left: {pixel_bgr(0, 0)}"
assert pixel_bgr(479, 0) == (0x44, 0x55, 0x66), f"top-right: {pixel_bgr(479, 0)}"
assert pixel_bgr(0, 271) == (0x56, 0x34, 0x12), f"bottom-left: {pixel_bgr(0, 271)}"
assert pixel_bgr(479, 271) == (0x77, 0x88, 0x99), f"bottom-right: {pixel_bgr(479, 271)}"
assert pixel_bgr(240, 136) == (0xaa, 0xbb, 0xcc), f"center: {pixel_bgr(240, 136)}"
assert pixel_bgr(1, 0) == (0, 0, 0)
print("BMP validator: headers, 480x272x24, bottom-up orientation and 5 probe pixels passed")
