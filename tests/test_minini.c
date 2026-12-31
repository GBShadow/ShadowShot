#include <stdio.h>
#include <string.h>
#include "pspiofilemgr.h"
#include "minIni.h"

static FILE *streams[4];

int sceIoOpen(const char *path, int flags, int mode) {
    (void)flags; (void)mode;
    for (int i = 1; i < 4; i++) {
        if (!streams[i]) {
            streams[i] = fopen(path, "rb");
            return streams[i] ? i : -1;
        }
    }
    return -1;
}
int sceIoRead(int fd, void *dst, int size) {
    if (fd < 1 || fd >= 4 || !streams[fd] || size < 0) return -1;
    return (int)fread(dst, 1, (size_t)size, streams[fd]);
}
int sceIoLseek32(int fd, int offset, int whence) {
    int origin = whence == PSP_SEEK_CUR ? SEEK_CUR : whence == PSP_SEEK_END ? SEEK_END : SEEK_SET;
    if (fd < 1 || fd >= 4 || !streams[fd]) return -1;
    if (fseek(streams[fd], offset, origin) != 0) return -1;
    return (int)ftell(streams[fd]);
}
int sceIoClose(int fd) {
    if (fd < 1 || fd >= 4 || !streams[fd]) return -1;
    fclose(streams[fd]); streams[fd] = NULL; return 0;
}

int main(void) {
    char name[64];
    int ok = 1;
    ok &= ini_getbool("General", "CreatePic1", 1, "prxshot.ini") == 0;
    ok &= ini_getbool("General", "PSPGoUseMS0", 1, "prxshot.ini") == 0;
    ok &= ini_getbool("General", "XMBClearCache", 1, "prxshot.ini") == 0;
    ok &= ini_getlhex("General", "ScreenshotKey", 0, "prxshot.ini") == 0x800000;
    ok &= ini_getl("General", "KeyTimeout", 99, "prxshot.ini") == 0;
    ok &= ini_gets("General", "ScreenshotName", "fallback", name, sizeof(name), "prxshot.ini") > 0;
    ok &= strcmp(name, "%s/pic_%04d.bmp") == 0;
    ok &= ini_getbool("General", "MissingKey", 1, "prxshot.ini") == 1;
    ok &= ini_getlhex("CustomKeys", "ULJM05800", 0x1234, "prxshot.ini") == 0x1234;
    ok &= ini_getbool("General", "CreatePic1", 1, "does-not-exist.ini") == 1;
    ok &= !streams[1] && !streams[2] && !streams[3];
    if (!ok) { fputs("minIni test failed\n", stderr); return 1; }
    puts("minIni: real prxshot.ini parsing and fallbacks passed");
    return 0;
}
