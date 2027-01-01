#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "pspkernel.h"
#include "pspdisplay.h"
#include "bitmap.h"

#define BMP_SIZE (54 + 480 * 272 * 3)
static unsigned char output[BMP_SIZE];
static int output_size;
static int file_exists, fail_open, fail_write, fail_close, fail_remove, short_write, removed;

int sceIoOpen(const char *path, int flags, int mode)
{
    (void)path; (void)mode;
    if (fail_open || (file_exists && (flags & PSP_O_EXCL))) return -1;
    file_exists = 1;
    output_size = 0;
    return 1;
}
int sceIoWrite(int fd, const void *data, int size)
{
    (void)fd;
    if (fail_write) return fail_write == 1 ? 0 : -1;
    if (short_write && size > 100) size = 100;
    if (size < 0 || size > BMP_SIZE - output_size) return -1;
    memcpy(output + output_size, data, size);
    output_size += size;
    return size;
}
int sceIoClose(int fd) { (void)fd; return fail_close ? -1 : 0; }
int sceIoRemove(const char *path) { (void)path; removed++; if (fail_remove) return -1; file_exists = 0; return 0; }

static void reset(void)
{
    file_exists = fail_open = fail_write = fail_close = fail_remove = short_write = removed = 0;
}

static int test_stride(int format, int stride)
{
    unsigned char *frame = calloc((size_t)stride * 272, format == 3 ? 4 : 2);
    unsigned char *scratch = malloc(BMP_SIZE);
    unsigned int value = format == 0 ? 0xf81f : format == 1 ? 0x7c1f : format == 2 ? 0x0f0f : 0x00ff00ff;
    int bytes = format == 3 ? 4 : 2;
    int expected = format == 2 ? 240 : format == 3 ? 255 : 248;
    int ok;
    if (!frame || !scratch) exit(2);
    memcpy(frame + ((size_t)271 * stride + 479) * bytes, &value, bytes);
    reset();
    ok = bitmapWrite(frame, scratch, format, stride, "test.bmp") == 0 && output_size == BMP_SIZE &&
         output[54 + 479 * 3] == expected && output[55 + 479 * 3] == 0 &&
         output[56 + 479 * 3] == expected && output[54 + 480 * 3] == 0 &&
         output[18] == 0xe0 && output[19] == 0x01 && output[22] == 0x10 && output[23] == 0x01;
    free(frame); free(scratch);
    return ok;
}

