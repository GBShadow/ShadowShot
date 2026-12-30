#include <stdio.h>
#include <string.h>
#include "pspiofilemgr.h"
#include "pbp.h"
#include "sfo.h"
#include "logger.h"

static unsigned char output[4096], allocation[2][4096];
static int position[5], opened[5], exists, fail_at, step, removed, output_len, remove_failure, log_open_fail;
static char screenshot_basedir[32] = "ef0:/shots", eboot_path[128], log_output[128];
static int log_length;
static void update_xmb_cache(void) {}
#include "build/pbp_thread.inc"
static int allocated[2], alloc_error, nested_trigger, nested_seen;
static int should_fail(void) { return ++step == fail_at; }
int sceKernelInitKeyConfig(void) { return 1; }
int sceKernelUtilsSha1Digest(const unsigned char *data, unsigned int size, unsigned char *out) { (void)data; (void)size; memset(out, 0, 20); return 0; }
void *kalloc(unsigned int size, const char *name, int *id, int part, int type) {
    (void)size; (void)name; (void)part; (void)type;
    for (int i = 0; i < 2; i++) if (!allocated[i]) { allocated[i] = 1; *id = i + 1; if (i == 1) nested_seen = 1; return allocation[i]; }
    alloc_error = 1; return NULL;
}
void kfree(int id) { if (id < 1 || id > 2 || !allocated[id - 1]) { alloc_error = 1; return; } allocated[id - 1] = 0; }
int ini_getbool(const char *section, const char *key, int default_value, const char *path) { (void)section; (void)key; (void)default_value; (void)path; return 0; }
int read_sfo(int fd, char *buffer, int size) {
    unsigned char tmp[20];
    if (nested_trigger) { nested_trigger = 0; if (write_pbp("ms0:/shots", NULL, "ms0:/plugin/prxshot.prx") >= 0) alloc_error = 1; }
    if (size != 20 || sceIoRead(fd, tmp, 20) != 20) return 0;
    memset(buffer, 0x5a, SFO_SIZE); return SFO_SIZE;
}
int read_sfo_id(int fd, char *buf, int size, char *id, int idsize) { (void)fd; (void)buf; (void)size; (void)id; (void)idsize; return 0; }
int read_sfo_title(int fd, char *buf, int size, char *id, int idsize) { return read_sfo_id(fd, buf, size, id, idsize); }
int sceIoOpen(const char *path, int flags, int mode) {
    int fd; (void)mode;
    if (!strcmp(path, "ef0:/prxshot.log") || !strcmp(path, "ms0:/prxshot.log")) {
        if (log_open_fail) return -1;
        opened[4] = 1; return 4;
    }
    if (should_fail()) return -1;
    if (flags & PSP_O_CREAT) { if (exists) return -1; exists = 1; fd = 1; }
    else if (strstr(path, "xmb.sfo")) fd = 2;
    else if (strstr(path, "default_icon0.png")) fd = 3;
    else return -1;
    opened[fd] = 1; position[fd] = 0; return fd;
}
int sceIoRead(int fd, void *buf, int size) {
    int available = (fd == 2 ? 20 : 4) - position[fd];
    if (should_fail()) return -1;
    if (size > available) size = available;
    if (size < 0) return -1;
    memset(buf, fd == 2 ? 0x11 : 0x33, size); position[fd] += size; return size;
}
int sceIoWrite(int fd, const void *buf, int size) {
    if (fd == 4) {
        if (size < 0 || size >= (int)sizeof(log_output) - log_length) return -1;
        memcpy(log_output + log_length, buf, size); log_length += size; log_output[log_length] = 0;
        return size;
    }
    if (should_fail() || fd != 1 || size < 0 || size > (int)sizeof(output) - position[fd]) return -1;
    memcpy(output + position[fd], buf, size); position[fd] += size;
    if (position[fd] > output_len) output_len = position[fd];
    return size;
}
int sceIoLseek32(int fd, int offset, int whence) {
    if (should_fail()) return -1;
    position[fd] = (whence == PSP_SEEK_END ? (fd == 2 ? 20 : 4) : 0) + offset;
    return position[fd];
}
int sceIoClose(int fd) { int fail = fd == 4 ? 0 : should_fail(); opened[fd] = 0; return fail ? -1 : 0; }
int sceIoRemove(const char *path) { (void)path; removed++; if (remove_failure) return -1; exists = 0; return 0; }
static void reset(void) { memset(position, 0, sizeof(position)); memset(opened, 0, sizeof(opened)); memset(output, 0, sizeof(output)); memset(allocated, 0, sizeof(allocated)); exists = step = removed = output_len = alloc_error = nested_seen = nested_trigger = remove_failure = 0; }
int main(void) {
    struct pbp *h = (struct pbp *)output;
    int ok = 1, steps;
    reset(); fail_at = -1; ok &= write_pbp("ms0:/shots", NULL, "ms0:/plugin/prxshot.prx") == 0; steps = step;
    ok &= exists && !opened[1] && !opened[2] && !opened[3] && output_len == 40 + SFO_SIZE + 4 && !allocated[0] && !alloc_error;
    ok &= memcmp(h->id, "\0PBP", 4) == 0 && h->sfo_offset == 40 && h->icon0_offset == 40 + SFO_SIZE && h->icon1_offset == 40 + SFO_SIZE + 4;
    for (int n = 1; n <= steps; n++) {
        reset(); fail_at = n; ok &= write_pbp("ms0:/shots", NULL, "ms0:/plugin/prxshot.prx") < 0;
        ok &= !exists && !opened[1] && !opened[2] && !opened[3] && !allocated[0] && !alloc_error;
    }
    reset(); exists = 1; fail_at = -1; write_pbp("ms0:/shots", NULL, "ms0:/plugin/prxshot.prx");
    ok &= exists && removed == 0 && !allocated[0];
    reset(); fail_at = 2; remove_failure = 1;
    ok &= write_pbp("ms0:/shots", NULL, "ms0:/plugin/prxshot.prx") == -2 && exists && removed == 1 && !allocated[0];
    reset(); fail_at = 2; remove_failure = 1; log_length = 0; log_open_fail = 0;
    ok &= pbp_thread_start(0, "ms0:/plugin/prxshot.prx") == -2 && exists && removed == 1 &&
        !opened[4] && strcmp(log_output, "Failed to remove incomplete PSCM.DAT\n") == 0;
    reset(); fail_at = 2; remove_failure = 1; log_length = 0; log_open_fail = 1;
    ok &= pbp_thread_start(0, "ms0:/plugin/prxshot.prx") == -3 && exists && removed == 1 && !opened[4];
    log_open_fail = 0;
    reset(); fail_at = -1; nested_trigger = 1;
    ok &= write_pbp("ms0:/shots", NULL, "ms0:/plugin/prxshot.prx") == 0 && nested_seen && !allocated[0] && !allocated[1] && !alloc_error;
    reset(); fail_at = -1;
    ok &= write_pbp("ms0:/shots", NULL, "ms0:/plugin/prxshot.prx") == 0;
    exists = 0;
    ok &= write_pbp("ms0:/shots", NULL, "ms0:/plugin/prxshot.prx") == 0 && !allocated[0] && !alloc_error;
    if (!ok) { fprintf(stderr, "PSCM test failed (steps=%d)\n", steps); return 1; }
    printf("PSCM: success, collision and %d injected failures passed\n", steps); return 0;
}
