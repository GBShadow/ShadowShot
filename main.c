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

#include <pspsdk.h>
#include <pspkernel.h>
#include <pspdisplay.h>
#include <pspthreadman.h>
#include <pspctrl.h>
#include <pspinit.h>
#include <pspsyscon.h>
#include <pspkerror.h>
#include <psprtc.h>

#include <stdio.h>
#include <string.h>

#include "pspdefs.h"
#include "kalloc.h"
#include "bitmap.h"
#include "png.h"
#include "pbp.h"
#include "minIni.h"
#include "logger.h"

PSP_MODULE_INFO("prxshot", 0x1000, 0, 3);
PSP_MAIN_THREAD_ATTR(0);
PSP_HEAP_SIZE_KB(8);

#define PICTURE_DIR_MS "ms0:/PSP/SCREENSHOT"
#define PICTURE_DIR_GO "ef0:/PSP/SCREENSHOT"
#define GAMEID_DIR "disc0:/UMD_DATA.BIN"
#define SHOT_BLK_NAME "shot_blk"
#define MAX_IMAGES 10000
#define BMP_SIZE 391734

// file paths and files
char eboot_path[128];
char ini_path[128];
char screenshot_filename[64];
char screenshot_basedir[32];
char picture[32];

char gameid[12];
SceUID last_id = 0;
int game_found = 0;
int eboot_found = 0;
int directory_ready = 0;
STMOD_HANDLER previous = NULL;
int module_found = 0;
int umd_need_gameid = 0;

// prxshot.ini settings
int key_button;
static int led_feedback = 1;
static int screenshot_format_png = 0;
int force_ms0;
int clear_cache;
unsigned int key_timeout;

unsigned int last_msecs = 0;

void *get_mem(SceSize size, int *id) {
    void *mem = NULL;
    int api = sceKernelInitKeyConfig();
    if((game_found || api == PSP_INIT_KEYCONFIG_VSH) && sceKernelGetModel() >= PSP_MODEL_SLIM) {
        // use the umd cache only if is a game and slim or superior
        mem = kalloc(size, SHOT_BLK_NAME, id, PSP_MEMORY_PARTITION_UMDCACHE, PSP_SMEM_Low);
    }
    if(!mem) {
        // else get the memory from kernel
        mem = kalloc(size, SHOT_BLK_NAME, id, PSP_MEMORY_PARTITION_KERNEL, PSP_SMEM_Low);
        if(!mem && api == PSP_INIT_KEYCONFIG_GAME) {
            // as a last resort, use the volatile mem
            mem = kalloc_volatile();
        }
    }
	return mem;
}

int take_shot(const char *path) {
	void *frame_addr;
	SceUID block_id = -1;
	int frame_width, pixel_format;
	unsigned int ptr;
	int result = -1;
	if (screenshot_format_png) {
		sceDisplayWaitVblankStart();
		if (sceDisplayGetFrameBuf(&frame_addr, &frame_width, &pixel_format, PSP_DISPLAY_SETBUF_NEXTFRAME) >= 0 && frame_addr) {
			ptr = (unsigned int)frame_addr;
			ptr |= ptr & 0x80000000 ? 0xA0000000 : 0x40000000;
			result = pngWrite((void *)ptr, pixel_format, frame_width, path);
		}
		return result;
	}
	void *mem = get_mem(BMP_SIZE, &block_id);
	if(mem) {
		sceDisplayWaitVblankStart();
		if(sceDisplayGetFrameBuf(&frame_addr, &frame_width, &pixel_format, PSP_DISPLAY_SETBUF_NEXTFRAME) >= 0 && frame_addr) {
			ptr = (unsigned int)frame_addr;
			ptr |= ptr & 0x80000000 ?  0xA0000000 : 0x40000000;
			result = bitmapWrite((void *)ptr, mem, pixel_format, frame_width, path);
		}
		block_id >= 0 ? kfree(block_id) : kfree_volatile();
	}
	return result;
}

