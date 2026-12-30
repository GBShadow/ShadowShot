#include <stdio.h>
#include <string.h>
#include "pspiofilemgr.h"
#include "pbp.h"
#include "sfo.h"

static unsigned char output[4096], allocation[4096];
static int position[4], opened[4], exists, fail_at, step, removed, output_len;
static int should_fail(void) { return ++step == fail_at; }
int sceKernelInitKeyConfig(void) { return 1; }
int sceKernelUtilsSha1Digest(const unsigned char *data, unsigned int size, unsigned char *out) { (void)data; (void)size; memset(out, 0, 20); return 0; }
void *kalloc(unsigned int size, const char *name, int *id, int part, int type) { (void)size; (void)name; (void)part; (void)type; *id = 1; return allocation; }
void kfree(int id) { (void)id; }
int ini_getbool(const char *section, const char *key, int default_value, const char *path) { (void)section; (void)key; (void)default_value; (void)path; return 0; }
int read_sfo(int fd, char *buffer, int size) { unsigned char tmp[20]; if (size != 20 || sceIoRead(fd, tmp, 20) != 20) return 0; memset(buffer, 0x5a, SFO_SIZE); return SFO_SIZE; }
int read_sfo_id(int fd, char *buf, int size, char *id, int idsize) { (void)fd; (void)buf; (void)size; (void)id; (void)idsize; return 0; }
int read_sfo_title(int fd, char *buf, int size, char *id, int idsize) { return read_sfo_id(fd, buf, size, id, idsize); }
int sceIoOpen(const char *path, int flags, int mode) {
    int fd; (void)mode;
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
    if (should_fail() || fd != 1 || size < 0 || size > (int)sizeof(output) - position[fd]) return -1;
    memcpy(output + position[fd], buf, size); position[fd] += size;
    if (position[fd] > output_len) output_len = position[fd]; return size;
}
int sceIoLseek32(int fd, int offset, int whence) {
    if (should_fail()) return -1;
    position[fd] = (whence == PSP_SEEK_END ? (fd == 2 ? 20 : 4) : 0) + offset;
    return position[fd];
}
int sceIoClose(int fd) { int fail = should_fail(); opened[fd] = 0; return fail ? -1 : 0; }
int sceIoRemove(const char *path) { (void)path; removed++; exists = 0; return 0; }
static void reset(void) { memset(position, 0, sizeof(position)); memset(opened, 0, sizeof(opened)); memset(output, 0, sizeof(output)); exists = step = removed = output_len = 0; }
int main(void) {
    extern void *buffer;
    struct pbp *h = (struct pbp *)output;
    int ok = 1, steps;
    reset(); fail_at = -1; ok &= write_pbp("ms0:/shots", NULL, "ms0:/plugin/prxshot.prx") == 0; steps = step;
    ok &= exists && !opened[1] && !opened[2] && !opened[3] && output_len == 40 + SFO_SIZE + 4;
    ok &= memcmp(h->id, "\0PBP", 4) == 0 && h->sfo_offset == 40 && h->icon0_offset == 40 + SFO_SIZE && h->icon1_offset == 40 + SFO_SIZE + 4;
    for (int n = 1; n <= steps; n++) {
        reset(); fail_at = n; buffer = allocation; ok &= write_pbp("ms0:/shots", NULL, "ms0:/plugin/prxshot.prx") < 0;
        ok &= !exists && !opened[1] && !opened[2] && !opened[3];
    }
    reset(); exists = 1; fail_at = -1; buffer = allocation; write_pbp("ms0:/shots", NULL, "ms0:/plugin/prxshot.prx");
    ok &= exists && removed == 0;
    if (!ok) { fprintf(stderr, "PSCM test failed (steps=%d)\n", steps); return 1; }
    printf("PSCM: success, collision and %d injected failures passed\n", steps); return 0;
}
