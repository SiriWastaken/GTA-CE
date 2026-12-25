#include "storage.h"

#include <string.h>
#include <ti/vars.h>

#define DISTRICTS 4
#define DISTRICT_CHUNKS 8 /* per side */
#define HEADER_BYTES 6    /* written by tools/make_city.py */
#define FORMAT_VERSION 1

static const uint8_t *districts[DISTRICTS];

bool storage_open(void)
{
    char name[] = "GTAMAP0";
    uint8_t header[HEADER_BYTES] = { 'G', 'T', 'M', 'P', FORMAT_VERSION, 0 };

    for (uint8_t i = 0; i < DISTRICTS; i++) {
        name[6] = '0' + i;
        header[5] = i;
        const var_t *var = os_GetAppVarData(name, NULL);
        if (!var || var->size != HEADER_BYTES + DISTRICT_CHUNKS * DISTRICT_CHUNKS * CHUNK_BYTES ||
            memcmp(var->data, header, HEADER_BYTES) != 0) {
            return false;
        }
        districts[i] = var->data + HEADER_BYTES;
    }
    return true;
}

void storage_read_chunk(uint8_t cx, uint8_t cy, uint8_t *dst)
{
    const uint8_t *district = districts[cy / DISTRICT_CHUNKS * 2 + cx / DISTRICT_CHUNKS];
    uint8_t chunk = cy % DISTRICT_CHUNKS * DISTRICT_CHUNKS + cx % DISTRICT_CHUNKS;

    memcpy(dst, district + chunk * CHUNK_BYTES, CHUNK_BYTES);
}