static const char *default_picture_format(void) {
    return screenshot_format_png ? "%s/pic_%04d.png" : "%s/pic_%04d.bmp";
}

static int valid_picture_format(const char *format) {
    const char *p;
    const char *ext = screenshot_format_png ? ".png" : ".bmp";
    int numbers = 0, timestamps = 0;
    if (strncmp(format, "%s/", 3) != 0) return 0;
    p = format + 3;
    while (*p) {
        if (*p == '%') {
            if (!numbers && strncmp(p, "%04d", 4) == 0) {
                numbers = 1;
                p += 4;
            } else if (!timestamps && strncmp(p, "%t", 2) == 0) {
                timestamps = 1;
                p += 2;
            } else {
                return 0;
            }
        } else {
            if (*p == '/' || *p == '\\' || (unsigned char)*p < 32) return 0;
            p++;
        }
    }
    return (numbers || timestamps) && p - format >= 4 && strcmp(p - 4, ext) == 0;
}

static void validate_picture_setting(int length) {
    if (length >= (int)sizeof(picture) - 1 || !valid_picture_format(picture))
        strcpy(picture, default_picture_format());
}

static int format_timestamp(char *out, int capacity) {
    ScePspDateTime dt;
    if (sceRtcGetCurrentClockLocalTime(&dt) < 0) return -1;
    int len = snprintf(out, (size_t)capacity, "%04u%02u%02u_%02u%02u%02u",
        (unsigned int)dt.year, (unsigned int)dt.month, (unsigned int)dt.day,
        (unsigned int)dt.hour, (unsigned int)dt.minute, (unsigned int)dt.second);
    return (len > 0 && len < capacity) ? len : -1;
}

static int render_picture_path(char *out, int capacity, const char *format, const char *basedir, int id, const char *timestamp) {
    const char *p = format;
    int pos = 0;
    while (*p) {
        if (strncmp(p, "%s", 2) == 0) {
            int n = snprintf(out + pos, (size_t)(capacity - pos), "%s", basedir);
            if (n < 0 || pos + n >= capacity) return -1;
            pos += n; p += 2;
        } else if (strncmp(p, "%t", 2) == 0) {
            int n = snprintf(out + pos, (size_t)(capacity - pos), "%s", timestamp);
            if (n < 0 || pos + n >= capacity) return -1;
            pos += n; p += 2;
        } else if (strncmp(p, "%04d", 4) == 0) {
            int n = snprintf(out + pos, (size_t)(capacity - pos), "%04d", id);
            if (n < 0 || pos + n >= capacity) return -1;
            pos += n; p += 4;
        } else {
            if (pos + 1 >= capacity) return -1;
            out[pos++] = *p++;
        }
    }
    out[pos] = 0;
    return pos;
}

int update_filename(const char *basedir, char *filename) {
    int end = last_id;
    const char *fallback = default_picture_format();
    const char *format = valid_picture_format(picture) ? picture : fallback;
    char timestamp[20] = {0};
    int has_ts = strstr(format, "%t") != NULL;
    int has_num = strstr(format, "%04d") != NULL;
    if (has_ts && format_timestamp(timestamp, sizeof(timestamp)) < 0) {
        format = fallback;
        has_ts = 0;
        has_num = 1;
    }
    if (has_ts && !has_num) {
        if (render_picture_path(filename, sizeof(screenshot_filename), format, basedir, last_id, timestamp) >= 0) {
            SceUID fd = sceIoOpen(filename, PSP_O_RDONLY, 0777);
            if (fd < 0) return last_id;
            sceIoClose(fd);
        }
        format = fallback;
        has_ts = 0;
        has_num = 1;
    }
    do {
        int len = render_picture_path(filename, sizeof(screenshot_filename), format, basedir, last_id, timestamp);
        if (len < 0) {
            format = fallback;
            has_ts = 0;
            len = render_picture_path(filename, sizeof(screenshot_filename), format, basedir, last_id, timestamp);
            if (len < 0) return -1;
        }
        last_id++;
        if (last_id == MAX_IMAGES)
            last_id = 0;
        SceUID fd = sceIoOpen(filename, PSP_O_RDONLY, 0777);
        if (fd < 0) {
            return last_id;
        }
        sceIoClose(fd);
    } while (end != last_id);
    return -1;
}

