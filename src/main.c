#include <graphx.h>
#include <keypadc.h>

int main(void)
{
    gfx_Begin();
    do {
        kb_Scan();
    } while (!kb_IsDown(kb_KeyClear));
    gfx_End();
    return 0;
}
