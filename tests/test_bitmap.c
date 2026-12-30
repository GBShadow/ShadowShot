#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "pspdisplay.h"
#include "bitmap.h"

#define BMP_SIZE (54 + 480 * 272 * 3)
static unsigned char output[BMP_SIZE];
static int output_size;

int sceIoOpen(const char *path, int flags, int mode)
{
    (void)path; (void)flags; (void)mode;
    output_size = 0;
    return 1;
}
int sceIoWrite(int fd, const void *data, int size)
{
    (void)fd;
    if (size < 0 || size > BMP_SIZE - output_size) return -1;
    memcpy(output + output_size, data, size);
    output_size += size;
    return size;
}
int sceIoClose(int fd) { (void)fd; return 0; }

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
    free(frame);
    free(scratch);
    if (argc > 1) ok = 0;
    if (!ok) { fprintf(stderr, "bitmap test failed\n"); return 1; }
    puts("bitmap: 1 passed");
    return 0;
}