int get_eboot_gameid(char *buffer) {
    char gameid[12];
    if(*eboot_path) {
	    kprintf("using %s as eboot path\n", eboot_path);
        if(generate_gameid(eboot_path, gameid, sizeof(gameid))) {
            kprintf("Got gameid: %s\n", gameid);
            strcpy(buffer, gameid);
            game_found = 1;
            return 1;
        }
	}
	return 0;
}

int get_umd_gameid(char *buffer) {
    char gameid[12];
    kprintf("Trying to open %s\n", GAMEID_DIR);
    SceUID fd = sceIoOpen(GAMEID_DIR, PSP_O_RDONLY, 0777);
    if(fd >= 0) {
        kprintf("UMD/ISO found\n");
        game_found = 1;
        sceIoRead(fd, gameid, 10);
        gameid[10] = 0;
        sceIoClose(fd);
        strcpy(buffer, gameid);
        if(gameid[4] == '-')
            strcpy(buffer + 4, gameid + 5);
        return 1;
    }
    return 0;
}

int build_gamedir(char *dir, const char *argp) {
    if(!directory_ready) {
        directory_ready = 1;
        int model = sceKernelGetModel();
        kprintf("Directory doesn't exists or is outdated\n");
        if(force_ms0)
            model = PSP_MODEL_SLIM;
        strcpy(dir, model == PSP_MODEL_GO ? PICTURE_DIR_GO : PICTURE_DIR_MS);
        kprintf("Creating base directory %s\n", dir);
        sceIoMkdir(dir, 0777);
        strcat(dir,"/");
        if(sceKernelInitKeyConfig() == PSP_INIT_KEYCONFIG_VSH) {
            strcat(dir, "XMB");
        } else if(*gameid) {
            strcat(dir, gameid);
        } else if(!get_eboot_gameid(dir + strlen(model == PSP_MODEL_GO ? PICTURE_DIR_GO : PICTURE_DIR_MS)+1)) {
            strcat(dir, "Homebrew");
        }
        kprintf("Creating directory %s\n", dir);
        sceIoMkdir(dir, 0777);
        return 1;
    }
    return 0;
}

// this causes problems to game categories D:
void update_xmb_cache() {
    if(clear_cache && sceKernelInitKeyConfig() == PSP_INIT_KEYCONFIG_VSH) {
        kprintf("Refreshing the xmb cache\n");
        sceIoDevctl("fatms0:", 0x0240D81E, NULL, 0, NULL, 0);
    }
}

int pbp_thread_start(SceSize args, void *argp) {
    kprintf("pbp_thread_start called\n");
    int result = write_pbp(screenshot_basedir, *eboot_path ? eboot_path : NULL, argp);
    if (result == -2) {
        const char message[] = "Failed to remove incomplete PSCM.DAT\n";
        if (klog_error(screenshot_basedir, message, sizeof(message) - 1) < 0)
            return -3;
    }
    if (result < 0) return result;
    // refresh the cache after creating the PSCM.DAT
    update_xmb_cache();
    return 0;
}

