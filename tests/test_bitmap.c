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
    ok = bitmapWrite(frame, scratch, PSP_DISPLAY_PIXEL_FORMAT_8888, "test.bmp") == 0 &&
         output_size == BMP_SIZE && output[0] == 'B' && output[1] == 'M' &&
         output[54] == 0x56 && output[55] == 0x34 && output[56] == 0x12;
    reset();
    ok &= bitmapWrite(frame, scratch, 99, "test.bmp") < 0 && !file_exists;
    reset(); short_write = 1;
    ok &= bitmapWrite(frame, scratch, PSP_DISPLAY_PIXEL_FORMAT_8888, "test.bmp") == 0 && output_size == BMP_SIZE;
    reset(); fail_write = 1;
    ok &= bitmapWrite(frame, scratch, PSP_DISPLAY_PIXEL_FORMAT_8888, "test.bmp") < 0 && !file_exists && removed == 1;
    reset(); fail_write = 2;
    ok &= bitmapWrite(frame, scratch, PSP_DISPLAY_PIXEL_FORMAT_8888, "test.bmp") < 0 && !file_exists && removed == 1;
    reset(); fail_close = 1;
    ok &= bitmapWrite(frame, scratch, PSP_DISPLAY_PIXEL_FORMAT_8888, "test.bmp") < 0 && !file_exists && removed == 1;
    reset(); file_exists = 1;
    ok &= bitmapWrite(frame, scratch, PSP_DISPLAY_PIXEL_FORMAT_8888, "test.bmp") < 0 && file_exists && removed == 0;
    reset(); fail_open = 1;
    ok &= bitmapWrite(frame, scratch, PSP_DISPLAY_PIXEL_FORMAT_8888, "test.bmp") < 0 && removed == 0;
    reset(); fail_write = 1; fail_remove = 1;
    ok &= bitmapWrite(frame, scratch, PSP_DISPLAY_PIXEL_FORMAT_8888, "test.bmp") == -2 && file_exists && removed == 1;
    free(frame);
    free(scratch);
    if (argc > 1) ok = 0;
    if (!ok) { fprintf(stderr, "bitmap test failed\n"); return 1; }
    puts("bitmap: 9 scenarios passed");
    return 0;
}
