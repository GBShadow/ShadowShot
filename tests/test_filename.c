#include <stdio.h>
#include <string.h>
typedef int SceUID;
#define PSP_O_RDONLY 16
#define MAX_IMAGES 10000
typedef struct { unsigned short year, month, day, hour, minute, second; unsigned int microsecond; } ScePspDateTime;
static int last_id, rtc_fail, file_collision, screenshot_format_png;
static char picture[32];
static char screenshot_filename[64];
static int sceRtcGetCurrentClockLocalTime(ScePspDateTime *dt) {
    if (rtc_fail) return -1;
    dt->year = 2027; dt->month = 1; dt->day = 2; dt->hour = 14; dt->minute = 30; dt->second = 5; dt->microsecond = 0;
    return 0;
}
static int sceIoOpen(const char *path, int flags, int mode) {
    (void)flags; (void)mode;
    if (file_collision && strstr(path, "20270102_143005")) return 1;
    return -1;
}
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
    /* V060-09/10: timestamp %t */
    strcpy(picture, "%s/shot_%t.bmp"); last_id = 0; rtc_fail = 0; file_collision = 0;
    ok &= update_filename("ms0:/PSP/X", output) >= 0 && strcmp(output, "ms0:/PSP/X/shot_20270102_143005.bmp") == 0;
    strcpy(picture, "%s/shot_%t_%04d.bmp"); last_id = 7;
    ok &= update_filename("ms0:/PSP/X", output) >= 0 && strcmp(output, "ms0:/PSP/X/shot_20270102_143005_0007.bmp") == 0;
    strcpy(picture, "%s/%t_%t.bmp"); last_id = 0;
    ok &= update_filename("ms0:/PSP/X", output) >= 0 && strcmp(output, "ms0:/PSP/X/pic_0000.bmp") == 0;
    strcpy(picture, "%s/%t_%x.bmp"); last_id = 0;
    ok &= update_filename("ms0:/PSP/X", output) >= 0 && strcmp(output, "ms0:/PSP/X/pic_0000.bmp") == 0;
    strcpy(picture, "%s/shot_%t.bmp"); last_id = 0; rtc_fail = 1;
    ok &= update_filename("ms0:/PSP/X", output) >= 0 && strcmp(output, "ms0:/PSP/X/pic_0000.bmp") == 0;
    rtc_fail = 0; file_collision = 1; last_id = 0;
    ok &= update_filename("ms0:/PSP/X", output) >= 0 && strcmp(output, "ms0:/PSP/X/pic_0000.bmp") == 0;
    file_collision = 0; strcpy(picture, "%s/shot_%t.bmp"); last_id = 0;
    ok &= update_filename("1234567890123456789012345678901234567890123456", output) >= 0 &&
        strcmp(output, "1234567890123456789012345678901234567890123456/pic_0000.bmp") == 0;
    /* V060-14/15: PNG extension selection */
    screenshot_format_png = 1; strcpy(picture, "%s/pic_%04d.bmp"); last_id = 0;
    ok &= update_filename("ms0:/PSP/X", output) >= 0 && strcmp(output, "ms0:/PSP/X/pic_0000.png") == 0;
    strcpy(picture, "%s/shot_%04d.png"); last_id = 3;
    ok &= update_filename("ms0:/PSP/X", output) >= 0 && strcmp(output, "ms0:/PSP/X/shot_0003.png") == 0;
    screenshot_format_png = 0;
    if (!ok) { fputs("filename test failed\n", stderr); return 1; }
    puts("filename: 16 scenarios passed"); return 0;
}
