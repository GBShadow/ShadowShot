import struct
import sys
import zlib

PNG_PATH = sys.argv[1]
WIDTH, HEIGHT = 480, 272
ROW_BYTES = 1 + WIDTH * 3

with open(PNG_PATH, "rb") as f:
    data = f.read()

assert data[:8] == b"\x89PNG\r\n\x1a\n", "bad PNG signature"
pos = 8
chunks = []
while pos < len(data):
    length = struct.unpack(">I", data[pos:pos + 4])[0]
    ctype = data[pos + 4:pos + 8]
    payload = data[pos + 8:pos + 8 + length]
    crc_actual = struct.unpack(">I", data[pos + 8 + length:pos + 12 + length])[0]
    crc_expected = zlib.crc32(ctype + payload) & 0xffffffff
    assert crc_actual == crc_expected, f"CRC mismatch in {ctype!r}: {crc_actual:#x} != {crc_expected:#x}"
    chunks.append((ctype, payload))
    pos += 12 + length

assert pos == len(data), "trailing data after IEND"
assert chunks[0][0] == b"IHDR" and chunks[-1][0] == b"IEND"
w, h, bd, ct, comp, flt, intl = struct.unpack(">IIBBBBB", chunks[0][1])
assert (w, h, bd, ct, comp, flt, intl) == (WIDTH, HEIGHT, 8, 2, 0, 0, 0)

idat = b"".join(p for t, p in chunks if t == b"IDAT")
raw = zlib.decompress(idat)
assert len(raw) == HEIGHT * ROW_BYTES, f"bad raw len: {len(raw)}"

def pixel_rgb(x, y):
    row_off = y * ROW_BYTES
    assert raw[row_off] == 0
    p = row_off + 1 + x * 3
    return tuple(raw[p:p + 3])

assert pixel_rgb(0, 0) == (0x11, 0x22, 0x33), pixel_rgb(0, 0)
assert pixel_rgb(479, 0) == (0x44, 0x55, 0x66), pixel_rgb(479, 0)
assert pixel_rgb(0, 271) == (0x12, 0x34, 0x56), pixel_rgb(0, 271)
assert pixel_rgb(479, 271) == (0x77, 0x88, 0x99), pixel_rgb(479, 271)
assert pixel_rgb(240, 136) == (0xaa, 0xbb, 0xcc), pixel_rgb(240, 136)
assert pixel_rgb(1, 0) == (0, 0, 0)
print("PNG validator: signature, IHDR 480x272 RGB8, CRCs, zlib IDAT, IEND and 5 probe pixels passed")
