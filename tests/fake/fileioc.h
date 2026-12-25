/* AppVars in memory for host tests, see fileioc.c. */
#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

uint8_t ti_Open(const char *name, const char *mode);
int ti_Close(uint8_t handle);
size_t ti_Read(void *data, size_t size, size_t count, uint8_t handle);
size_t ti_Write(const void *data, size_t size, size_t count, uint8_t handle);
int ti_Delete(const char *name);
uint8_t ti_Rename(const char *old_name, const char *new_name);
bool ti_ArchiveHasRoom(unsigned bytes);
int ti_SetArchiveStatus(bool archive, uint8_t handle);
