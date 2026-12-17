/* m32/overrides/g26/t_45a550.c -- Save 4:3-equivalent mode width when --aspect 16:9 is active so config stays compatible with default 4:3 launches. */
#include <string.h>

extern int tfe_hal_aspect_is_wide(void);

typedef struct VideoHost {
    unsigned char pad[0xf0];
    int detailIndex;
    int detailCount;
} VideoHost;

typedef struct PadCalib {
    unsigned char bytes[0x48];
} PadCalib;

extern int g_00546ae0;
extern const char g_00546a48[];
extern VideoHost *g_005ea754;
extern int g_004b5c68;
extern int g_004b5c6c;
extern int g_004c63ac;
extern PadCalib g_00a6a320;
extern PadCalib g_00a6a6a0;

extern const char g_004b5ff8[];
extern const char g_004b6010[];
extern const char g_004b6018[];
extern const char g_004b6020[];
extern const char g_004b6028[];
extern const char g_004b6030[];
extern const char g_004b6038[];
extern const char g_004b6088[];
extern const char g_004b6090[];
extern const char g_004b60a0[];
extern const char g_004b60b0[];
extern const char g_004b60d0[];

extern void __fastcall fn_46f4d0(const char *section);
extern void __fastcall fn_46f5b0(const char *group);
extern void __fastcall fn_46f6b0(void);
extern void __fastcall fn_46f780(const char *key, const void *value, int size, int type);
extern void __fastcall fn_46f560(void);
extern int __cdecl fn_49c8f0(char *buf, const char *fmt, int width, int height);
extern unsigned short __fastcall fn_459f70(void);
extern unsigned short __fastcall fn_45a1b0(void);
extern unsigned short __fastcall fn_45a230(void);
extern const char *__fastcall fn_459aa0(int count, int index);

void __fastcall t_45a550(void)
{
    char text[128];
    unsigned char level;
    int save_w;

    if (g_00546ae0 == 0) {
        return;
    }

    fn_46f4d0(g_00546a48);
    fn_46f5b0(g_004b5ff8);

    save_w = (tfe_hal_aspect_is_wide() && g_004b5c6c > 0)
        ? ((g_004b5c6c * 4 + 1) / 3)
        : g_004b5c68;
    fn_49c8f0(text, g_004b60d0, save_w, g_004b5c6c);
    fn_46f780(g_004b6010, text, (int)strlen(text), 1);

    level = (unsigned char)fn_459f70();
    fn_46f780(g_004b6018, &level, 1, 2);

    strcpy(text, fn_459aa0(g_005ea754->detailCount, g_005ea754->detailIndex));
    fn_46f780(g_004b6020, text, (int)strlen(text), 1);

    fn_46f6b0();
    fn_46f5b0(g_004b6028);

    level = (unsigned char)fn_45a230();
    fn_46f780(g_004b6030, &level, 1, 2);

    level = (unsigned char)fn_45a1b0();
    fn_46f780(g_004b6038, &level, 1, 2);

    fn_46f6b0();
    fn_46f5b0(g_004b6088);

    fn_46f780(g_004b6090, &g_004c63ac, 4, 2);
    fn_46f780(g_004b60a0, &g_00a6a320, 0x48, 2);
    fn_46f780(g_004b60b0, &g_00a6a6a0, 0x48, 2);

    fn_46f6b0();
    fn_46f560();
}
