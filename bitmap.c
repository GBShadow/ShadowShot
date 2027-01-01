/*
 * PSPLINK
 * -----------------------------------------------------------------------
 * Licensed under the BSD license, see LICENSE in PSPLINK root for details.
 *
 * bitmap.c - PSPLINK kernel module bitmap code
 *
 * Copyright (c) 2005 James F <tyranid@gmail.com>
 *
 * $HeadURL: svn://svn.pspdev.org/psp/trunk/psplinkusb/psplink/bitmap.c $
 * $Id: bitmap.c 2026 2006-10-14 13:09:48Z tyranid $
 */

#include <pspkernel.h>
#include <pspdisplay.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>

#define BMP_ID "BM"

struct BitmapHeader
{
	char id[2];
	uint32_t filesize;
	uint32_t reserved;
	uint32_t offset;
	uint32_t headsize;
	uint32_t width;
	uint32_t height;
	uint16_t planes;
	uint16_t bpp;
	uint32_t comp;
	uint32_t bitmapsize;
	uint32_t hres;
	uint32_t vres;
	uint32_t colors;
	uint32_t impcolors;
} __attribute__((packed));

static int fixed_write(int fd, void *data, int len)
{
	int writelen = 0;

	while(writelen < len)
	{
		int ret;

		ret = sceIoWrite(fd, data + writelen, len - writelen);
		if(ret <= 0)
		{
			writelen = -1;
			break;
		}
		writelen += ret;
	}

	return writelen;
}

int bitmapWriteRowRgb(const void *frame_addr, int format, int stride, int y, unsigned char *rgb_out)
{
	int i;
	if (!frame_addr || !rgb_out || stride < 480 || y < 0 || y >= 272)
		return -1;
	switch (format)
	{
		case PSP_DISPLAY_PIXEL_FORMAT_8888:
		{
			const uint8_t *p = (const uint8_t *)frame_addr + (size_t)y * (size_t)stride * 4;
			for (i = 0; i < 480; i++)
			{
				rgb_out[i * 3 + 0] = p[i * 4 + 0];
				rgb_out[i * 3 + 1] = p[i * 4 + 1];
				rgb_out[i * 3 + 2] = p[i * 4 + 2];
			}
			return 0;
		}
		case PSP_DISPLAY_PIXEL_FORMAT_5551:
		{
			const uint16_t *p = (const uint16_t *)frame_addr + (size_t)y * (size_t)stride;
			for (i = 0; i < 480; i++)
			{
				rgb_out[i * 3 + 0] = (uint8_t)((p[i] & 0x1F) << 3);
				rgb_out[i * 3 + 1] = (uint8_t)(((p[i] >> 5) & 0x1F) << 3);
				rgb_out[i * 3 + 2] = (uint8_t)(((p[i] >> 10) & 0x1F) << 3);
			}
			return 0;
		}
		case PSP_DISPLAY_PIXEL_FORMAT_565:
		{
			const uint16_t *p = (const uint16_t *)frame_addr + (size_t)y * (size_t)stride;
			for (i = 0; i < 480; i++)
			{
				rgb_out[i * 3 + 0] = (uint8_t)((p[i] & 0x1F) << 3);
				rgb_out[i * 3 + 1] = (uint8_t)(((p[i] >> 5) & 0x3F) << 2);
				rgb_out[i * 3 + 2] = (uint8_t)(((p[i] >> 11) & 0x1F) << 3);
			}
			return 0;
		}
		case PSP_DISPLAY_PIXEL_FORMAT_4444:
		{
			const uint16_t *p = (const uint16_t *)frame_addr + (size_t)y * (size_t)stride;
			for (i = 0; i < 480; i++)
			{
				rgb_out[i * 3 + 0] = (uint8_t)((p[i] & 0xF) << 4);
				rgb_out[i * 3 + 1] = (uint8_t)(((p[i] >> 4) & 0xF) << 4);
				rgb_out[i * 3 + 2] = (uint8_t)(((p[i] >> 8) & 0xF) << 4);
			}
			return 0;
		}
		default:
			return -1;
	}
}

static int write_bgr_rows(const void *frame, void *pixel_data, int format, int stride)
{
	uint8_t *line = (uint8_t *)pixel_data;
	uint8_t rgb[480 * 3];
	int h, i;
	for (h = 271; h >= 0; h--)
	{
		if (bitmapWriteRowRgb(frame, format, stride, h, rgb) < 0)
			return -1;
		for (i = 0; i < 480; i++)
		{
			line[i * 3 + 0] = rgb[i * 3 + 2];
			line[i * 3 + 1] = rgb[i * 3 + 1];
			line[i * 3 + 2] = rgb[i * 3 + 0];
		}
		line += 480 * 3;
	}
	return 0;
}

int write_8888_data(void *frame, void *pixel_data, int stride)
{
	return write_bgr_rows(frame, pixel_data, PSP_DISPLAY_PIXEL_FORMAT_8888, stride);
}

int write_5551_data(void *frame, void *pixel_data, int stride)
{
	return write_bgr_rows(frame, pixel_data, PSP_DISPLAY_PIXEL_FORMAT_5551, stride);
}

int write_565_data(void *frame, void *pixel_data, int stride)
{
	return write_bgr_rows(frame, pixel_data, PSP_DISPLAY_PIXEL_FORMAT_565, stride);
}

int write_4444_data(void *frame, void *pixel_data, int stride)
{
	return write_bgr_rows(frame, pixel_data, PSP_DISPLAY_PIXEL_FORMAT_4444, stride);
}

int bitmapWrite(void *frame_addr, void *tmp_buf, int format, int stride, const char *file)
{
	struct BitmapHeader *bmp;
	void *pixel_data = tmp_buf + sizeof(struct BitmapHeader);
	int fd;

	if (stride < 480) return -1;
	bmp = (struct BitmapHeader *) tmp_buf;
	memset(bmp, 0, sizeof(struct BitmapHeader));
	memcpy(bmp->id, BMP_ID, sizeof(bmp->id));
	bmp->filesize = 480*272*3 + sizeof(struct BitmapHeader);
	bmp->offset = sizeof(struct BitmapHeader);
	bmp->headsize = 0x28;
	bmp->width = 480;
	bmp->height = 272;
	bmp->planes = 1;
	bmp->bpp = 24;
	bmp->bitmapsize = 480*272*3;
	bmp->hres = 2834;
	bmp->vres = 2834;

	switch(format)
	{
		case PSP_DISPLAY_PIXEL_FORMAT_565: write_565_data(frame_addr, pixel_data, stride);
										   break;
		case PSP_DISPLAY_PIXEL_FORMAT_5551: write_5551_data(frame_addr, pixel_data, stride); 
										   break;
		case PSP_DISPLAY_PIXEL_FORMAT_4444: write_4444_data(frame_addr, pixel_data, stride);
											break;
		case PSP_DISPLAY_PIXEL_FORMAT_8888: write_8888_data(frame_addr, pixel_data, stride);
											break;
		default: return -1;
	};

	if((fd = sceIoOpen(file, PSP_O_WRONLY | PSP_O_CREAT | PSP_O_EXCL, 0777)) >= 0) {
		int result = fixed_write(fd, tmp_buf, bmp->filesize);
		int close_result = sceIoClose(fd);
		if(result == (int)bmp->filesize && close_result >= 0)
			return 0;
		if(sceIoRemove(file) < 0)
			return -2;
	}
	return -1;
}
