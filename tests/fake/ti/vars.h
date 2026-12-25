/* AppVars for host tests, read from the files make_city.py writes. */
#include <stdint.h>

typedef struct { uint16_t size; uint8_t data[]; } var_t;

var_t *os_GetAppVarData(const char *name, int *archived);
