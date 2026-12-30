#include <stdio.h>
#include <string.h>
#include "pbp.h"
#include "sfo.h"
typedef int SceUID;
#define BUFFER_SIZE 4096
#define PSP_SEEK_SET 0
#define PSP_SEEK_END 2
#define PSP_O_RDONLY 1
#define PSP_MEMORY_PARTITION_KERNEL 1
#define PSP_SMEM_Low 0
#define kprintf(...) ((void)0)
static unsigned char data[8192];
static int length, position, short_read, seek_failure;
int sceIoLseek32(int fd, int offset, int whence) {
    (void)fd;
    if (seek_failure) return -1;
    position = (whence == PSP_SEEK_END ? length : 0) + offset;
    return position;
}
int sceIoRead(int fd, void *target, int size) {
    (void)fd;
    if (short_read || position < 0 || size > length - position) return 0;
    memcpy(target, data + position, size); position += size; return size;
}
#include "build/pbp_header.inc"
static char storage[BUFFER_SIZE];
static void *kalloc(int size, const char *name, int *id, int part, int type) { (void)size; (void)name; (void)id; (void)part; (void)type; return storage; }
static void kfree(int id) { (void)id; }
int sceIoOpen(const char *path, int flags, int mode) { (void)path; (void)flags; (void)mode; position = 0; return 1; }
int sceIoClose(int fd) { (void)fd; return 0; }
int read_sfo_id(SceUID fd, char *buf, int size, char *id, int id_size) {
    (void)fd; (void)buf;
    if (size != 40 || position != 40 || id_size < 10) return 0;
    memcpy(id, "ULUS12345", 10); return 1;
}
#include "build/pbp_read.inc"
static void valid(void) {
    struct pbp p = {{0, 'P', 'B', 'P'}, 0x10000, 40, 80, 80, 80, 80, 80, 80, 80};
    memset(data, 0, sizeof(data)); memcpy(data, &p, sizeof(p));
    length = 80; position = short_read = seek_failure = 0;
}
int main(void) {
    struct pbp out, *p = (struct pbp *)data;
    char id[12] = {0};
    int ok = 1;
    valid(); ok &= read_pbp_header(1, &out) == 40 && position == 40;
    valid(); short_read = 1; ok &= read_pbp_header(1, &out) < 0;
    valid(); p->id[1] = 'X'; ok &= read_pbp_header(1, &out) < 0;
    valid(); p->sfo_offset = 81; ok &= read_pbp_header(1, &out) < 0;
    valid(); p->psar_offset = 81; ok &= read_pbp_header(1, &out) < 0;
    valid(); p->icon1_offset = 79; ok &= read_pbp_header(1, &out) < 0;
    valid(); length = 6000; p->icon0_offset = p->icon1_offset = p->pic0_offset = p->pic1_offset = p->snd0_offset = p->psp_offset = p->psar_offset = 5000; ok &= read_pbp_header(1, &out) < 0;
    valid(); seek_failure = 1; ok &= read_pbp_header(1, &out) < 0;
    valid(); length = 3040; p->icon0_offset = p->icon1_offset = p->pic0_offset = p->pic1_offset = p->snd0_offset = p->psp_offset = p->psar_offset = 3040; ok &= read_pbp_header(1, &out) == 3000;
    valid(); ok &= read_gameid("valid.pbp", id, sizeof(id)) == 1 && strcmp(id, "ULUS12345") == 0;
    valid(); p->icon0_offset = 9000; ok &= read_gameid("invalid.pbp", id, sizeof(id)) == 0;
    if (!ok) { fputs("PBP header test failed\n", stderr); return 1; }
    puts("PBP header: 11 scenarios passed"); return 0;
}
