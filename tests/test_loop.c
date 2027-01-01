#include <stdio.h>
#include <string.h>
typedef unsigned int SceSize;
typedef int SceUID;
typedef struct { int size, status, exitStatus; } SceKernelThreadInfo;
#define PSP_THREAD_STOPPED 16
#define SCE_LED_POWER 1
#define LED_ON 1
#define LED_OFF 0
#define SCE_KERNEL_ERROR_UNKNOWN_THID ((int)0x80020198)
static int led_calls, led_last, led_off_count, led_on_count, led_error, delay_calls, led_feedback = 1, screenshot_format_png = 0;
static int sceSysconCtrlLED(int led, int state) {
    if (led != SCE_LED_POWER) return -1;
    led_calls++; led_last = state;
    if (state == LED_OFF) led_off_count++;
    else if (state == LED_ON) led_on_count++;
    return led_error ? -1 : 0;
}
static int sceKernelDelayThread(unsigned int usec) { (void)usec; delay_calls++; return 0; }
static char screenshot_basedir[32] = "dir", screenshot_filename[64];
static char eboot_path[128];
static int last_id, generated, shot_calls, thread_calls, cache_calls;
static int filename_error, shot_error, create_error, start_error;
static int log_calls, log_error, bmp_logged, pbp_logged;
static char last_log[128];
static int klog_error(const char *path, const void *data, int size) { (void)path; log_calls++; if (log_error) return -1; memcpy(last_log, data, size); last_log[size] = 0; if (strstr(last_log, "BMP")) bmp_logged++; if (strstr(last_log, "PSCM.DAT")) pbp_logged++; return 0; }
static int thread_status = PSP_THREAD_STOPPED, thread_exit, refer_error;
static int build_gamedir(char *dir, const char *arg) { (void)dir; (void)arg; return 0; }
static int refresh_directory(const char *dir) { (void)dir; return 0; }
static int update_filename(const char *dir, char *name) { (void)dir; if (filename_error) return -1; sprintf(name, "shot%d", generated++); return generated; }
static int take_shot(const char *name) { if (strcmp(name, "stale") == 0) return -99; shot_calls++; return shot_error ? (shot_error == -2 ? -2 : -1) : 0; }
static int pbp_result;
static int write_pbp(const char *path, const char *eboot, void *arg) { (void)path; (void)eboot; (void)arg; return pbp_result; }
static void update_xmb_cache(void) { cache_calls++; }
#define kprintf(...) ((void)0)
#include "build/pbp_thread.inc"
static SceUID sceKernelCreateThread(const char *name, int (*entry)(SceSize, void *), int priority, int stack, int flags, void *opt) { (void)name; (void)entry; (void)priority; (void)stack; (void)flags; (void)opt; thread_calls++; return create_error ? -1 : 1; }
static int sceKernelStartThread(int id, SceSize size, void *arg) { (void)id; (void)size; (void)arg; return start_error ? -1 : 0; }
static int sceKernelDeleteThread(int id) { (void)id; return 0; }
static int sceKernelReferThreadStatus(int id, SceKernelThreadInfo *info) { (void)id; if (refer_error == 2) return SCE_KERNEL_ERROR_UNKNOWN_THID; if (refer_error) return -1; info->status = thread_status; info->exitStatus = thread_exit; return 0; }
#include "build/capture_loop.inc"
int main(void) {
    int ok = 1, created = 0;
    strcpy(screenshot_filename, "stale"); filename_error = 1;
    ok &= capture_once(0, NULL, &created) < 0 && shot_calls == 0 && thread_calls == 0;
    filename_error = 0; shot_error = 1;
    ok &= capture_once(0, NULL, &created) == 0 && shot_calls == 1 && thread_calls == 0 && created == 0;
    shot_error = 0; create_error = 1;
    ok &= capture_once(0, NULL, &created) == 0 && thread_calls == 1 && created == 0;
    create_error = 0; start_error = 1;
    ok &= capture_once(0, NULL, &created) == 0 && thread_calls == 2 && created == 0;
    start_error = 0;
    ok &= capture_once(0, NULL, &created) == 0 && thread_calls == 3 && created == 1;
    ok &= capture_once(0, NULL, &created) == 0 && thread_calls == 3 && cache_calls == 1;
    created = 0; thread_status = 1;
    ok &= capture_once(0, NULL, &created) == 0 && thread_calls == 4 && created == 1;
    ok &= capture_once(0, NULL, &created) == 0 && thread_calls == 4;
    thread_status = PSP_THREAD_STOPPED; thread_exit = -1;
    refer_error = 1;
    ok &= capture_once(0, NULL, &created) == 0 && thread_calls == 4 && created == 1;
    ok &= capture_once(0, NULL, &created) == 0 && thread_calls == 4 && created == 1;
    refer_error = 0;
    ok &= capture_once(0, NULL, &created) == 0 && thread_calls == 5 && created == 1;
    pbp_result = -2;
    ok &= pbp_thread_start(0, NULL) == -2 && cache_calls == 1;
    ok &= log_calls == 1;
    pbp_result = 0;
    ok &= pbp_thread_start(0, NULL) == 0 && cache_calls == 2;
    shot_error = -2;
    ok &= capture_once(0, NULL, &created) == 0 && log_calls == 2;
    log_error = 1;
    ok &= capture_once(0, NULL, &created) == -2 && log_calls == 3;
    pbp_result = -2;
    ok &= pbp_thread_start(0, NULL) == -3 && log_calls == 4;
    thread_exit = -3;
    ok &= check_pbp_thread(&created) == 0 && created == 0 &&
        pending_log_errors == (PENDING_BMP_LOG | PENDING_PBP_LOG);
    retry_failed_logs();
    ok &= pending_log_errors == (PENDING_BMP_LOG | PENDING_PBP_LOG);
    log_error = 0;
    bmp_logged = pbp_logged = 0;
    retry_failed_logs();
    ok &= pending_log_errors == 0 && bmp_logged == 1 && pbp_logged == 1 &&
        strcmp(last_log, "Failed to remove incomplete PSCM.DAT\n") == 0;
    retry_failed_logs();
    ok &= bmp_logged == 1 && pbp_logged == 1;
    /* V060-01/02/03: LED feedback */
    thread_exit = 0; pbp_thread_id = -1;
    led_calls = led_off_count = led_on_count = delay_calls = 0; led_feedback = 1; shot_error = 0; log_error = 0; led_error = 0;
    ok &= capture_once(0, NULL, &created) == 0 && led_off_count == 1 && led_on_count == 1 && led_last == LED_ON;
    led_calls = led_off_count = led_on_count = 0; shot_error = 1;
    ok &= capture_once(0, NULL, &created) == 0 && led_off_count == 3 && led_on_count == 3 && led_last == LED_ON;
    led_calls = led_off_count = led_on_count = 0; shot_error = -2; log_error = 1;
    ok &= capture_once(0, NULL, &created) == -2 && led_off_count == 3 && led_on_count == 3 && led_last == LED_ON;
    led_calls = led_off_count = led_on_count = 0; led_feedback = 0; shot_error = 0; log_error = 0;
    ok &= capture_once(0, NULL, &created) == 0 && led_calls == 0;
    led_feedback = 1; led_error = 1; led_calls = led_off_count = led_on_count = 0;
    ok &= capture_once(0, NULL, &created) == 0 && led_off_count == 1 && led_on_count == 1;
    led_error = 0; pbp_thread_id = 5; thread_exit = -3; led_calls = led_off_count = led_on_count = 0;
    ok &= check_pbp_thread(&created) == 0 && led_off_count == 3 && led_on_count == 3 && led_last == LED_ON;
    /* V060-07/08: UNKNOWN_THID recovery vs other error */
    pbp_thread_id = 7; created = 1; refer_error = 2;
    ok &= check_pbp_thread(&created) == 0 && pbp_thread_id == -1 && created == 0;
    pbp_thread_id = 7; created = 1; refer_error = 1;
    ok &= check_pbp_thread(&created) == 1 && pbp_thread_id == 7 && created == 1;
    refer_error = 0; pbp_thread_id = -1;
    screenshot_format_png = 1; shot_error = -2; log_error = 0; last_log[0] = 0;
    ok &= capture_once(0, NULL, &created) == 0 && strcmp(last_log, "Failed to remove incomplete PNG\n") == 0;
    screenshot_format_png = 0;
    if (!ok) { fputs("capture loop test failed\n", stderr); return 1; }
    puts("capture loop: 28 scenarios passed"); return 0;
}
