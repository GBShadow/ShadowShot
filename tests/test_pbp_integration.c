#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "pspiofilemgr.h"
#include "pbp.h"
#include "sfo.h"

static unsigned char source_sfo[512], source_pbp[1024], result[2048], scratch[4096];
static const unsigned char *expected_title;
static int sfo_len, pbp_len, pos[4], opened[4], result_len, exists, api, pic1_enabled, digest_mismatch, fail_remove, fail_pbp_read, fail_pic1_read, fail_sfo_read, is_pic1_fd;

int sceKernelInitKeyConfig(void) { return api; }
int sceKernelUtilsSha1Digest(const unsigned char *data, unsigned int size, unsigned char *digest) {
    if (size != 128 || memcmp(data, expected_title, 128) != 0) digest_mismatch = 1;
    memset(digest, 0, 20); digest[0] = 0x12; return 0;
}
void *kalloc(unsigned int size, const char *name, int *id, int part, int type) { (void)size; (void)name; (void)part; (void)type; *id = 1; return scratch; }
void kfree(int id) { (void)id; }
int ini_getbool(const char *section, const char *key, int fallback, const char *path) { (void)section; (void)key; (void)fallback; (void)path; return pic1_enabled; }
int sceIoOpen(const char *path, int flags, int mode) {
    int fd; (void)mode;
    if (flags & PSP_O_CREAT) { if (exists) return -1; exists = 1; fd = 1; }
    else if (strstr(path, "source.pbp")) fd = 2;
    else if (strstr(path, "PARAM.SFO") || strstr(path, "xmb.sfo")) fd = 3;
    else if (strstr(path, "ICON0.PNG") || strstr(path, "default_icon0.png") || strstr(path, "PIC1.PNG") || strstr(path, "xmb_pic1.png")) fd = 3;
    else return -1;
    opened[fd] = 1; pos[fd] = 0;
    if (fd == 3 && (strstr(path, "ICON0.PNG") || strstr(path, "default_icon0.png") || strstr(path, "PIC1.PNG") || strstr(path, "xmb_pic1.png"))) {
        pos[fd] = -1;
        is_pic1_fd = strstr(path, "PIC1.PNG") || strstr(path, "xmb_pic1.png") ? 1 : 0;
    }
    return fd;
}
int sceIoLseek32(int fd, int offset, int whence) {
    int size = fd == 2 ? pbp_len : pos[fd] < 0 ? 4 : sfo_len;
    if (fd == 3 && pos[fd] < 0 && whence == PSP_SEEK_SET) { pos[fd] = -1 - offset; return offset; }
    if (fd == 3 && pos[fd] < 0 && whence == PSP_SEEK_END) { pos[fd] = -1 - (size + offset); return size + offset; }
    pos[fd] = (whence == PSP_SEEK_END ? size : 0) + offset; return pos[fd];
}
int sceIoRead(int fd, void *dst, int size) {
    const unsigned char *src = fd == 2 ? source_pbp : source_sfo;
    int offset = pos[fd], length = fd == 2 ? pbp_len : sfo_len;
    static const unsigned char icon[] = {1, 2, 3, 4};
    static const unsigned char pic1[] = {5, 6, 7, 8};
    if (fd == 2 && fail_pbp_read) return -1;
    if (fd == 3 && pos[fd] >= 0 && fail_sfo_read) return -1;
    if (fd == 3 && pos[fd] < 0 && is_pic1_fd && fail_pic1_read) return -1;
    if (fd == 3 && pos[fd] < 0) { src = is_pic1_fd ? pic1 : icon; offset = -pos[fd] - 1; length = 4; }
    if (offset < 0 || size < 0 || offset > length) return -1;
    if (size > length - offset) size = length - offset;
    memcpy(dst, src + offset, size);
    if (fd == 3 && pos[fd] < 0) pos[fd] -= size; else pos[fd] += size;
    return size;
}
int sceIoWrite(int fd, const void *src, int size) {
    if (fd != 1 || size < 0 || pos[fd] < 0 || size > (int)sizeof(result) - pos[fd]) return -1;
    memcpy(result + pos[fd], src, size); pos[fd] += size;
    if (pos[fd] > result_len) result_len = pos[fd];
    return size;
}
int sceIoClose(int fd) { opened[fd] = 0; return 0; }
int sceIoRemove(const char *path) { (void)path; if (fail_remove) return -1; exists = 0; return 0; }

