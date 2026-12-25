#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <ti/vars.h>

const char *hidden_var = ""; /* name of a file to report as missing */

var_t *os_GetAppVarData(const char *name, int *archived)
{
    char path[64];
    static var_t *vars[4];
    int n = name[6] - '0';

    (void)archived;
    if (name[6] == hidden_var[0]) {
        return NULL;
    }
    if (!vars[n]) {
        snprintf(path, sizeof path, "obj/city/%s.bin", name);
        FILE *f = fopen(path, "rb");
        assert(f);
        vars[n] = malloc(sizeof(var_t) + 20000);
        vars[n]->size = fread(vars[n]->data, 1, 20000, f);
        fclose(f);
    }
    return vars[n];
}
