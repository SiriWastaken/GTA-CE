/* Lets a test look into the fake AppVars. */
#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define FILES 4

typedef struct { char name[9]; size_t size; uint8_t data[64]; } fake_file_t;

extern fake_file_t files[FILES];
extern bool files_full;
fake_file_t *file_find(const char *name);
