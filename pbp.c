/*
 *  prxshot module
 *
 *  Copyright (C) 2011  Codestation
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, either version 3 of the License, or
 *  (at your option) any later version.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#include <pspiofilemgr.h>
#include <pspinit.h>
#include <pspmodulemgr.h>
#include <psputils.h>
#include <string.h>
#include "kalloc.h"
#include "pbp.h"
#include "sfo.h"
#include "minIni.h"
#include "logger.h"

#define BUFFER_SIZE 4096

static int read_pbp_header(SceUID fd, struct pbp *header) {
    unsigned int offsets[8];
    int file_size = sceIoLseek32(fd, 0, PSP_SEEK_END);
    if (file_size < (int)sizeof(*header) || sceIoLseek32(fd, 0, PSP_SEEK_SET) < 0 ||
        sceIoRead(fd, header, sizeof(*header)) != sizeof(*header) ||
        memcmp(header->id, "\0PBP", 4) != 0) return -1;
    offsets[0] = header->sfo_offset; offsets[1] = header->icon0_offset;
    offsets[2] = header->icon1_offset; offsets[3] = header->pic0_offset;
    offsets[4] = header->pic1_offset; offsets[5] = header->snd0_offset;
    offsets[6] = header->psp_offset; offsets[7] = header->psar_offset;
    if (offsets[0] < sizeof(*header)) return -1;
    for (int i = 0; i < 8; i++)
        if (offsets[i] > (unsigned int)file_size || (i && offsets[i] < offsets[i - 1])) return -1;
    if (offsets[1] - offsets[0] < sizeof(struct sfo) || offsets[1] - offsets[0] > BUFFER_SIZE - SFO_SIZE) return -1;
    if (sceIoLseek32(fd, offsets[0], PSP_SEEK_SET) != (int)offsets[0]) return -1;
    return offsets[1] - offsets[0];
}

int read_gameid(const char *path, char *id_buf, int id_size) {
    struct pbp pbp_data;
    int res = 0;
    int buffer_id = -1;
    void *buffer = kalloc(BUFFER_SIZE, "pbp_blk", &buffer_id, PSP_MEMORY_PARTITION_KERNEL, PSP_SMEM_Low);
    if(!buffer) {
        kprintf("Cannot allocate pbp buffer\n");
        return 0;
    }
    SceUID fd = sceIoOpen(path, PSP_O_RDONLY, 0777);
    if(fd >= 0) {
        int size = read_pbp_header(fd, &pbp_data);
        if (size > 0) res = read_sfo_id(fd, buffer, size, id_buf, id_size);
        sceIoClose(fd);
    }
    kfree(buffer_id);
    return res;
}


int generate_gameid(const char *path, char *id_buf, int id_size) {
    struct pbp pbp_data;
    char title[128];
    int res = 0;
    int buffer_id = -1;
    void *buffer = kalloc(BUFFER_SIZE, "pbp_blk", &buffer_id, PSP_MEMORY_PARTITION_KERNEL, PSP_SMEM_Low);
    if(!buffer) {
        kprintf("Cannot allocate pbp buffer\n");
        return 0;
    }
    kprintf("Opening %s\n", path);
    SceUID fd = sceIoOpen(path, PSP_O_RDONLY, 0777);
    if(fd >= 0) {
        kprintf("Opened %s\n", path);
        int size = read_pbp_header(fd, &pbp_data);
        if (size > 0) res = read_sfo_title(fd, buffer, size, title, sizeof(title));
        if(res > 0) {
            kprintf("Title found: %s\n", title);
            // Just because all the Homebrew comes with the GAMEID of LocoRoco
            // we need a way to identity one homebrew from another.
            char digest[20];
            sceKernelUtilsSha1Digest((u8 *)title, (u32)res, (u8 *)digest);
            sprintf(buffer, "PS%08lX", (unsigned long)*(u32 *)digest);
            memcpy(id_buf, buffer, id_size-1);
            id_buf[id_size-1] = 0;
        } else {
            kprintf("Failed to get game title\n");
        }
        sceIoClose(fd);
    }
    kfree(buffer_id);
    return res;
}

static int write_all(SceUID fd, const void *data, int size) {
    const char *p = data;
    while (size > 0) {
        int written = sceIoWrite(fd, p, size);
        if (written <= 0 || written > size) return -1;
        p += written; size -= written;
    }
    return 0;
}

static int append_file(const char *path, SceUID fd, SceUID fdin, int imagesize, void *buffer) {
    int size, remaining, result = -1, owns = !(fdin >= 0 && imagesize > 0);
    SceUID ifd = owns ? sceIoOpen(path, PSP_O_RDONLY, 0777) : fdin;
    if (ifd < 0) return -1;
    if (owns) {
        size = sceIoLseek32(ifd, 0, PSP_SEEK_END);
        if (size < 0 || sceIoLseek32(ifd, 0, PSP_SEEK_SET) < 0) goto done;
    } else size = imagesize;
    remaining = size;
    while (remaining > 0) {
        int chunk = remaining < BUFFER_SIZE ? remaining : BUFFER_SIZE;
        int read = sceIoRead(ifd, buffer, chunk);
        if (read <= 0 || read > chunk || write_all(fd, buffer, read) < 0) goto done;
        remaining -= read;
    }
    result = size;
done:
    if (owns && sceIoClose(ifd) < 0) result = -1;
    return result;
}

void *create_path(void *buffer, const char *argp, const char *file) {
    strcpy(buffer, argp);
    strrchr(buffer, '/')[1] = 0;
    strcpy(buffer + strlen(buffer), file);
    return buffer;
}

int write_pbp(const char *path, const char *eboot, void *argp) {
    int buffer_id = -1;
    int pic1;
    void *buffer = kalloc(BUFFER_SIZE, "pbp_blk", &buffer_id, PSP_MEMORY_PARTITION_KERNEL, PSP_SMEM_Low);
    if(!buffer) {
        kprintf("Cannot allocate memory\n");
        return -1;
    }
    struct pbp pbp_data;
    memset(&pbp_data, 0, sizeof(struct pbp));
    char pbpname[48];
    SceUID sfo_fd = -1;
    int success = 0;
    if (!path || strlen(path) + sizeof("/PSCM.DAT") > sizeof(pbpname)) {
        kfree(buffer_id);
        return -1;
    }
    strcpy(pbpname, path);
    strcat(pbpname,"/PSCM.DAT");
    kprintf("Trying to open %s\n", pbpname);
    SceUID pbp_fd = sceIoOpen(pbpname, PSP_O_RDWR | PSP_O_CREAT | PSP_O_EXCL, 0777);
    if(pbp_fd < 0) {
        kprintf("Failed to create %s: %08X\n", pbpname, pbp_fd);
        kfree(buffer_id);
        return -1;
    }
    int api = sceKernelInitKeyConfig();
    if(eboot) {
        kprintf("Eboot found, opening %s\n", eboot);
        sfo_fd = sceIoOpen(eboot, PSP_O_RDONLY, 0777);
    } else {
        if(api == PSP_INIT_KEYCONFIG_VSH) {
            create_path(buffer, argp, "xmb.sfo");
            kprintf("VSH found, opening %s\n", (char *)buffer);
            sfo_fd = sceIoOpen(buffer, PSP_O_RDONLY, 0777);
        } else {
            kprintf("UMD found, opening %s\n", SFO_PATH);
            sfo_fd = sceIoOpen(SFO_PATH, PSP_O_RDONLY, 0777);
        }
    }
    if(sfo_fd < 0) {
        kprintf("failed to open the file\n");
        goto cleanup;
    }
    SceSize size;
    kprintf("Starting PSCM.DAT creation\n");
    if(eboot) {
        int sfo_size = read_pbp_header(sfo_fd, &pbp_data);
        if (sfo_size < 0) {
            goto cleanup;
        }
        size = sfo_size;
    } else {
        int source_size = sceIoLseek32(sfo_fd, 0, PSP_SEEK_END);
        if (source_size < 0 || sceIoLseek32(sfo_fd, 0, PSP_SEEK_SET) < 0) goto cleanup;
        size = source_size;
    }
    kprintf("Got SFO size: %i bytes\n", size);
    // create SFO data
    if(size > (BUFFER_SIZE - SFO_SIZE)) {
        kprintf("SFO size is too big: %i bytes\n", size);
        goto cleanup;
    }
    memcpy(pbp_data.id, "\0PBP", 4);
    pbp_data.sfo_offset = sizeof(struct pbp);
    kprintf("Reading SFO\n");
    size = read_sfo(sfo_fd, buffer, size);
    if (size != SFO_SIZE) goto cleanup;
    if(!eboot) {
        int close_result = sceIoClose(sfo_fd);
        sfo_fd = -1;
        if (close_result < 0) goto cleanup;
    }
    pbp_data.version = 0x10000;
    // write PBP header
    if (write_all(pbp_fd, &pbp_data, sizeof(struct pbp)) < 0) goto cleanup;
    // write SFO data
    if (write_all(pbp_fd, buffer, size) < 0) goto cleanup;
    if(eboot) {
        if (sceIoLseek32(sfo_fd, pbp_data.icon0_offset, PSP_SEEK_SET) < 0) goto cleanup;
    }
    int imgsize = pbp_data.icon1_offset - pbp_data.icon0_offset;
    if((!eboot || pbp_data.icon0_offset != pbp_data.icon1_offset) && api != PSP_INIT_KEYCONFIG_VSH) {
        strcpy(buffer, ICON0_PATH);
    } else {
        create_path(buffer, argp, "default_icon0.png");
    }
    pbp_data.icon0_offset = pbp_data.sfo_offset + size;
    // write ICON0.PNG
    { int copied = append_file(buffer, pbp_fd, sfo_fd, imgsize, buffer); if (copied < 0) goto cleanup; size = copied; }

    pbp_data.icon1_offset = pbp_data.icon0_offset + size;
    pbp_data.pic0_offset = pbp_data.icon0_offset + size;
    if(eboot) {
        if (sceIoLseek32(sfo_fd, pbp_data.pic1_offset, PSP_SEEK_SET) < 0) goto cleanup;
    }
    create_path(buffer, argp, "prxshot.ini");
    pic1 = ini_getbool("General", "CreatePic1", 1, buffer);
    if(pic1) {
        imgsize = pbp_data.snd0_offset - pbp_data.pic1_offset;
        if((!eboot || pbp_data.pic1_offset != pbp_data.snd0_offset)  && api != PSP_INIT_KEYCONFIG_VSH) {
            strcpy(buffer, PIC1_PATH);
        } else {
            if(api == PSP_INIT_KEYCONFIG_VSH) {
                create_path(buffer, argp, "xmb_pic1.png");
            } else {
                create_path(buffer, argp, "default_pic1.png");
            }
        }
    }
    pbp_data.pic1_offset = pbp_data.icon0_offset + size;
    // write PIC1.PNG
    if(pic1) {
        int copied = append_file(buffer, pbp_fd, sfo_fd, imgsize, buffer);
        if (copied < 0) goto cleanup;
        size = copied;
    } else {
        size = 0;
    }
    pbp_data.snd0_offset = pbp_data.pic1_offset + size;
    pbp_data.psp_offset = pbp_data.pic1_offset + size;
    pbp_data.psar_offset = pbp_data.pic1_offset + size;
    if (sceIoLseek32(pbp_fd, 0, PSP_SEEK_SET) < 0) goto cleanup;
    // write updated PBP header
    if (write_all(pbp_fd, &pbp_data, sizeof(struct pbp)) < 0) goto cleanup;
    success = 1;
cleanup:
    if (sfo_fd >= 0 && sceIoClose(sfo_fd) < 0) success = 0;
    if (sceIoClose(pbp_fd) < 0) success = 0;
    kfree(buffer_id);
    if (!success && sceIoRemove(pbpname) < 0) return -2;
    return success ? 0 : -1;
}
