/*
 * PSPLINK
 * -----------------------------------------------------------------------
 * Licensed under the BSD license, see LICENSE in PSPLINK root for details.
 *
 * bitmap.h - PSPLINK kernel module bitmap code
 *
 * Copyright (c) 2005 James F <tyranid@gmail.com>
 *
 * $HeadURL: svn://svn.pspdev.org/psp/trunk/psplinkusb/psplink/bitmap.h $
 * $Id: bitmap.h 1622 2005-12-27 19:29:57Z tyranid $
 */

#ifndef __BITMAP_H__
#define __BITMAP_H__

int bitmapWriteRowRgb(const void *frame_addr, int format, int stride, int y, unsigned char *rgb_out);
int bitmapWrite(void *frame_addr, void *tmp_buf, int format, int stride, const char *file);

#endif