static int verify_result(void) {
    struct pbp header;
    struct sfo sfo;
    int expected_end = (int)(sizeof(header) + SFO_SIZE + 4 + (pic1_enabled ? 4 : 0));
    memcpy(&header, result, sizeof(header));
    memcpy(&sfo, result + sizeof(header), sizeof(sfo));
    return exists && !opened[1] && !opened[2] && !opened[3] &&
        result_len == expected_end &&
        memcmp(header.id, "\0PBP", 4) == 0 && header.sfo_offset == sizeof(header) &&
        header.icon0_offset == sizeof(header) + SFO_SIZE &&
        header.icon1_offset == header.icon0_offset + 4 &&
        header.pic0_offset == header.icon1_offset &&
        header.pic1_offset == header.icon1_offset &&
        header.snd0_offset == (unsigned int)expected_end &&
        header.psp_offset == (unsigned int)expected_end &&
        header.psar_offset == (unsigned int)expected_end &&
        memcmp(sfo.id, "\0PSF", 4) == 0 && sfo.pair_count == 3 &&
        sfo.key_offset == 68 && sfo.value_offset == 100 &&
        memcmp(result + header.icon0_offset, "\1\2\3\4", 4) == 0 &&
        (!pic1_enabled || memcmp(result + header.pic1_offset, "\5\6\7\x8", 4) == 0);
}
int main(void) {
    FILE *file = fopen("xmb.sfo", "rb");
    struct pbp p = {{0, 'P', 'B', 'P'}, 0x10000, 40, 276, 280, 280, 280, 284, 284, 284};
    char id[12];
    int ok = 1;
    if (!file) return 1;
    sfo_len = (int)fread(source_sfo, 1, sizeof(source_sfo), file); fclose(file);
    if (sfo_len != SFO_SIZE) return 1;
    memcpy(source_pbp, &p, sizeof(p)); memcpy(source_pbp + 40, source_sfo, sfo_len);
    memcpy(source_pbp + 276, "\1\2\3\4\5\6\7\x8", 8); pbp_len = 284;
    api = 1; ok &= write_pbp("ms0:/shots", NULL, "ms0:/plugin/prxshot.prx") == 0 && verify_result();
    exists = result_len = 0; api = 2;
    ok &= write_pbp("ms0:/shots", NULL, "ms0:/plugin/prxshot.prx") == 0 && verify_result();
    exists = result_len = 0;
    ok &= write_pbp("ms0:/shots", "ms0:/source.pbp", "ms0:/plugin/prxshot.prx") == 0 && verify_result();
    memset(id, 0, sizeof(id)); expected_title = source_sfo + 104;
    ok &= generate_gameid("ms0:/source.pbp", id, sizeof(id)) == 128 && strcmp(id, "PS00000012") == 0 && !digest_mismatch;
    pic1_enabled = 1;
    for (api = 1; api <= 2; api++) {
        exists = result_len = 0;
        ok &= write_pbp("ms0:/shots", NULL, "ms0:/plugin/prxshot.prx") == 0 && verify_result();
    }
    exists = result_len = 0;
    ok &= write_pbp("ms0:/shots", "ms0:/source.pbp", "ms0:/plugin/prxshot.prx") == 0 && verify_result();
    exists = result_len = 0; fail_pbp_read = 1; fail_remove = 1;
    ok &= write_pbp("ms0:/shots", "ms0:/source.pbp", "ms0:/plugin/prxshot.prx") == -2 && exists && !opened[1] && !opened[2];
    fail_pbp_read = 0; fail_remove = 0;
    api = 2; pic1_enabled = 0; exists = result_len = 0; fail_sfo_read = 1; fail_remove = 0;
    ok &= write_pbp("ms0:/shots", NULL, "ms0:/plugin/prxshot.prx") == -1 && !exists && !opened[1] && !opened[3];
    fail_sfo_read = 0; pic1_enabled = 1; exists = result_len = 0; fail_pic1_read = 1; fail_remove = 1;
    ok &= write_pbp("ms0:/shots", NULL, "ms0:/plugin/prxshot.prx") == -2 && exists && !opened[1] && !opened[3];
    fail_pic1_read = 0; fail_remove = 0;
    {
        struct sfo *h = (struct sfo *)source_sfo;
        struct sfo_index *entry = (struct sfo_index *)(source_sfo + sizeof(*h));
        memset(source_sfo, 0, sizeof(source_sfo));
        memcpy(h->id, "\0PSF", 4); h->pair_count = 1;
        h->key_offset = sizeof(*h) + sizeof(*entry); h->value_offset = 44;
        entry->data_type = 2; entry->value_size = 10; entry->value_size_with_padding = 12;
        memcpy(source_sfo + h->key_offset, "DISC_ID", 8);
        memcpy(source_sfo + 44, "ULUS12345", 10);
        sfo_len = 56;
        p.icon0_offset = 40 + sfo_len; p.icon1_offset = p.pic0_offset = p.pic1_offset =
            p.snd0_offset = p.psp_offset = p.psar_offset = p.icon0_offset;
        memcpy(source_pbp, &p, sizeof(p)); memcpy(source_pbp + 40, source_sfo, sfo_len); pbp_len = p.psar_offset;
        memset(id, 0, sizeof(id));
        ok &= read_gameid("ms0:/source.pbp", id, sizeof(id)) == 1 && strcmp(id, "ULUS12345") == 0 && !opened[2];
    }
    {
        struct sfo *h = (struct sfo *)source_sfo;
        struct sfo_index *entry = (struct sfo_index *)(source_sfo + sizeof(*h));
        memset(source_sfo, 0, sizeof(source_sfo));
        memcpy(h->id, "\0PSF", 4); h->pair_count = 1;
        h->key_offset = sizeof(*h) + sizeof(*entry); h->value_offset = 44;
        entry->data_type = 2; entry->value_size = 6; entry->value_size_with_padding = 8;
        memcpy(source_sfo + h->key_offset, "TITLE", 6);
        memcpy(source_sfo + 44, "Title", 6);
        sfo_len = 154;
        p.icon0_offset = 40 + sfo_len; p.icon1_offset = p.pic0_offset = p.pic1_offset =
            p.snd0_offset = p.psp_offset = p.psar_offset = p.icon0_offset + 18;
        memcpy(source_pbp, &p, sizeof(p)); memcpy(source_pbp + 40, source_sfo, sfo_len);
        memset(source_pbp + p.icon0_offset, 0x5a, 18); pbp_len = p.psar_offset;
        expected_title = source_pbp + 40 + h->value_offset; digest_mismatch = 0;
        memset(id, 0, sizeof(id));
        ok &= generate_gameid("ms0:/source.pbp", id, sizeof(id)) == 128 &&
            strcmp(id, "PS00000012") == 0 && !digest_mismatch;
    }
    {
        /* V060-11: ERR-002 end-to-end via write_pbp (TITLE without NUL inside value_size) */
        struct sfo *h = (struct sfo *)source_sfo;
        struct sfo_index *entry = (struct sfo_index *)(source_sfo + sizeof(*h));
        struct sfo out_sfo;
        struct sfo_index out_title;
        memset(source_sfo, 0, sizeof(source_sfo));
        memcpy(h->id, "\0PSF", 4); h->pair_count = 1;
        h->key_offset = sizeof(*h) + sizeof(*entry); h->value_offset = 44;
        entry->data_type = 2; entry->value_size = 12; entry->value_size_with_padding = 128;
        memcpy(source_sfo + h->key_offset, "TITLE", 6);
        memcpy(source_sfo + 44, "ARK-4 Loader", 12);
        sfo_len = 44 + 128;
        p.icon0_offset = 40 + sfo_len; p.icon1_offset = p.icon0_offset + 4;
        p.pic0_offset = p.pic1_offset = p.icon1_offset;
        p.snd0_offset = p.psp_offset = p.psar_offset = p.pic1_offset;
        memcpy(source_pbp, &p, sizeof(p)); memcpy(source_pbp + 40, source_sfo, sfo_len);
        memcpy(source_pbp + p.icon0_offset, "\1\2\3\4", 4); pbp_len = p.psar_offset;
        api = 2; pic1_enabled = 0; exists = result_len = 0; fail_remove = fail_pbp_read = fail_pic1_read = fail_sfo_read = 0;
        ok &= write_pbp("ms0:/shots", "ms0:/source.pbp", "ms0:/plugin/prxshot.prx") == 0 && exists;
        memcpy(&out_sfo, result + sizeof(struct pbp), sizeof(out_sfo));
        memcpy(&out_title, result + sizeof(struct pbp) + sizeof(struct sfo), sizeof(out_title));
        ok &= out_title.value_size == 13 &&
            memcmp(result + sizeof(struct pbp) + out_sfo.value_offset + out_title.data_offset, "ARK-4 Loader\0", 13) == 0;
    }
    if (!ok) { fputs("PBP integration failed\n", stderr); return 1; }
    puts("PBP integration: VSH, UMD, homebrew, PIC1, ERR-002, failures, read_gameid and ID input passed"); return 0;
}
