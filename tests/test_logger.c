#include <stdio.h>
#include <string.h>
#include "pspiofilemgr.h"
#include "logger.h"
static char saved[512], opened_path[64];
static int close_count, open_flags, open_fail, length, short_write, close_fail;
int sceIoOpen(const char *path, int flags, int mode) {
    (void)mode;
    open_flags = flags;
    if ((strncmp(path, "ms0:", 4) == 0 && (open_fail & 1)) ||
        (strncmp(path, "ef0:", 4) == 0 && (open_fail & 2))) return -1;
    strcpy(opened_path, path);
    return 1;
}
int sceIoWrite(int fd, const void *data, int size) {
    if (fd != 1 || size < 0 || size >= (int)sizeof(saved) - length) return -1;
    if (short_write && size > 3) size = 3;
    memcpy(saved + length, data, size); length += size; saved[length] = 0; return size;
}
int sceIoClose(int fd) { if (fd == 1) close_count++; return close_fail ? -1 : 0; }
int main(void) {
    const char message[] = "Failed to remove incomplete BMP\n";
    int ok = kwrite(LOGFILE, message, sizeof(message) - 1) == sizeof(message) - 1 &&
        strcmp(saved, message) == 0 && close_count == 1 && (open_flags & PSP_O_APPEND);
    open_fail = 1;
    ok &= kwrite(LOGFILE, message, sizeof(message) - 1) == 0 && close_count == 1;
    length = 0; short_write = 1;
    ok &= klog_error("ef0:/PSP/SCREENSHOT", message, sizeof(message) - 1) == 0 &&
        strcmp(opened_path, "ef0:/prxshot.log") == 0 && strcmp(saved, message) == 0;
    length = 0; open_fail = 1;
    ok &= klog_error("ms0:/PSP/SCREENSHOT", message, sizeof(message) - 1) == 0 &&
        strcmp(opened_path, "ef0:/prxshot.log") == 0 && strcmp(saved, message) == 0;
    open_fail = 3;
    ok &= klog_error("ef0:/PSP/SCREENSHOT", message, sizeof(message) - 1) == -1;
    open_fail = 0; close_fail = 1; length = 0;
    ok &= klog_error("ef0:/PSP/SCREENSHOT", message, sizeof(message) - 1) == -1;
    close_fail = 0;
    ok &= klog_error(NULL, message, sizeof(message) - 1) == -1;
    ok &= klog_error("ef0:/PSP/SCREENSHOT", message, 0) == -1;
    ok &= klog_error("ef0:/PSP/SCREENSHOT", NULL, 4) == -1;
    debug_log_enabled = 0; close_count = 0; length = 0; saved[0] = 0;
    kprintf("ignored %d\n", 1);
    klog_debug_write("ms0:/PSP/SCREENSHOT", "ignored_direct\n", 15);
    ok &= close_count == 0 && length == 0;
    ok &= klog_error("ms0:/PSP/SCREENSHOT", message, sizeof(message) - 1) == 0 &&
        strcmp(saved, message) == 0;
    debug_log_enabled = 1; open_fail = 1; length = 0; saved[0] = 0;
    kprintf("dbg=%d\n", 42);
    ok &= strcmp(opened_path, "ef0:/prxshot.log") == 0 && strcmp(saved, "dbg=42\n") == 0;
    {
        char big[320];
        memset(big, 'A', sizeof(big) - 1); big[sizeof(big) - 1] = 0;
        open_fail = 0; length = 0; saved[0] = 0;
        klog_debug_write("ms0:/PSP/SCREENSHOT", big, (int)strlen(big));
        ok &= length == 255 && saved[253] == 'A' && saved[254] == '\n' && saved[255] == 0;
    }
    open_fail = 3; length = 0;
    kprintf("unreachable\n");
    ok &= length == 0;
    debug_log_enabled = 0;
    if (!ok) { fputs("logger test failed\n", stderr); return 1; }
    puts("logger: append, short writes, fallback, guards, debug_log and failures passed"); return 0;
}
