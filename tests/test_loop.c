#include <stdio.h>
#include <string.h>
typedef unsigned int SceSize;
typedef int SceUID;
typedef struct { int size, status, exitStatus; } SceKernelThreadInfo;
#define PSP_THREAD_STOPPED 16
static char screenshot_basedir[32] = "dir", screenshot_filename[64];
static char eboot_path[128];
static int last_id, generated, shot_calls, thread_calls, cache_calls;
static int filename_error, shot_error, create_error, start_error;
static int log_calls;
#define LOGFILE "log"
static int kwrite(const char *path, const void *data, int size) { (void)path; (void)data; log_calls++; return size; }
static int thread_status = PSP_THREAD_STOPPED, thread_exit;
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
static int sceKernelReferThreadStatus(int id, SceKernelThreadInfo *info) { (void)id; info->status = thread_status; info->exitStatus = thread_exit; return 0; }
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
    ok &= capture_once(0, NULL, &created) == 0 && thread_calls == 5 && created == 1;
    pbp_result = -2;
    ok &= pbp_thread_start(0, NULL) == -2 && cache_calls == 1;
    ok &= log_calls == 1;
    pbp_result = 0;
    ok &= pbp_thread_start(0, NULL) == 0 && cache_calls == 2;
    shot_error = -2;
    ok &= capture_once(0, NULL, &created) == 0 && log_calls == 2;
    if (!ok) { fputs("capture loop test failed\n", stderr); return 1; }
    puts("capture loop: 11 scenarios passed"); return 0;
}
