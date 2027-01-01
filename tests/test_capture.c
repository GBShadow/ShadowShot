#include <stdio.h>
#include <stdint.h>

typedef int SceUID;
#define BMP_SIZE 391734
#define PSP_DISPLAY_SETBUF_NEXTFRAME 1
static int mode, display_error, bitmap_error, png_error, png_calls, screenshot_format_png, frees, volatile_frees, captured_stride;
static char memory[1];
static void *get_mem(int size, int *id) {
    (void)size;
    if (mode == 2) return NULL;
    *id = mode == 0 ? 42 : -1;
    return memory;
}
static void kfree(int id) { if (id == 42) frees++; }
static void kfree_volatile(void) { volatile_frees++; }
static int sceDisplayWaitVblankStart(void) { return 0; }
static int sceDisplayGetFrameBuf(void **frame, int *stride, int *format, int sync) {
    (void)sync; *frame = (void *)0x1000; *stride = 480; *format = 3; return display_error ? -1 : 0;
}
static int bitmapWrite(void *frame, void *buffer, int format, int stride, const char *path) {
    (void)frame; (void)buffer; (void)format; (void)path; captured_stride = stride; return bitmap_error;
}
static int pngWrite(const void *frame, int format, int stride, const char *path) {
    (void)frame; (void)format; (void)path; captured_stride = stride; png_calls++; return png_error;
}
#include "build/take_shot.inc"

int main(void) {
    int ok = 1;
    for (mode = 0; mode < 2; mode++) {
        for (display_error = 0; display_error < 2; display_error++) {
            for (bitmap_error = 0; bitmap_error >= -1; bitmap_error--) {
                int result;
                frees = volatile_frees = captured_stride = 0;
                result = take_shot("shot.bmp");
                ok &= result == (display_error || bitmap_error ? -1 : 0);
                ok &= frees == (mode == 0) && volatile_frees == (mode == 1);
                if (!display_error) ok &= captured_stride == 480;
            }
        }
    }
    mode = 2; frees = volatile_frees = 0;
    ok &= take_shot("shot.bmp") == -1 && frees == 0 && volatile_frees == 0;
    mode = 0; display_error = 0; bitmap_error = -2; frees = volatile_frees = 0;
    ok &= take_shot("shot.bmp") == -2 && frees == 1 && volatile_frees == 0;
    screenshot_format_png = 1; mode = 2; display_error = 0; png_error = 0; png_calls = 0; frees = volatile_frees = 0;
    ok &= take_shot("shot.png") == 0 && png_calls == 1 && frees == 0 && volatile_frees == 0;
    png_error = -2;
    ok &= take_shot("shot.png") == -2 && png_calls == 2;
    display_error = 1;
    ok &= take_shot("shot.png") == -1 && png_calls == 2;
    if (!ok) { fprintf(stderr, "capture test failed\n"); return 1; }
    puts("capture: 13 scenarios passed");
    return 0;
}
