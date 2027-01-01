/*
 * prxshot module
 * Copyright (C) 2011 Codestation
 * Licensed under the GNU General Public License, version 3 or later.
 * See COPYING.txt for details.
 */
#include <pspkernel.h>
#include <string.h>
#include "sfo.h"

#define SFO_WORKSPACE_SIZE (4096 - SFO_SIZE)

struct sfo_view {
    unsigned char *data;
    struct sfo *header;
    struct sfo_index *index;
    unsigned int size;
};

static int load_sfo(SceUID fd, char *buffer, int size, struct sfo_view *view) {
    unsigned int i, table_size;
    unsigned char *data;
    struct sfo *h;
    if (!buffer || size < (int)sizeof(struct sfo) || size > SFO_WORKSPACE_SIZE) return 0;
    data = (unsigned char *)buffer + SFO_SIZE;
    if (sceIoRead(fd, data, size) != size) return 0;
    h = (struct sfo *)data;
    if (memcmp(h->id, "\0PSF", 4) != 0 || h->pair_count > ((unsigned int)size - sizeof(*h)) / sizeof(struct sfo_index)) return 0;
    table_size = sizeof(*h) + h->pair_count * sizeof(struct sfo_index);
    if (h->key_offset < table_size || h->key_offset > h->value_offset || h->value_offset > (unsigned int)size) return 0;
    view->data = data; view->header = h; view->index = (struct sfo_index *)(data + sizeof(*h)); view->size = size;
    for (i = 0; i < h->pair_count; i++) {
        struct sfo_index *entry = &view->index[i];
        unsigned int key_bytes = h->value_offset - h->key_offset;
        unsigned int value_bytes = size - h->value_offset;
        if (entry->key_offset >= key_bytes || !memchr(data + h->key_offset + entry->key_offset, 0, key_bytes - entry->key_offset) ||
            entry->data_offset > value_bytes || entry->value_size_with_padding > value_bytes - entry->data_offset ||
            entry->value_size > entry->value_size_with_padding) return 0;
        if (entry->data_type == 2) {
            const char *key = (const char *)(data + h->key_offset + entry->key_offset);
            unsigned int nul_limit = strcmp(key, "TITLE") == 0 ? entry->value_size_with_padding : entry->value_size;
            if (!nul_limit || !memchr(data + h->value_offset + entry->data_offset, 0, nul_limit)) return 0;
        }
    }
    return 1;
}

static struct sfo_index *find_entry(struct sfo_view *view, const char *name) {
    unsigned int i;
    for (i = 0; i < view->header->pair_count; i++) {
        struct sfo_index *entry = &view->index[i];
        if (!strcmp((char *)view->data + view->header->key_offset + entry->key_offset, name)) return entry;
    }
    return NULL;
}

static int copy_string(SceUID fd, char *buffer, int size, char *out, int capacity, const char *key, int title) {
    struct sfo_view view;
    struct sfo_index *entry;
    if (!out || capacity <= 0 || !load_sfo(fd, buffer, size, &view)) return 0;
    entry = find_entry(&view, key);
    if (!entry || entry->data_type != 2 || entry->value_size > (unsigned int)capacity) return 0;
    memset(out, 0, capacity);
    if (title) {
        unsigned int available = view.size - view.header->value_offset - entry->data_offset;
        unsigned int copy_size = available < (unsigned int)capacity ? available : (unsigned int)capacity;
        memcpy(out, view.data + view.header->value_offset + entry->data_offset, copy_size);
        if (copy_size < (unsigned int)capacity) {
            unsigned int remaining = (unsigned int)capacity - copy_size;
            int extra = remaining < sizeof(struct sfo) ? (int)remaining : (int)sizeof(struct sfo);
            int total = 0;
            while (total < extra) {
                int read = sceIoRead(fd, out + copy_size + total, extra - total);
                if (read < 0) return 0;
                if (read == 0) break;
                total += read;
            }
        }
    } else {
        memcpy(out, view.data + view.header->value_offset + entry->data_offset, entry->value_size);
    }
    return title ? capacity : 1;
}

int read_sfo_id(SceUID fd, char *buffer, int size, char *id_buf, int id_size) {
    return copy_string(fd, buffer, size, id_buf, id_size, "DISC_ID", 0);
}

int read_sfo_title(SceUID fd, char *buffer, int size, char *id_buf, int id_size) {
    return copy_string(fd, buffer, size, id_buf, id_size, "TITLE", 1);
}

int read_sfo(SceUID fd, char *buffer, int size) {
    struct sfo_view view;
    struct sfo *out;
    struct sfo_index *entries;
    unsigned int count = 0, key_offset = 0, value_offset = 0;
    const char *names[] = { "PARENTAL_LEVEL", "TITLE" };
    unsigned int i;
    if (!load_sfo(fd, buffer, size, &view)) return 0;
    memset(buffer, 0, SFO_SIZE);
    out = (struct sfo *)buffer; entries = (struct sfo_index *)(buffer + sizeof(*out));
    memcpy(out->id, "\0PSF", 4); out->version = view.header->version;
    out->key_offset = 68; out->value_offset = 100;
    for (i = 0; i < 2; i++) {
        struct sfo_index *entry = find_entry(&view, names[i]);
        unsigned int copy_size, allocated;
        if (!entry) continue;
        if ((i == 0 && (entry->data_type != 4 || entry->value_size != 4)) ||
            (i == 1 && (entry->data_type != 2 || entry->value_size > 128))) return 0;
        copy_size = entry->value_size; allocated = i == 0 ? 4 : 128;
        entries[count] = *entry; entries[count].key_offset = key_offset; entries[count].data_offset = value_offset;
        entries[count].value_size_with_padding = allocated;
        if (i == 1 && (!entry->value_size || !memchr(view.data + view.header->value_offset + entry->data_offset, 0, entry->value_size))) {
            if (entry->value_size >= 128) return 0;
            entries[count].value_size = entry->value_size + 1;
        }
        strcpy(buffer + out->key_offset + key_offset, names[i]);
        key_offset += strlen(names[i]) + 1;
        memcpy(buffer + out->value_offset + value_offset, view.data + view.header->value_offset + entry->data_offset, copy_size);
        value_offset += allocated; count++;
    }
    entries[count].key_offset = key_offset; entries[count].alignment = 4; entries[count].data_type = 4;
    entries[count].value_size = entries[count].value_size_with_padding = 4; entries[count].data_offset = value_offset;
    strcpy(buffer + out->key_offset + key_offset, "VERSION");
    { unsigned int version = 0x10000; memcpy(buffer + out->value_offset + value_offset, &version, sizeof(version)); }
    out->pair_count = count + 1;
    return SFO_SIZE;
}
