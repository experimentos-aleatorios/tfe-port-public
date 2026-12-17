/*
 * m32/overrides/g26/t_459ec0.c -- 1-line m32 port override of upstream src/g26/t_459ec0.c
 *
 * Adds explicit __fastcall (MSVC /Gr default) and return forwarding on fn_464210.
 */

typedef struct Fn464210Obj {
    char opaque;
} Fn464210Obj;

extern Fn464210Obj g_005ea388;

extern void *__fastcall fn_464210(Fn464210Obj *self, void *second, void *third);

void *__fastcall t_459ec0(void *third, void *second)
{
    return fn_464210(&g_005ea388, second, third);
}
