#include <stdio.h>
#include <string.h>
#include "sfo.h"
static unsigned char input[4096];
static int length, position, short_read, chunk_size;
int sceIoRead(int fd, void *dst, int size) {
    (void)fd;
    if (chunk_size && position >= 190 && size > chunk_size) size = chunk_size;
    if (short_read || size < 0 || position + size > length) return 0;
    memcpy(dst, input + position, size); position += size; return size;
}
static void fixture(void) {
    struct sfo *h = (struct sfo *)input;
    struct sfo_index *i = (struct sfo_index *)(input + sizeof(*h));
    memset(input, 0, sizeof(input));
    memcpy(h->id, "\0PSF", 4); h->version = 0x101; h->pair_count = 2;
    h->key_offset = sizeof(*h) + 2 * sizeof(*i); h->value_offset = 68;
    i[0].key_offset = 0; i[0].data_type = 2; i[0].value_size = 10; i[0].value_size_with_padding = 12; i[0].data_offset = 0;
    i[1].key_offset = 8; i[1].data_type = 2; i[1].value_size = 6; i[1].value_size_with_padding = 8; i[1].data_offset = 12;
    memcpy(input + h->key_offset, "DISC_ID\0TITLE\0", 14);
    memcpy(input + 68, "ULUS12345", 10); memcpy(input + 80, "Title", 6);
    length = 88; position = short_read = chunk_size = 0;
}
int main(void) {
    char buffer[4096], result[128];
    struct sfo *h = (struct sfo *)input;
    struct sfo_index *idx = (struct sfo_index *)(input + sizeof(*h));
    int ok = 1;
    fixture(); memset(result, 0, sizeof(result)); ok &= read_sfo_id(1, buffer, length, result, sizeof(result)) == 1 && strcmp(result, "ULUS12345") == 0;
    fixture(); memset(result, 0, sizeof(result)); ok &= read_sfo_title(1, buffer, length, result, sizeof(result)) == sizeof(result) && strcmp(result, "Title") == 0;
    fixture(); ok &= read_sfo(1, buffer, length) == SFO_SIZE && memcmp(buffer, "\0PSF", 4) == 0;
    fixture(); short_read = 1; ok &= read_sfo_id(1, buffer, length, result, sizeof(result)) == 0;
    fixture(); h->pair_count = 0xffffffff; ok &= read_sfo_id(1, buffer, length, result, sizeof(result)) == 0;
    fixture(); h->value_offset = 500; ok &= read_sfo_id(1, buffer, length, result, sizeof(result)) == 0;
    fixture(); idx[0].data_offset = 400; ok &= read_sfo_id(1, buffer, length, result, sizeof(result)) == 0;
    fixture(); idx[0].key_offset = 300; ok &= read_sfo_id(1, buffer, length, result, sizeof(result)) == 0;
    fixture(); memset(input + h->key_offset, 'x', h->value_offset - h->key_offset); ok &= read_sfo_id(1, buffer, length, result, sizeof(result)) == 0;
    fixture(); input[77] = 'X'; ok &= read_sfo_id(1, buffer, length, result, sizeof(result)) == 0;
    fixture(); input[1] = 'X'; ok &= read_sfo(1, buffer, length) == 0;
    fixture(); length = 3000; ok &= read_sfo_id(1, buffer, length, result, sizeof(result)) == 1 && strcmp(result, "ULUS12345") == 0;
    fixture(); length = 208; idx[1].value_size_with_padding = 128; input[90] = 0x5a;
    memset(result, 0, sizeof(result)); ok &= read_sfo_title(1, buffer, length, result, sizeof(result)) == sizeof(result) && result[10] == 0x5a;
    fixture(); idx[1].value_size = 5; idx[1].value_size_with_padding = 8; input[85] = 0;
    memset(result, 0, sizeof(result)); ok &= read_sfo_title(1, buffer, length, result, sizeof(result)) == sizeof(result) && strcmp(result, "Title") == 0;
    position = 0; ok &= read_sfo(1, buffer, length) == SFO_SIZE &&
        ((struct sfo_index *)(buffer + sizeof(struct sfo)))[0].value_size == 6;
    fixture(); idx[1].value_size = 5; idx[1].value_size_with_padding = 5;
    ok &= read_sfo_title(1, buffer, length, result, sizeof(result)) == 0;
    fixture(); length = 208; memset(input + 190, 0x5a, 18);
    memset(result, 0, sizeof(result)); ok &= read_sfo_title(1, buffer, 190, result, sizeof(result)) == sizeof(result) &&
        memcmp(result, input + 80, sizeof(result)) == 0;
    position = 0; chunk_size = 3;
    memset(result, 0, sizeof(result)); ok &= read_sfo_title(1, buffer, 190, result, sizeof(result)) == sizeof(result) &&
        memcmp(result, input + 80, sizeof(result)) == 0;
    {
        FILE *file = fopen("xmb.sfo", "rb");
        int bytes = file ? (int)fread(input, 1, sizeof(input), file) : -1;
        if (file) fclose(file);
        length = bytes; position = short_read = chunk_size = 0;
        ok &= bytes == 236 && read_sfo_title(1, buffer, length, result, sizeof(result)) == sizeof(result) && strcmp(result, "XMB") == 0;
    }
    if (!ok) { fputs("SFO test failed\n", stderr); return 1; }
    puts("SFO: 19 scenarios passed"); return 0;
}