int module_start_handler(SceModule2 *module) {
    kprintf("Loading: %s\n", module->modname);
    if(!module_found) {
        const char *path = NULL;
        if(!*eboot_path) {
            path = sceKernelInitFileName();
            if(path) {
                kprintf("Got path: %s\n", path);
                strcpy(eboot_path, path);
            }
        }
        if(sceKernelInitKeyConfig() == PSP_INIT_KEYCONFIG_POPS) {
            kprintf("POPS found: %s\n", path);
            directory_ready = 0;
            module_found = 1;
        } else if(sceKernelInitKeyConfig() == PSP_INIT_KEYCONFIG_GAME) {
            // user module found
            if((module->text_addr & 0x80000000) != 0x80000000) {
                kprintf("User module found\n");
                if(!strcmp(module->modname, "aLoader") ||
                // blacklist open idea loader
                !strcmp(module->modname, "OpenIdeaController") ||
                !strcmp(module->modname, "ISO Loader Eboot") ||
                // blacklist the Prometheus iso loader
                !strcmp(module->modname, "PLoaderGUI")) {
                    // loader found, so a ISO has been loaded
                    kprintf("Loader detected: %s\n", module->modname);
                    module_found = 1;
                    umd_need_gameid = 1;
                    directory_ready = 0;
                } else if(strcmp(module->modname, "sceKernelLibrary")) {
                    // eboot found
                    kprintf("EBOOT detected\n");
                    module_found = 1;
                    eboot_found = 1;
                    directory_ready = 0;
                }
            }
        } else {
            kprintf("Unknown mode detected: %08X\n", sceKernelInitKeyConfig());
        }
    }
    return previous ? previous(module) : 0;
}

#ifdef KPRINTF_ENABLED
inline void boot_info() {
    int boot = sceKernelBootFrom();
    int key = sceKernelInitKeyConfig();
    switch(boot) {
        case PSP_BOOT_MS:
            kprintf("Booting from Memory Stick\n");
            break;
        case PSP_BOOT_DISC:
            kprintf("Booting from UMD\n");
            break;
        case PSP_BOOT_FLASH:
            kprintf("Booting from Flash\n");
            break;
        default:
            kprintf("Booting from: %i\n", boot);
    }
    switch(key) {
        case PSP_INIT_KEYCONFIG_GAME:
            kprintf("Init mode: Game\n");
            break;
        case PSP_INIT_KEYCONFIG_VSH:
            kprintf("Init mode: VSH\n");
            break;
        case PSP_INIT_KEYCONFIG_POPS:
            kprintf("Init mode: POPS\n");
            break;
        default:
            kprintf("Init mode: %i\n", key);
        }
}
#endif

static inline void read_settings(const char *argp) {
    create_path(ini_path, argp, "prxshot.ini");
    debug_log_enabled = ini_getbool("General", "DebugLog", 0, ini_path);
    led_feedback = ini_getbool("General", "LedFeedback", 1, ini_path);
    {
        char fmt_buf[16];
        fmt_buf[0] = 0;
        ini_gets("General", "ScreenshotFormat", "BMP", fmt_buf, sizeof(fmt_buf), ini_path);
        screenshot_format_png = (fmt_buf[0] == 'P' || fmt_buf[0] == 'p') &&
            (fmt_buf[1] == 'N' || fmt_buf[1] == 'n') &&
            (fmt_buf[2] == 'G' || fmt_buf[2] == 'g') && fmt_buf[3] == 0;
    }
    key_button = ini_getlhex("General", "ScreenshotKey", PSP_CTRL_NOTE, ini_path);
    kprintf("Read ScreenshotKey: %08X\n", key_button);
    key_timeout = ini_getl("General", "KeyTimeout", 0, ini_path);
    kprintf("Read KeyTimeout: %08X\n", key_timeout);
    validate_picture_setting(ini_gets("General", "ScreenshotName", default_picture_format(), picture, sizeof(picture), ini_path));
    kprintf("Read ScreenshotName: %s\n", picture);
    force_ms0 = ini_getbool("General", "PSPGoUseMS0", 0, ini_path);
    clear_cache = ini_getbool("General", "XMBClearCache", 0, ini_path);
    kprintf("Read XMBClearCache: %i\n", clear_cache);
    if(force_ms0) {
        kprintf("PSPGoUseMS0 enabled, forcing ms0\n");
        //Make sure that the /PSP directory exists first
        sceIoMkdir("ms0:/PSP", 0777);
    }
}

static inline int refresh_directory(const char *dir) {
    if(sceKernelInitKeyConfig() == PSP_INIT_KEYCONFIG_VSH) {
        SceUID dfd = sceIoDopen(dir);
        if(dfd >= 0) {
            sceIoDclose(dfd);
        } else {
            kprintf("Recreating %s\n", dir);
            sceIoMkdir(dir, 0777);
            return 1;
        }
    }
    return 0;
}

