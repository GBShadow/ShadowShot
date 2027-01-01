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
#include <stdarg.h>
#include "logger.h"

int debug_log_enabled = 0;

static char debug_buffer[256];

int kwrite(const char *path, const void *buffer, int buflen) {
    int written = 0;
    SceUID file;
    file = sceIoOpen(path, PSP_O_APPEND | PSP_O_CREAT | PSP_O_WRONLY, 0777);
    if(file >= 0) {
        while (written < buflen) {
            int result = sceIoWrite(file, (const char *)buffer + written, buflen - written);
            if (result <= 0 || result > buflen - written) break;
            written += result;
        }
        if (sceIoClose(file) < 0) return 0;
    }
    return written;
}

int klog_error(const char *basedir, const void *buffer, int buflen) {
    if (!basedir || !buffer || buflen <= 0) return -1;
    const char *first = strncmp(basedir, "ef0:", 4) == 0 ? "ef0:/prxshot.log" : LOGFILE;
    const char *second = first[0] == 'e' ? LOGFILE : "ef0:/prxshot.log";
    if (kwrite(first, buffer, buflen) == buflen) return 0;
    return kwrite(second, buffer, buflen) == buflen ? 0 : -1;
}

void klog_debug(const char *basedir, const char *format, ...) {
    va_list args;
    int len;
    if (!debug_log_enabled || !format) return;
    va_start(args, format);
    len = vsnprintf(debug_buffer, sizeof(debug_buffer), format, args);
    va_end(args);
    if (len <= 0) return;
    if (len >= (int)sizeof(debug_buffer)) len = (int)sizeof(debug_buffer) - 1;
    klog_error(basedir ? basedir : "ms0:", debug_buffer, len);
}