int main(int argc, char **argv)
{
    unsigned char *frame = calloc(512 * 272, 4);
    unsigned char *scratch = malloc(BMP_SIZE);
    int ok;
    (void)argv;
    if (!frame || !scratch) return 2;
    frame[(271 * 512) * 4] = 0x12;
    frame[(271 * 512) * 4 + 1] = 0x34;
    frame[(271 * 512) * 4 + 2] = 0x56;
    if (argc == 3 && strcmp(argv[1], "--dump") == 0) {
        FILE *fp;
        frame[(0 * 512 + 0) * 4 + 0] = 0x33; frame[(0 * 512 + 0) * 4 + 1] = 0x22; frame[(0 * 512 + 0) * 4 + 2] = 0x11;
        frame[(0 * 512 + 479) * 4 + 0] = 0x66; frame[(0 * 512 + 479) * 4 + 1] = 0x55; frame[(0 * 512 + 479) * 4 + 2] = 0x44;
        frame[(271 * 512 + 479) * 4 + 0] = 0x99; frame[(271 * 512 + 479) * 4 + 1] = 0x88; frame[(271 * 512 + 479) * 4 + 2] = 0x77;
        frame[(136 * 512 + 240) * 4 + 0] = 0xcc; frame[(136 * 512 + 240) * 4 + 1] = 0xbb; frame[(136 * 512 + 240) * 4 + 2] = 0xaa;
        reset();
        ok = bitmapWrite(frame, scratch, PSP_DISPLAY_PIXEL_FORMAT_8888, 512, "dump.bmp") == 0 && output_size == BMP_SIZE;
        fp = ok ? fopen(argv[2], "wb") : NULL;
        if (!fp || fwrite(output, 1, (size_t)output_size, fp) != (size_t)output_size) ok = 0;
        if (fp) fclose(fp);
        free(frame); free(scratch);
        return ok ? 0 : 1;
    }
    ok = bitmapWrite(frame, scratch, PSP_DISPLAY_PIXEL_FORMAT_8888, 512, "test.bmp") == 0 &&
         output_size == BMP_SIZE && output[0] == 'B' && output[1] == 'M' &&
         output[54] == 0x56 && output[55] == 0x34 && output[56] == 0x12;
    reset();
    ok &= bitmapWrite(frame, scratch, 99, 512, "test.bmp") < 0 && !file_exists;
    reset(); short_write = 1;
    ok &= bitmapWrite(frame, scratch, PSP_DISPLAY_PIXEL_FORMAT_8888, 512, "test.bmp") == 0 && output_size == BMP_SIZE;
    reset(); fail_write = 1;
    ok &= bitmapWrite(frame, scratch, PSP_DISPLAY_PIXEL_FORMAT_8888, 512, "test.bmp") < 0 && !file_exists && removed == 1;
    reset(); fail_write = 2;
    ok &= bitmapWrite(frame, scratch, PSP_DISPLAY_PIXEL_FORMAT_8888, 512, "test.bmp") < 0 && !file_exists && removed == 1;
    reset(); fail_close = 1;
    ok &= bitmapWrite(frame, scratch, PSP_DISPLAY_PIXEL_FORMAT_8888, 512, "test.bmp") < 0 && !file_exists && removed == 1;
    reset(); file_exists = 1;
    ok &= bitmapWrite(frame, scratch, PSP_DISPLAY_PIXEL_FORMAT_8888, 512, "test.bmp") < 0 && file_exists && removed == 0;
    reset(); fail_open = 1;
    ok &= bitmapWrite(frame, scratch, PSP_DISPLAY_PIXEL_FORMAT_8888, 512, "test.bmp") < 0 && removed == 0;
    reset(); fail_write = 1; fail_remove = 1;
    ok &= bitmapWrite(frame, scratch, PSP_DISPLAY_PIXEL_FORMAT_8888, 512, "test.bmp") == -2 && file_exists && removed == 1;
    for (int format = 0; format < 4; format++) {
        ok &= test_stride(format, 480);
        ok &= test_stride(format, 512);
    }
    reset();
    ok &= bitmapWrite(frame, scratch, PSP_DISPLAY_PIXEL_FORMAT_8888, 479, "test.bmp") < 0 && !file_exists;
    {
        unsigned char rgb[480 * 3];
        frame[(271 * 512) * 4] = 0x12; frame[(271 * 512) * 4 + 1] = 0x34; frame[(271 * 512) * 4 + 2] = 0x56;
        ok &= bitmapWriteRowRgb(frame, PSP_DISPLAY_PIXEL_FORMAT_8888, 512, 271, rgb) == 0 &&
              rgb[0] == 0x12 && rgb[1] == 0x34 && rgb[2] == 0x56;
        ok &= bitmapWriteRowRgb(frame, PSP_DISPLAY_PIXEL_FORMAT_8888, 479, 0, rgb) < 0;
        ok &= bitmapWriteRowRgb(frame, PSP_DISPLAY_PIXEL_FORMAT_8888, 512, 272, rgb) < 0;
        ok &= bitmapWriteRowRgb(frame, 99, 512, 0, rgb) < 0;
    }
    free(frame);
    free(scratch);
    if (argc > 1) ok = 0;
    if (!ok) { fprintf(stderr, "bitmap test failed\n"); return 1; }
    puts("bitmap: 22 scenarios passed");
    return 0;
}