unsigned int getMilliseconds() {
    SceKernelSysClock clock;
    sceKernelGetSystemTime(&clock);
    unsigned int time = clock.low / 1000;
    time += clock.hi * (0xFFFFFFFF / 1000);
    return time;
}

int isButtonPressed(int buttons, int mask) {
    if(key_timeout == 0) {
        return (buttons & mask) == mask ? 1 : 0;
    } else {
        if((buttons & mask) == mask) {
            if(last_msecs == 0) {
                last_msecs = getMilliseconds();
            } else {
                if(getMilliseconds() - last_msecs > key_timeout) {
                    last_msecs = 0;
                    return 1;
                }
            }
        } else {
            last_msecs = 0;
        }
    }
    return 0;
}

static SceUID pbp_thread_id = -1;
static unsigned int pending_log_errors;
#define PENDING_BMP_LOG 1
#define PENDING_PBP_LOG 2

static void pulse_led(int count) {
    int i;
    if (!led_feedback || count <= 0) return;
    for (i = 0; i < count; i++) {
        (void)sceSysconCtrlLED(SCE_LED_POWER, LED_OFF);
        sceKernelDelayThread(100000);
        (void)sceSysconCtrlLED(SCE_LED_POWER, LED_ON);
        if (i + 1 < count) sceKernelDelayThread(100000);
    }
}

static void retry_failed_logs(void) {
    if (pending_log_errors & PENDING_BMP_LOG) {
        const char *message = screenshot_format_png ?
            "Failed to remove incomplete PNG\n" : "Failed to remove incomplete BMP\n";
        if (klog_error(screenshot_basedir, message, (int)strlen(message)) == 0)
            pending_log_errors &= ~PENDING_BMP_LOG;
    }
    if (pending_log_errors & PENDING_PBP_LOG) {
        const char message[] = "Failed to remove incomplete PSCM.DAT\n";
        if (klog_error(screenshot_basedir, message, sizeof(message) - 1) == 0)
            pending_log_errors &= ~PENDING_PBP_LOG;
    }
}

static int check_pbp_thread(int *pbp_created) {
    SceKernelThreadInfo info;
    int ref;
    if (pbp_thread_id < 0) return 0;
    memset(&info, 0, sizeof(info));
    info.size = sizeof(info);
    ref = sceKernelReferThreadStatus(pbp_thread_id, &info);
    if (ref == (int)SCE_KERNEL_ERROR_UNKNOWN_THID) {
        pbp_thread_id = -1;
        *pbp_created = 0;
        return 0;
    }
    if (ref < 0 || info.status != PSP_THREAD_STOPPED)
        return 1;
    sceKernelDeleteThread(pbp_thread_id);
    pbp_thread_id = -1;
    if (info.exitStatus == -3) {
        pending_log_errors |= PENDING_PBP_LOG;
        pulse_led(3);
    }
    if (info.exitStatus < 0) *pbp_created = 0;
    return 0;
}

static int capture_once(SceSize args, void *argp, int *pbp_created) {
    if (build_gamedir(screenshot_basedir, argp)) {
        last_id = 0;
        *pbp_created = 0;
    }
    if (refresh_directory(screenshot_basedir)) {
        last_id = 0;
        *pbp_created = 0;
    }
    if (update_filename(screenshot_basedir, screenshot_filename) < 0) {
        pulse_led(3);
        return -1;
    }
    int shot_result = take_shot(screenshot_filename);
    if (shot_result != 0) {
        if (shot_result == -2) {
            const char *message = screenshot_format_png ?
                "Failed to remove incomplete PNG\n" : "Failed to remove incomplete BMP\n";
            if (klog_error(screenshot_basedir, message, (int)strlen(message)) < 0) {
                pending_log_errors |= PENDING_BMP_LOG;
                pulse_led(3);
                return -2;
            }
        }
        kprintf("Screenshot fail\n");
        pulse_led(3);
        return 0;
    }
    kprintf("Screenshot OK\n");
    pulse_led(1);
    if (check_pbp_thread(pbp_created)) return 0;
    if (!*pbp_created) {
        SceUID thid = sceKernelCreateThread("pbp_thread", pbp_thread_start, 0x20, 4096, 0, 0);
        if (thid >= 0) {
            if (sceKernelStartThread(thid, args, argp) >= 0) { pbp_thread_id = thid; *pbp_created = 1; }
            else sceKernelDeleteThread(thid);
        }
    } else {
        update_xmb_cache();
    }
    return 0;
}

