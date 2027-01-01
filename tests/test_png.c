#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "pspkernel.h"
#include "pspdisplay.h"
#include "png.h"

#define MAX_OUT 524288
static unsigned char output[MAX_OUT];
static int output_size, file_exists, fail_open, fail_write, fail_close, fail_remove, short_write, removed;

int sceIoOpen(const char *path, int flags, int mode)
{
    (void)path; (void)mode;
    if (fail_open || (file_exists && (flags & PSP_O_EXCL))) return -1;
    file_exists = 1; output_size = 0; return 1;
}
int sceIoWrite(int fd, const void *data, int size)
{
    (void)fd;
    if (fail_write) return fail_write == 1 ? 0 : -1;
    if (short_write && size > 100) size = 100;
    if (size < 0 || size > MAX_OUT - output_size) return -1;
    memcpy(output + output_size, data, (size_t)size);
    output_size += size;
    return size;
}
int sceIoClose(int fd) { (void)fd; return fail_close ? -1 : 0; }
int sceIoRemove(const char *path) { (void)path; removed++; if (fail_remove) return -1; file_exists = 0; return 0; }

static void reset(void)
{
    file_exists = fail_open = fail_write = fail_close = fail_remove = short_write = removed = output_size = 0;
}

int main(int argc, char **argv)
{
    unsigned char *frame = calloc(512 * 272, 4);
    int ok = 1;
    if (!frame) return 2;
    frame[(0 * 512 + 0) * 4 + 0] = 0x11; frame[(0 * 512 + 0) * 4 + 1] = 0x22; frame[(0 * 512 + 0) * 4 + 2] = 0x33;
    frame[(0 * 512 + 479) * 4 + 0] = 0x44; frame[(0 * 512 + 479) * 4 + 1] = 0x55; frame[(0 * 512 + 479) * 4 + 2] = 0x66;
    frame[(271 * 512 + 0) * 4 + 0] = 0x12; frame[(271 * 512 + 0) * 4 + 1] = 0x34; frame[(271 * 512 + 0) * 4 + 2] = 0x56;
    frame[(271 * 512 + 479) * 4 + 0] = 0x77; frame[(271 * 512 + 479) * 4 + 1] = 0x88; frame[(271 * 512 + 479) * 4 + 2] = 0x99;
    frame[(136 * 512 + 240) * 4 + 0] = 0xaa; frame[(136 * 512 + 240) * 4 + 1] = 0xbb; frame[(136 * 512 + 240) * 4 + 2] = 0xcc;

    if (argc == 3 && strcmp(argv[1], "--dump") == 0) {
        FILE *fp;
        reset();
        ok = pngWrite(frame, PSP_DISPLAY_PIXEL_FORMAT_8888, 512, "dump.png") == 0 && output_size > 391952;
        fp = ok ? fopen(argv[2], "wb") : NULL;
        if (!fp || fwrite(output, 1, (size_t)output_size, fp) != (size_t)output_size) ok = 0;
        if (fp) fclose(fp);
        free(frame);
        return ok ? 0 : 1;
    }

    reset(); ok &= pngWrite(frame, PSP_DISPLAY_PIXEL_FORMAT_8888, 512, "shot.png") == 0 && output_size > 391952;
    reset(); short_write = 1; ok &= pngWrite(frame, PSP_DISPLAY_PIXEL_FORMAT_8888, 512, "shot.png") == 0 && output_size > 391952;
    reset(); ok &= pngWrite(frame, 99, 512, "shot.png") == -1 && !file_exists;
    reset(); ok &= pngWrite(frame, PSP_DISPLAY_PIXEL_FORMAT_8888, 479, "shot.png") == -1 && !file_exists;
    reset(); fail_open = 1; ok &= pngWrite(frame, PSP_DISPLAY_PIXEL_FORMAT_8888, 512, "shot.png") == -1 && removed == 0;
    reset(); file_exists = 1; ok &= pngWrite(frame, PSP_DISPLAY_PIXEL_FORMAT_8888, 512, "shot.png") == -1 && file_exists && removed == 0;
    reset(); fail_write = 1; ok &= pngWrite(frame, PSP_DISPLAY_PIXEL_FORMAT_8888, 512, "shot.png") == -1 && !file_exists && removed == 1;
    reset(); fail_close = 1; ok &= pngWrite(frame, PSP_DISPLAY_PIXEL_FORMAT_8888, 512, "shot.png") == -1 && !file_exists && removed == 1;
    reset(); fail_write = 2; fail_remove = 1; ok &= pngWrite(frame, PSP_DISPLAY_PIXEL_FORMAT_8888, 512, "shot.png") == -2 && file_exists && removed == 1;
    reset(); ok &= pngWrite(frame, PSP_DISPLAY_PIXEL_FORMAT_8888, 480, "shot.png") == 0 && output_size > 391952;
    reset(); ok &= pngWrite(frame, PSP_DISPLAY_PIXEL_FORMAT_565, 512, "shot.png") == 0 && output_size > 391952;
    reset(); ok &= pngWrite(frame, PSP_DISPLAY_PIXEL_FORMAT_5551, 512, "shot.png") == 0 && output_size > 391952;
    reset(); ok &= pngWrite(frame, PSP_DISPLAY_PIXEL_FORMAT_4444, 512, "shot.png") == 0 && output_size > 391952;
    free(frame);
    if (!ok) { fputs("PNG test failed\n", stderr); return 1; }
    puts("PNG: 13 scenarios passed");
    return 0;
}
