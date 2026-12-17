/* m32/overrides/g18/t_436000.c — Replace conflicting inner-scope extern fn_458300(void) with function-pointer cast (fn_458300 is a 1-byte ret stub). */
/* PORT NOTES:
 * Target: PC.EXE VA 0x00436000..0x0043652f (1328 B span, TU 18, GAME).
 * Semantics: Main frame/tick loop. Initializes frame state, swaps the two
 * panel buffers, runs the per-frame update/render sequence while fn_448af0
 * returns nonzero, then tears down and restores the saved frame value.
 * Compiler: MSVC 5.0 SP3 CL 11.00.7022 (/nologo /Gr /O2 /c) under wibo 1.2.0.
 * BREAKTHROUGH: `while (fn_448af0())` is rotated by C2 into the initial guard,
 * a preheader that parks the four loop constants in ebp/edi/ebx/esi, and a
 * bottom test whose back-edge lands on fn_435950, exactly as in the target.
 */

typedef struct PanelA {
    unsigned char pad0[0x16];
    unsigned char f16;
    unsigned char f17;
    unsigned char f18;
    unsigned char pad19[0x43];
} PanelA;

typedef struct Ent409070 {
    unsigned char pad000[0x250];
    unsigned int  active;
    unsigned char pad254[0x268 - 0x254];
    int           result;
    unsigned char pad26c[0x294 - 0x26c];
    unsigned int  flags;
    unsigned int  state;
    unsigned char pad29c[0x2c0 - 0x29c];
    short         counter;
    unsigned char pad2c2[0x2f2 - 0x2c2];
    unsigned char mode;
    unsigned char pad2f3[0x302 - 0x2f3];
    unsigned char prev302;
    unsigned char src303;
    unsigned char pad304[0x305 - 0x304];
    unsigned char cur305;
    unsigned char src306;
    unsigned char pad307[0x308 - 0x307];
    unsigned char src308;
    unsigned char cur309;
    unsigned char cur30a;
    unsigned char src30b;
} Ent409070;

typedef struct Entity {
    unsigned char pad0[0x28];
    int           f28;
    unsigned char pad2c[0x1d4];
    int           f200;
    unsigned char pad204[0x4];
    int           f208;
    unsigned char pad20c[0xc];
    short         f218;
    short         f21a;
    short         f21c;
    unsigned char pad21e[0x2a];
    unsigned int  flags;
    unsigned char mode24c;
    unsigned char pad24d[0xa5];
    unsigned char mode2f2;
    unsigned char pad2f3[0x1];
    unsigned int  f294;
    unsigned char pad298[0x20];
    short         f2b8;
    unsigned char pad2ba[0x4a];
    unsigned char f304;
    unsigned char pad305[0xa];
    unsigned char f30f;
} Entity;

typedef struct Object {
    unsigned char pad0[0x50];
    void *fallbackModel;
    unsigned char pad54[0x1a4];
    void *model1f8;
    void *model1fc;
    unsigned char pad200[0x48];
    unsigned int flags248;
    unsigned char pad24c[0xb4];
    unsigned char key0;
    unsigned char key1;
} Object;

typedef struct Obj454BF0 { unsigned char pad[1]; } Obj454BF0;
typedef struct Obj44b240 { unsigned char pad[1]; } Obj44b240;
typedef struct Obj40b380 { unsigned char pad[1]; } Obj40b380;

extern unsigned int *g_004b5c58;
extern int g_004c6540;
extern Entity *g_004c6560;
extern int g_00a2c16c;
extern int g_00a2fa9c;
extern int g_00a3719c;
extern int g_00a371a0;
extern int g_00a371a4;
extern unsigned int g_00a371c0;
extern short g_00a371da;
extern unsigned short g_00a371e0;
extern PanelA g_00a380c0;
extern PanelA g_00a4a058;
extern short g_00a5c660;
extern unsigned char g_00a5c7b4;
extern int g_00a68ff8;
extern unsigned char *g_00a69280;

