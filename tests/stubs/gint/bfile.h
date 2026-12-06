/* NUR fuer den Syntax-Test am PC. */
#pragma once
#include <stdint.h>
#define BFile_File 1
#define BFile_ReadOnly 0x01
#define BFile_WriteOnly 0x02
int BFile_Remove(uint16_t const *path);
int BFile_Create(uint16_t const *path, int type, int *size);
int BFile_Open(uint16_t const *path, int mode);
int BFile_Close(int fd);
int BFile_Size(int fd);
int BFile_Write(int fd, void const *data, int even_size);
int BFile_Read(int handle, void *data, int size, int whence);
