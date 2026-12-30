#include <stdio.h>
#include <string.h>
#include "pspiofilemgr.h"
#include "logger.h"
static char saved[128];
static int close_count, open_flags, open_fail;
int sceIoOpen(const char *path, int flags, int mode) {
    (void)mode;
    open_flags = flags;
    return open_fail || strcmp(path, LOGFILE) ? -1 : 1;
}
int sceIoWrite(int fd, const void *data, int size) {
    if (fd != 1 || size < 0 || size >= (int)sizeof(saved)) return -1;
    memcpy(saved, data, size); saved[size] = 0; return size;
}
int sceIoClose(int fd) { if (fd == 1) close_count++; return 0; }
int main(void) {
    const char message[] = "Failed to remove incomplete BMP\n";
    int ok = kwrite(LOGFILE, message, sizeof(message) - 1) == sizeof(message) - 1 &&
        strcmp(saved, message) == 0 && close_count == 1 && (open_flags & PSP_O_APPEND);
    open_fail = 1;
    ok &= kwrite(LOGFILE, message, sizeof(message) - 1) == 0 && close_count == 1;
    if (!ok) { fputs("logger test failed\n", stderr); return 1; }
    puts("logger: append and open failure passed"); return 0;
}
