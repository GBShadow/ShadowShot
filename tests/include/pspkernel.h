#ifndef TEST_PSPKERNEL_H
#define TEST_PSPKERNEL_H
#define PSP_O_WRONLY 1
#define PSP_O_CREAT 2
#define PSP_O_TRUNC 4
int sceIoOpen(const char *path, int flags, int mode);
int sceIoWrite(int fd, const void *data, int size);
int sceIoClose(int fd);
#endif
