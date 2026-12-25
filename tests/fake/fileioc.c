#include <assert.h>
#include <string.h>

#include "fileioc.h"
#include "files.h"

fake_file_t files[FILES];
bool files_full;

fake_file_t *file_find(const char *name)
{
    for (int i = 0; i < FILES; i++) {
        if (files[i].name[0] && !strcmp(files[i].name, name)) {
            return &files[i];
        }
    }
    return NULL;
}

uint8_t ti_Open(const char *name, const char *mode)
{
    fake_file_t *f = file_find(name);

    assert(strlen(name) <= 8);
    if (mode[0] == 'w') {
        if (files_full) {
            return 0;
        }
        for (int i = 0; !f && i < FILES; i++) {
            if (!files[i].name[0]) {
                f = &files[i];
            }
        }
        assert(f);
        strcpy(f->name, name);
        f->size = 0;
    }
    return f ? f - files + 1 : 0;
}

int ti_Close(uint8_t handle) { return handle; }

size_t ti_Read(void *data, size_t size, size_t count, uint8_t handle)
{
    const fake_file_t *f = &files[handle - 1];
    if (size * count > f->size) {
        return 0;
    }
    memcpy(data, f->data, size * count);
    return count;
}

size_t ti_Write(const void *data, size_t size, size_t count, uint8_t handle)
{
    fake_file_t *f = &files[handle - 1];
    assert(size * count <= sizeof f->data);
    memcpy(f->data, data, size * count);
    f->size = size * count;
    return count;
}

int ti_Delete(const char *name)
{
    fake_file_t *f = file_find(name);
    if (f) {
        f->name[0] = 0;
    }
    return f != NULL;
}

uint8_t ti_Rename(const char *old_name, const char *new_name)
{
    if (file_find(new_name)) {
        return 1;
    }
    fake_file_t *f = file_find(old_name);
    if (!f) {
        return 2;
    }
    strcpy(f->name, new_name);
    return 0;
}

bool ti_ArchiveHasRoom(unsigned bytes) { (void)bytes; return true; }
int ti_SetArchiveStatus(bool archive, uint8_t handle) { (void)archive; return handle; }
