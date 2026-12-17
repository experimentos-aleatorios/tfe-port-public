/* m32/overrides/g28/t_464460.c -- Match current display mode by 4:3-equivalent width so F1/F2 resolution cycling works in --aspect 16:9. */
extern int tfe_hal_aspect_is_wide(void);

extern void *g_005ea754;
extern int g_004b5c78;
extern int g_004b5c7c;

int __fastcall t_464460(void)
{
    char *c;
    int count;
    int i;
    int key;

    c = (char *)g_005ea754;
    i = 0;
    count = *(int *)(c + 0xE8);
    if (count <= 0) {
        return 0;
    }
    key = (tfe_hal_aspect_is_wide() && g_004b5c7c > 0)
        ? ((g_004b5c7c * 4 + 1) / 3)
        : g_004b5c78;
    c += 0x28;
    while (1) {
        if (*(int *)c == key) {
            return i;
        }
        i++;
        c += 0x0C;
        if (i >= count) {
            break;
        }
    }
    return 0;
}
