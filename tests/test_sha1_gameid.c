#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include "pspiofilemgr.h"
#include "pbp.h"
#include "sfo.h"

static uint32_t rol32(uint32_t v, unsigned int n) { return (v << n) | (v >> (32 - n)); }

static void sha1_digest(const unsigned char *data, unsigned int len, unsigned char out[20]) {
    uint32_t h[5] = {0x67452301u, 0xefcdab89u, 0x98badcfeu, 0x10325476u, 0xc3d2e1f0u};
    unsigned char buf[256];
    unsigned int total = len + 1;
    uint64_t bits = (uint64_t)len * 8u;
    memset(buf, 0, sizeof(buf));
    memcpy(buf, data, len);
    buf[len] = 0x80;
    while ((total % 64) != 56) total++;
    for (int i = 0; i < 8; i++) buf[total + i] = (unsigned char)(bits >> (56 - i * 8));
    total += 8;
    for (unsigned int off = 0; off < total; off += 64) {
        uint32_t w[80], a = h[0], b = h[1], c = h[2], d = h[3], e = h[4];
        for (int i = 0; i < 16; i++)
            w[i] = ((uint32_t)buf[off + i * 4] << 24) | ((uint32_t)buf[off + i * 4 + 1] << 16) |
                   ((uint32_t)buf[off + i * 4 + 2] << 8) | (uint32_t)buf[off + i * 4 + 3];
        for (int i = 16; i < 80; i++) w[i] = rol32(w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16], 1);
        for (int i = 0; i < 80; i++) {
            uint32_t f, k, tmp;
            if (i < 20) { f = (b & c) | ((~b) & d); k = 0x5a827999u; }
            else if (i < 40) { f = b ^ c ^ d; k = 0x6ed9eba1u; }
            else if (i < 60) { f = (b & c) | (b & d) | (c & d); k = 0x8f1bbcdcu; }
            else { f = b ^ c ^ d; k = 0xca62c1d6u; }
            tmp = rol32(a, 5) + f + e + k + w[i];
            e = d; d = c; c = rol32(b, 30); b = a; a = tmp;
        }
        h[0] += a; h[1] += b; h[2] += c; h[3] += d; h[4] += e;
    }
    for (int i = 0; i < 5; i++) {
        out[i * 4] = (unsigned char)(h[i] >> 24);
        out[i * 4 + 1] = (unsigned char)(h[i] >> 16);
        out[i * 4 + 2] = (unsigned char)(h[i] >> 8);
        out[i * 4 + 3] = (unsigned char)h[i];
    }
}

static unsigned char pbp_data[1024], scratch[4096];
static int pbp_len, pbp_pos;

int sceKernelInitKeyConfig(void) { return 2; }
int sceKernelUtilsSha1Digest(const unsigned char *data, unsigned int size, unsigned char *digest) {
    sha1_digest(data, size, digest);
    return 0;
}
void *kalloc(unsigned int size, const char *name, int *id, int part, int type) { (void)size; (void)name; (void)part; (void)type; *id = 1; return scratch; }
void kfree(int id) { (void)id; }
int ini_getbool(const char *s, const char *k, int d, const char *p) { (void)s; (void)k; (void)p; return d; }
int sceIoOpen(const char *path, int flags, int mode) { (void)path; (void)flags; (void)mode; pbp_pos = 0; return 1; }
int sceIoLseek32(int fd, int offset, int whence) { (void)fd; pbp_pos = (whence == PSP_SEEK_END ? pbp_len : 0) + offset; return pbp_pos; }
int sceIoRead(int fd, void *dst, int size) {
    (void)fd;
    if (size < 0 || pbp_pos < 0 || pbp_pos > pbp_len) return -1;
    if (size > pbp_len - pbp_pos) size = pbp_len - pbp_pos;
    memcpy(dst, pbp_data + pbp_pos, size); pbp_pos += size; return size;
}
int sceIoWrite(int fd, const void *src, int size) { (void)fd; (void)src; (void)size; return -1; }
int sceIoClose(int fd) { (void)fd; return 0; }
int sceIoRemove(const char *path) { (void)path; return -1; }

static void build_pbp_with_title(const char *title, int sfo_len, unsigned char post_byte, int post_len) {
    struct pbp p = {{0, 'P', 'B', 'P'}, 0x10000, 40, 0, 0, 0, 0, 0, 0, 0};
    struct sfo *h = (struct sfo *)(pbp_data + 40);
    struct sfo_index *entry = (struct sfo_index *)(pbp_data + 40 + sizeof(*h));
    unsigned int title_len = (unsigned int)strlen(title) + 1;
    memset(pbp_data, 0, sizeof(pbp_data));
    memcpy(h->id, "\0PSF", 4);
    h->pair_count = 1;
    h->key_offset = sizeof(*h) + sizeof(*entry);
    h->value_offset = 44;
    entry->data_type = 2;
    entry->value_size = title_len;
    entry->value_size_with_padding = (title_len + 3u) & ~3u;
    memcpy(pbp_data + 40 + h->key_offset, "TITLE", 6);
    memcpy(pbp_data + 40 + 44, title, title_len);
    p.icon0_offset = 40 + (unsigned int)sfo_len;
    p.icon1_offset = p.pic0_offset = p.pic1_offset = p.snd0_offset = p.psp_offset = p.psar_offset = p.icon0_offset + (unsigned int)post_len;
    memcpy(pbp_data, &p, sizeof(p));
    if (post_len > 0) memset(pbp_data + p.icon0_offset, post_byte, (size_t)post_len);
    pbp_len = (int)p.psar_offset;
}

int main(void) {
    unsigned char digest[20];
    static const unsigned char abc_expected[20] = {
        0xa9,0x99,0x3e,0x36,0x47,0x06,0x81,0x6a,0xba,0x3e,0x25,0x71,0x78,0x50,0xc2,0x6c,0x9c,0xd0,0xd8,0x9d
    };
    char id[12];
    int ok = 1;
    sha1_digest((const unsigned char *)"abc", 3, digest);
    ok &= memcmp(digest, abc_expected, 20) == 0;
    build_pbp_with_title("MyHomebrew", 172, 0, 0);
    memset(id, 0, sizeof(id));
    ok &= generate_gameid("ms0:/homebrew.pbp", id, sizeof(id)) == 128 && strcmp(id, "PS0CB325C3") == 0;
    build_pbp_with_title("Title", 154, 0x5a, 18);
    memset(id, 0, sizeof(id));
    ok &= generate_gameid("ms0:/homebrew.pbp", id, sizeof(id)) == 128 && strcmp(id, "PS3C9C4ABF") == 0;
    if (!ok) { fputs("SHA-1 gameid test failed\n", stderr); return 1; }
    puts("SHA-1 gameid: FIPS vector, short title and post-SFO title match Python hashlib");
    return 0;
}
