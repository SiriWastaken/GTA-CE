#ifndef STORAGE_H
#define STORAGE_H

#include <stdbool.h>
#include <stdint.h>

#define CHUNK_BYTES 256

/* Finds the four map AppVars. False if one is missing or has the wrong format.
 * The pointers it keeps go stale if the OS moves variables, so call it again
 * after anything that archives, creates or deletes one. */
bool storage_open(void);

/* Copies one chunk out of the archive. */
void storage_read_chunk(uint8_t cx, uint8_t cy, uint8_t *dst);

#endif