extern void __fastcall fn_409070(Ent409070 *self);
extern void __fastcall fn_40ada0(void *self);
extern void __fastcall fn_40b380(Obj40b380 *self);
extern int  __fastcall fn_4104b0(void *self, int arg);
extern void __fastcall fn_410940(void *self, int arg);
extern void __fastcall fn_413ab0(void *self);
extern void __fastcall fn_413bf0(void *self);
extern void __fastcall fn_413d10(void *self);
extern void __fastcall fn_4141f0(void *self);
extern void __fastcall fn_418330(void);
extern void __fastcall fn_418c10(void);
extern void __fastcall fn_418d30(void);
extern void __fastcall fn_41a740(void);
extern void __fastcall fn_41df30(void *self);
extern void __fastcall fn_41ee40(void);
extern void __fastcall fn_422c00(void);
extern void __fastcall fn_42b5e0(void);
extern void __fastcall fn_42bad0(void *self);
extern void __fastcall fn_42cdf0(void);
extern void __fastcall fn_42d030(void);
extern void __fastcall fn_42ef70(void);
extern void __fastcall fn_4319c0(Object *self);
extern int  __fastcall fn_432ad0(Entity *self);
extern void __fastcall fn_432c80(Entity *self);
extern int  __fastcall fn_435950(void);
extern void __fastcall fn_435a90(void *self);
extern void __fastcall fn_435de0(void);
extern void __fastcall fn_438670(void);
extern int  __cdecl     fn_43af00(void);
extern void __fastcall fn_43af40(void);
extern void __fastcall fn_43af90(void);
extern void __fastcall fn_43afb0(void);
extern void __fastcall fn_43afd0(void);
extern void __fastcall fn_43aff0(void);
extern void __fastcall fn_4413c0(void);
extern int  __fastcall fn_4441c0(void *self, int arg);
extern void __fastcall fn_445150(void);
extern void __fastcall fn_445cd0(void);
extern void __fastcall fn_445d30(void);
extern void __fastcall fn_445db0(unsigned char *base);
extern void __fastcall fn_447870(void);
extern int  __fastcall fn_448af0(void);
extern int  __fastcall fn_448d60(void *self, int arg);
extern void __fastcall fn_449850(void);
extern void __fastcall fn_449d10(void);
extern void __fastcall fn_449fb0(void);
extern void __fastcall fn_44b240(Obj44b240 *self);
extern void __fastcall fn_44b290(void);
extern void __fastcall fn_44be40(void);
extern void __fastcall fn_44ce00(void);
extern void __fastcall fn_44cf90(void *self);
extern void __fastcall fn_44d100(void);
extern void __fastcall fn_44db20(void);
extern void __fastcall fn_44dfc0(void);
extern void __fastcall fn_44f640(int mode, int param2, int param3);
extern void __fastcall fn_44fdf0(void *self);
extern void __fastcall fn_451480(void);
extern void __fastcall fn_454bd0(void *self);
extern Obj454BF0 *__fastcall fn_454bf0(Obj454BF0 *src);
extern void __fastcall fn_454cf0(void *self, int arg);
extern void __fastcall fn_456d70(unsigned int *p);
extern int  __fastcall fn_457140(int arg);
extern void __fastcall fn_458150(int enable, unsigned int mask);
extern void __fastcall fn_458300(void *self, int arg);
extern int  __fastcall fn_458320(int arg);
extern void *__fastcall fn_458470(void *p);
extern void __fastcall fn_4584a0(void);
extern void __fastcall fn_458ac0(int a, int b);

extern void tfe_cheats_on_stage_enter(void);
extern void tfe_cheats_on_gameplay_tick(void);
extern void tfe_smooth_reset(void);
extern void tfe_smooth_begin_capture(void *panel_base);
extern void tfe_smooth_end_capture(void);
extern void tfe_smooth_record_camera_after(void);
extern void tfe_smooth_world_begin(void);
extern void tfe_smooth_world_end(int world_ok);
extern void tfe_smooth_reemit_push(void);
extern void tfe_smooth_reemit_pop(void);
extern void tfe_smooth_record_42bad0(void);
extern void tfe_smooth_run_subframes(void *panel_base);