int thread_start(SceSize args, void *argp) {
    // read config file
    kprintf("PRXshot main thread started\n");
#ifdef KPRINTF_ENABLED
    boot_info();
#endif
    // get custom settings from prxshot.ini
    read_settings(argp);
    // clear buffer
    memset(eboot_path, 0, sizeof(eboot_path));
    if(sceKernelInitKeyConfig() != PSP_INIT_KEYCONFIG_VSH) {
        if(sceKernelBootFrom() != PSP_BOOT_DISC) {
            kprintf("Booting from Memory Stick/Internal Storage\n");
            previous = sctrlHENSetStartModuleHandler(module_start_handler);
        }else {
            umd_need_gameid = 1;
        }
    }
    // current screenshot number
	int picture_id = 0;
	// flag for checking if the pbp needs to be created
	int pbp_created = 0;
    unsigned int log_retry_ticks = 0;
	kprintf("Entering screenshot loop\n");
	while(picture_id >= 0) {
        check_pbp_thread(&pbp_created);
        if (pending_log_errors && ++log_retry_ticks >= 50) {
            retry_failed_logs();
            log_retry_ticks = 0;
        }
		SceCtrlData pad;
		sceCtrlPeekBufferPositive(&pad, 1);
		if(pad.Buttons) {
		    if(umd_need_gameid) {
		        if(get_umd_gameid(gameid)) {
		            *eboot_path = '\0';
		            umd_need_gameid = 0;
		            directory_ready = 0;
		            // get a custom key press for this specific game
		            key_button = ini_getlhex("CustomKeys", gameid, key_button, ini_path);
		            key_timeout = ini_getl("CustomTimeout", gameid, key_timeout, ini_path);
		            kprintf("Got custom key button for %s: %08X\n", gameid, key_button);
		            kprintf("Got custom key timeout for %s: %u\n", gameid, key_timeout);
		        }
		    } else if(eboot_found) {
		        if(read_gameid(eboot_path, gameid, sizeof(gameid))) {
		            key_button = ini_getlhex("CustomKeys", gameid, key_button, ini_path);
		            key_timeout = ini_getl("CustomTimeout", gameid, key_timeout, ini_path);
		            kprintf("Got custom key button for %s: %08X\n", gameid, key_button);
		            kprintf("Got custom key timeout for %s: %u\n", gameid, key_timeout);
		        }
		        //FIXME: there isn't a way to migrate from the old generated
		        //gameid for game eboots so we tell that we haven't found it
		        *gameid = '\0';
		        eboot_found = 0;
		    }
		    // check if the button combination is correct
            //if((pad.Buttons & key_button) == key_button) {
		    if(isButtonPressed(pad.Buttons, key_button)) {
				picture_id = capture_once(args, argp, &pbp_created);
                if (picture_id == -2) picture_id = 0;
			}
		}
		sceKernelDelayThread(100000); //1.000.000 = 1 seg
	}
	return 0;
}

int module_start(SceSize argc, void *argp) {
    kprintf(">>>>>>>>>>>>>>>>>\nPRXshot started\n");
	SceUID thid = sceKernelCreateThread("prxshot", thread_start, 0x10, 4096, 0, 0);
	if(thid >= 0)
		sceKernelStartThread(thid, argc, argp);
	return 0;
}

int module_stop(SceSize argc, void *argp) {
	return 0;
}
