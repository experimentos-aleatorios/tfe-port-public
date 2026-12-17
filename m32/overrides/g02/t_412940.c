/* m32 override: replace hardcoded PE .data literal 0x4B29D0 with relocated g_004b29d0[] */
extern unsigned char g_004b29d0[];
extern void __fastcall fn_412c30(int idx, int x, int y, int step, int abr, unsigned short clut);
extern void __fastcall fn_412a60(int idx, int x, int y, int step, int abr, unsigned short clut);

void __fastcall t_412940(void *this_, int a2, int a3, int a4, unsigned short a5)
{
    unsigned char flags;
    int i;

    flags = g_004b29d0[(unsigned int)this_];
    i = 0;
    do {
        if (flags & 1) {
            if (i < 3) {
                fn_412c30(i, a2, a3, a4, 1, a5);
            } else {
                fn_412a60(i, a2, a3, a4, 1, a5);
            }
        }
        flags >>= 1;
        i++;
    } while (i < 7);
}
