/* m32 override: replace hardcoded PE .text literal 0x471410 with relocated &t_471410 */
#include <string.h>

extern char *g_00a81dbc;
extern char g_00a86020[];
extern void *g_00a86160;
extern unsigned char g_00a8616c[];
extern int g_00a866c8;

extern const char g_004b9810[];
extern const char g_004b9820[];
extern const char g_004b9838[];
extern const char g_004b984c[];
extern const char g_004b9888[];
extern const char g_004b988c[];
extern const char g_004b9894[];

extern void __fastcall fn_462570(void);
extern void __fastcall fn_46b280(void);
extern int __fastcall fn_4713e0(unsigned int uType, const char *caption, const char *text);
extern void __fastcall fn_471750(void);
extern void * __fastcall fn_471760(void);
extern void * __fastcall fn_4730f0(void);
extern void __fastcall fn_473130(void *p, void *src);
extern int __fastcall fn_475900(int param1, int id);

int __fastcall t_471410(const char *a, int b, int c)
{
    char bufErr[0x100];
    char bufMsg[0x100];
    char bufRender[0x300];
    char bufInput[0x800];
    char bufRenderBackup[0x300];
    char bufDebug[0x800];

    int ebx = 0;

    strcpy(bufMsg, g_00a86020);
    strcat(bufMsg, g_004b9894);

    strcpy(bufErr, g_00a86020);
    strcat(bufErr, g_004b988c);

    strcpy(bufInput, a);

    if (g_00a81dbc != 0) {
        void *p = fn_471760();
        fn_475900((int)p, (int)(void *)&t_471410);
        strcat(bufInput, g_004b9888);
        strcat(bufInput, g_00a81dbc);
    }

    fn_462570();

    if (g_00a86160 != 0 && ((int *)g_00a86160)[7] == 8) {
        void *x = fn_4730f0();
        memcpy(bufRenderBackup, g_00a8616c, 0x300);
        memcpy(bufRender, g_00a8616c, 0x300);
        memcpy(bufRender, x, 0x1e);
        memcpy(bufRender + 0x2e2, (char *)x + 0x2e2, 0x1e);
        fn_473130((void *)&g_00a86160, bufRender);
    }

    fn_46b280();

    if (b == 0) {
        strcat(bufInput, g_004b984c);
        fn_4713e0((unsigned int)bufInput, bufMsg, (const char *)0x2000);
    } else if (g_00a866c8 != 0) {
        strcpy(bufDebug, bufInput);
        strcat(bufDebug, g_004b9838);
        do {
            const char *caption = c ? g_004b9820 : bufErr;
            ebx = fn_4713e0((unsigned int)bufDebug, caption, (const char *)0x2032);
            if (ebx == 4) {
                fn_471750();
            }
        } while (ebx == 4);
    } else {
        const char *caption = c ? g_004b9810 : bufErr;
        fn_4713e0((unsigned int)bufInput, caption, (const char *)0x2030);
    }

    if (g_00a86160 != 0 && ((int *)g_00a86160)[7] == 8) {
        fn_473130((void *)&g_00a86160, bufRenderBackup);
    }

    if (b != 0 && ebx == 5) {
        return 1;
    }
    return 0;
}
