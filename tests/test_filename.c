#include <stdio.h>
#include <string.h>
typedef int SceUID;
#define PSP_O_RDONLY 16
#define MAX_IMAGES 10000
static int last_id;
static char picture[32];
static char screenshot_filename[64];
static int sceIoOpen(const char *path, int flags, int mode) { (void)path; (void)flags; (void)mode; return -1; }
static int sceIoClose(int fd) { (void)fd; return 0; }
#include "build/filename.inc"

int main(void) {
    char output[64];
    int ok = 1;
    strcpy(picture, "%s/shot_%04d.bmp");
    validate_picture_setting(31);
    ok &= strcmp(picture, "%s/pic_%04d.bmp") == 0;
    strcpy(picture, "%s/shot_%04d.bmp"); last_id = 0;
    ok &= update_filename("ms0:/PSP/X", output) >= 0 && strcmp(output, "ms0:/PSP/X/shot_0000.bmp") == 0;
    strcpy(picture, "%s/%n_%04d.bmp"); last_id = 0;
    ok &= update_filename("ms0:/PSP/X", output) >= 0 && strcmp(output, "ms0:/PSP/X/pic_0000.bmp") == 0;
    strcpy(picture, "%s/before_%04d_after.bmp"); last_id = 0;
    ok &= update_filename("x", output) >= 0 && strcmp(output, "x/before_0000_after.bmp") == 0;
    strcpy(picture, "%s/abc_%04d.bmp"); last_id = 0;
    ok &= update_filename("123456789012345678901234567890123456789012345678901234567890", output) < 0;
    strcpy(picture, "%s/longprefix_%04d.bmp"); last_id = 0;
    ok &= update_filename("12345678901234567890123456789012345678901234567890", output) >= 0 && strcmp(output, "12345678901234567890123456789012345678901234567890/pic_0000.bmp") == 0;
    strcpy(picture, "%s/pic_%04d.bmp"); last_id = 0;
    ok &= update_filename("123456789012345678901234567890123456789012345678901", output) < 0;
    if (!ok) { fputs("filename test failed\n", stderr); return 1; }
    puts("filename: 7 scenarios passed"); return 0;
}
