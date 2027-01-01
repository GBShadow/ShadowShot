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

#ifndef LOGGER_H_
#define LOGGER_H_

#include <string.h>
#include <stdio.h>

#define LOGFILE "ms0:/prxshot.log"
extern int debug_log_enabled;
int kwrite(const char *path, const void *buffer, int buflen);
int klog_error(const char *basedir, const void *buffer, int buflen);
void klog_debug(const char *basedir, const char *format, ...);

#define kprintf(...) klog_debug("ms0:", __VA_ARGS__)

#endif /* LOGGER_H_ */
