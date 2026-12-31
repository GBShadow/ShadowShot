#ifndef TEST_PSPIOFILEMGR_H
#define TEST_PSPIOFILEMGR_H
typedef int SceUID;
typedef unsigned int SceSize;
#define PSP_O_RDONLY 1
#define PSP_O_WRONLY 2
#define PSP_O_RDWR 3
#define PSP_O_CREAT 4
#define PSP_O_EXCL 8
#define PSP_O_APPEND 32
#define PSP_SEEK_SET 0
#define PSP_SEEK_CUR 1
#define PSP_SEEK_END 2
int sceIoOpen(const char *, int, int);
int sceIoRead(int, void *, int);
int sceIoWrite(int, const void *, int);
int sceIoClose(int);
int sceIoRemove(const char *);
int sceIoLseek32(int, int, int);
#endif