int __fastcall t_436000(void)
{
    unsigned int flags;
    int saved;
    int result;

    saved = fn_458320(0x1f8003fc);
    g_00a2c16c = saved;

    flags = *g_004b5c58;
    if (!(flags & 0x8) && (flags & 0x4000)) {
        g_00a5c7b4 |= 4;
    }

    fn_435de0();
    *g_004b5c58 |= 0x100000;
    g_00a371e0 = 0;
    fn_44db20();
    tfe_cheats_on_stage_enter();
    tfe_smooth_reset();

    while (fn_448af0() != 0) {
        int step = 2;
        unsigned short frameCount = 30;
        unsigned int activeFlag = 0x12080000;
        int oldPanel;

        if (fn_435950() != 0) {
            break;
        }

        oldPanel = g_00a3719c;
        g_00a371a0 = (g_00a371a0 - 1) & 1;
        if (oldPanel == (int)&g_00a380c0) {
            g_00a3719c = (int)&g_00a4a058;
        } else {
            g_00a3719c = (int)&g_00a380c0;
        }

        fn_445d30();
        fn_445db0((unsigned char *)g_00a3719c);
        fn_4584a0();

        if (*g_004b5c58 & 0x10) {
            tfe_smooth_reset();
            fn_454cf0((void *)((unsigned char *)g_00a3719c + 0x70), 0x845);
            fn_435a90((void *)g_00a3719c);
            if (!(*g_004b5c58 & 0x200000)) {
                result = fn_448d60((void *)&g_00a371c0, 1);
                g_00a371a4 = fn_4441c0((void *)g_00a3719c, result);
                if (g_00a371a4 != 0) {
                    *g_004b5c58 |= 0x200000;
                    g_00a371e0 = frameCount;
                }
            }

            if (*g_004b5c58 & 0x10) {
                fn_42ef70();
                fn_458300((void *)g_00a3719c, 3);
                fn_457140(0);
                fn_458470((void *)step);
                flags = *g_004b5c58;
                fn_44f640(0, flags & 0x8, 0);
                fn_454bf0((Obj454BF0 *)g_00a3719c);
                fn_454bd0((void *)((unsigned char *)g_00a3719c + 0x5c));
                fn_456d70((unsigned int *)((unsigned char *)g_00a3719c + 0x206c));
            }
        } else {
            tfe_smooth_begin_capture((void *)g_00a3719c);
            fn_44f640(0, *g_004b5c58 & 0x8, 0);
            fn_454cf0((void *)((unsigned char *)g_00a3719c + 0x70), 0x845);
            fn_435a90((void *)g_00a3719c);
            fn_44fdf0((void *)&g_00a5c660);
            tfe_smooth_record_camera_after();
            tfe_cheats_on_gameplay_tick();

            if (g_00a371da != 0) {
                if (g_004c6560 != 0) {
                    if (fn_432ad0(g_004c6560) != 0) {
                        if (!(*g_004b5c58 & 0x200000)) {
                            g_00a371a4 = step;
                            *g_004b5c58 |= 0x200000;
                            g_00a371e0 = frameCount;
                        }
                    }

                    fn_44d100();
                    fn_432c80(g_004c6560);
                    fn_4319c0((Object *)g_004c6560);
                    if (!(*g_004b5c58 & 0x200000)) {
                        if (g_004c6560->mode2f2 < (unsigned char)step) {
                            fn_40ada0(g_004c6560);
                        } else {
                            fn_40b380((Obj40b380 *)g_004c6560);
                        }
                    }
                    fn_409070((Ent409070 *)g_004c6560);
                    g_00a2fa9c = fn_4104b0(g_004c6560, 0);
                    if (g_004c6560->f28 != 0) {
                        fn_4104b0(g_004c6560, 1);
                    }
                    fn_44b240((Obj44b240 *)g_004c6560);
                    fn_410940(g_004c6560, g_00a2fa9c);
                    fn_445cd0();
                    fn_44cf90(g_004c6560);
                    fn_41df30(g_004c6560);
                }
            }

            if (!(g_004c6560->flags & activeFlag)) {
                fn_4141f0((void *)g_00a3719c);
            }
            fn_413d10((void *)g_00a3719c);
            fn_413ab0((void *)g_00a3719c);
            fn_413bf0((void *)g_00a3719c);

            fn_458ac0(0xa0, 0x78);
            g_00a68ff8 = g_004c6540;
            fn_4413c0();

            if (!(g_004c6560->flags & activeFlag)) {
                fn_445150();
                if (g_00a69280 != 0) {
                    g_004c6560->f218 += (short)(*(unsigned short *)(g_00a69280 + 0x62) << 8);
                    g_004c6560->f21c -= (short)(*(unsigned char *)(g_00a69280 + 0x66) << 8);
                    g_004c6560->f21a = (short)(*(unsigned short *)(g_00a69280 + 0x64) << 4);
                }
            }

            if (!(g_004c6560->flags & activeFlag)) {
                tfe_smooth_world_begin();
                if (fn_43af00() != 0) {
                    fn_43af40();
                    fn_43af90();
                    fn_43afb0();
                    fn_43afd0();
                    fn_43aff0();
                    tfe_smooth_world_end(1);
                    fn_42d030();
                } else {
                    tfe_smooth_world_end(0);
                }
            }

            if (!(*g_004b5c58 & 0x200000)) {
                result = fn_448d60((void *)&g_00a371c0, 1);
                g_00a371a4 = fn_4441c0((void *)g_00a3719c, result);
                if (g_00a371a4 != 0) {
                    *g_004b5c58 |= 0x200000;
                    g_00a371e0 = frameCount;
                }
            }

            if (!(g_004c6560->flags & activeFlag)) {
                fn_447870();
            }
            fn_451480();

            if (!(g_004c6560->mode24c & 0x10)) {
                if (!(g_004c6560->flags & activeFlag)) {
                    fn_44b290();
                }
            }
            if (!(g_004c6560->flags & activeFlag)) {
                fn_449850();
            }
            if (!(g_004c6560->flags & activeFlag)) {
                fn_449d10();
            }
            if (!(g_004c6560->flags & activeFlag)) {
                fn_449fb0();
            }

            fn_42ef70();
            fn_44dfc0();
            fn_41ee40();
            fn_418c10();
            fn_418d30();
            fn_42b5e0();
            fn_42cdf0();

            if (!(g_004c6560->flags & activeFlag)) {
                fn_41a740();
                fn_418330();
                tfe_smooth_record_42bad0();
                tfe_smooth_reemit_push();
                fn_42bad0((void *)g_00a3719c);
                tfe_smooth_reemit_pop();
            }

            fn_44be40();
            fn_44ce00();
            fn_438670();
            tfe_smooth_end_capture();
            fn_457140(0);
            { ((void (__fastcall *)(void))fn_458300)(); }
            fn_458470((void *)step);
            tfe_smooth_run_subframes((void *)g_00a3719c);
        }
    }

    tfe_smooth_reset();
    fn_422c00();
    fn_458150(0, 0xffffff);
    fn_458320(g_00a2c16c);
    return g_00a371a4;
}
