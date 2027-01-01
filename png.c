/*
 * ShadowShot module - streaming uncompressed PNG writer (no external deps)
 * Licensed under the GNU General Public License, version 3 or later.
 */
#include <pspkernel.h>
#include <stdint.h>
#include <string.h>
#include "bitmap.h"
#include "png.h"

#define PNG_WIDTH 480
#define PNG_HEIGHT 272
#define PNG_ROW_BYTES (1 + PNG_WIDTH * 3)
#define PNG_RAW_LEN (PNG_HEIGHT * PNG_ROW_BYTES)
#define PNG_BLOCK_MAX 65535u

static uint32_t crc32_update(uint32_t crc, const unsigned char *data, unsigned int len)
{
    unsigned int i, bit;
    for (i = 0; i < len; i++) {
        crc ^= (uint32_t)data[i];
        for (bit = 0; bit < 8; bit++) {
            uint32_t mask = (uint32_t)-(int32_t)(crc & 1u);
            crc = (crc >> 1) ^ (0xedb88320u & mask);
        }
    }
    return crc;
}

static void adler32_update(uint32_t *s1, uint32_t *s2, const unsigned char *data, unsigned int len)
{
    unsigned int i;
    uint32_t a = *s1, b = *s2;
    for (i = 0; i < len; i++) {
        a = (a + data[i]) % 65521u;
        b = (b + a) % 65521u;
    }
    *s1 = a;
    *s2 = b;
}

static void put_be32(unsigned char out[4], uint32_t v)
{
    out[0] = (unsigned char)(v >> 24);
    out[1] = (unsigned char)(v >> 16);
    out[2] = (unsigned char)(v >> 8);
    out[3] = (unsigned char)v;
}

static int write_all(int fd, const unsigned char *data, unsigned int len)
{
    unsigned int sent = 0;
    while (sent < len) {
        int n = sceIoWrite(fd, (const void *)(data + sent), (int)(len - sent));
        if (n <= 0 || (unsigned int)n > len - sent) return -1;
        sent += (unsigned int)n;
    }
    return 0;
}

static int write_hashed(int fd, uint32_t *crc, const unsigned char *data, unsigned int len)
{
    if (write_all(fd, data, len) < 0) return -1;
    *crc = crc32_update(*crc, data, len);
    return 0;
}

int pngWrite(const void *frame_addr, int format, int stride, const char *path)
{
    static const unsigned char sig[8] = {137, 80, 78, 71, 13, 10, 26, 10};
    static const unsigned char zlib_hdr[2] = {0x78, 0x01};
    static const unsigned char iend_chunk[12] = {0, 0, 0, 0, 'I', 'E', 'N', 'D', 0xae, 0x42, 0x60, 0x82};
    unsigned char row[PNG_ROW_BYTES];
    unsigned char ihdr[13], hdr[8], be[4], bhd[5];
    uint32_t crc, s1 = 1u, s2 = 0u, blocks, idat_len;
    unsigned int remaining = PNG_RAW_LEN, block_left = 0;
    int fd, y, ok = 0, close_rc;

    if (!frame_addr || !path || stride < PNG_WIDTH || format < 0 || format > 3)
        return -1;
    fd = sceIoOpen(path, PSP_O_WRONLY | PSP_O_CREAT | PSP_O_EXCL, 0777);
    if (fd < 0) return -1;

    if (write_all(fd, sig, sizeof(sig)) < 0) goto cleanup;

    put_be32(hdr, sizeof(ihdr));
    memcpy(hdr + 4, "IHDR", 4);
    put_be32(ihdr, PNG_WIDTH);
    put_be32(ihdr + 4, PNG_HEIGHT);
    ihdr[8] = 8; ihdr[9] = 2; ihdr[10] = 0; ihdr[11] = 0; ihdr[12] = 0;
    crc = 0xffffffffu;
    if (write_all(fd, hdr, 4) < 0 || write_hashed(fd, &crc, hdr + 4, 4) < 0 ||
        write_hashed(fd, &crc, ihdr, sizeof(ihdr)) < 0) goto cleanup;
    put_be32(be, crc ^ 0xffffffffu);
    if (write_all(fd, be, 4) < 0) goto cleanup;

    blocks = (PNG_RAW_LEN + PNG_BLOCK_MAX - 1u) / PNG_BLOCK_MAX;
    idat_len = 2u + blocks * 5u + PNG_RAW_LEN + 4u;
    put_be32(hdr, idat_len);
    memcpy(hdr + 4, "IDAT", 4);
    crc = 0xffffffffu;
    if (write_all(fd, hdr, 4) < 0 || write_hashed(fd, &crc, hdr + 4, 4) < 0 ||
        write_hashed(fd, &crc, zlib_hdr, sizeof(zlib_hdr)) < 0) goto cleanup;

    for (y = 0; y < PNG_HEIGHT; y++) {
        unsigned int off = 0;
        row[0] = 0;
        if (bitmapWriteRowRgb(frame_addr, format, stride, y, row + 1) < 0) goto cleanup;
        adler32_update(&s1, &s2, row, PNG_ROW_BYTES);
        while (off < PNG_ROW_BYTES) {
            unsigned int take;
            if (block_left == 0) {
                unsigned int blen = remaining < PNG_BLOCK_MAX ? remaining : PNG_BLOCK_MAX;
                bhd[0] = (unsigned char)(blen == remaining ? 1 : 0);
                bhd[1] = (unsigned char)(blen & 0xffu);
                bhd[2] = (unsigned char)((blen >> 8) & 0xffu);
                bhd[3] = (unsigned char)(~blen & 0xffu);
                bhd[4] = (unsigned char)((~blen >> 8) & 0xffu);
                if (write_hashed(fd, &crc, bhd, sizeof(bhd)) < 0) goto cleanup;
                block_left = blen;
            }
            take = PNG_ROW_BYTES - off;
            if (take > block_left) take = block_left;
            if (write_hashed(fd, &crc, row + off, take) < 0) goto cleanup;
            off += take;
            block_left -= take;
            remaining -= take;
        }
    }
    put_be32(be, (s2 << 16) | s1);
    if (write_hashed(fd, &crc, be, 4) < 0) goto cleanup;
    put_be32(be, crc ^ 0xffffffffu);
    if (write_all(fd, be, 4) < 0) goto cleanup;
    if (write_all(fd, iend_chunk, sizeof(iend_chunk)) < 0) goto cleanup;
    ok = 1;

cleanup:
    close_rc = sceIoClose(fd);
    if (ok && close_rc >= 0) return 0;
    if (sceIoRemove(path) < 0) return -2;
    return -1;
}
