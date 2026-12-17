/*
 * m32/compat/tfe_smooth.c -- Opt-in monitor-synced 3D interpolation mod (--smooth).
 *
 * Disabled by default (zero effect on vanilla retail PC.EXE behavior when omitted).
 *
 * Keeps the authentic 42 ms (~23.81 Hz, 0x2A) simulation tick untouched so physics,
 * jumps, AI, collision, animations, timers, audio, and menus run at exact original
 * speed. Between simulation ticks N-1 (prev) and N (curr), re-renders the 3D scene
 * at the monitor's refresh rate (VSync when available, high-res microsecond deadline
 * fallback otherwise) with blend factor alpha in [0, 1]:
 *   - Camera pose (16-bit pos, 12-bit shortest-arc Euler, snap on cut) + frustum
 *   - Visible room geometry union (g_00a2da60, g_00a2dc00, AND g_00a2dda0 color mask;
 *     capped at 200; union applied only when alpha < 1 so alpha=1 matches raw tick N)
 *   - 2-layer animated water wave phases (g_00a36620 / g_00a36624 / g_00a36628)
 *   - Per-call, instance-keyed (owner, root, kind, occ) 3D scene-graph trees applied
 *     immediately before each draw call (handles shared obj->sub templates for clouds,
 *     flying cars, repeated props, dropped pickups, and t_4496e0 detached limbs)
 *   - Full skeletal animation: both lower-body f40..f44 (t_44e920) AND all upper-body
 *     weapon/aim bones f48..f4c (t_44ef30), plus head look-at and scale
 *   - Quaternion SLERP for t_44e710 matrix streams & sp10&4 rotation matrices
 *   - Frustum-edge continuity for g_00a312e4 props leaving view between ticks N-1 & N
 *   - Entity ground shadows (t_44b650), prop shadows (t_4485e0), ambient weather (t_42bad0)
 *   - Flying bullets/projectiles (t_451480) & 3D VFX via t_425720 and t_422d50 ->
 *     t_425880 / t_427a40 (with per-slot t_42b5e0 keying & shared UV backup)
 *   - 3D mission select / Ruby Rhod briefing (t_436a10, ot_tail=0x206c)
 *   - Exact end-of-tick backup/restore (g_backup_*) so zero state ever drifts across ticks
 *   - 2D HUD, fades, overlays, and remaining OT packets saved in chronological order
 *     (with VVert pool remapping).
 *
 * Leaves ../tfe-decomp-2/ strictly untouched.
 */
#include "tfe_hal.h"

#include <math.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SMOOTH_TICK_US       42000u   /* PC.EXE 0x2A = 42 ms (~23.81 Hz) */
#define SMOOTH_MAX_CATCHUP   126000   /* cap drift after window drag / hitch */
#define SMOOTH_SNAP_CAM_POS  384      /* 1.5 room tiles -> snap on cut */
#define SMOOTH_SNAP_CAM_ANG  1024     /* 90 deg in 12-bit angle space -> snap */
#define SMOOTH_SNAP_NODE     1024     /* allows fast flying cars/falls; snaps teleports */
#define SMOOTH_SNAP_VFX      4096     /* allows fast bullets; snaps slot reuse */
#define SMOOTH_SNAP_MAT      4096     /* fallback element-wise lerp snap */
#define SMOOTH_MAX_VIS_CELLS 200      /* matches s_438d60.c:292 */
#define SMOOTH_MAX_WATER     50       /* (0x00a2f270 - 0x00a2f0e0) / 8 */
#define SMOOTH_MAX_VVERTS    15000    /* (0x005d9410 - 0x00546c50) / 0x28 */
#define SMOOTH_MAX_CALLS     1024
#define SMOOTH_CTHASH_SIZE   2048
#define SMOOTH_MAX_CNODES    8192
#define SMOOTH_MAX_BK_NODES  2048
#define SMOOTH_BKHASH_SIZE   4096
#define SMOOTH_MAX_PROPS     256
#define SMOOTH_MAX_ENT_DRAW  128
#define SMOOTH_MAX_XFFLAGS   128
#define SMOOTH_MAX_AIM       32
#define SMOOTH_MAX_SKEL      96
#define SMOOTH_MAX_ENTS      128
#define SMOOTH_MAX_STREAMS   192
#define SMOOTH_MAX_STREAM_M  64
#define SMOOTH_MAX_VFX_MESH  256
#define SMOOTH_MAX_VFX_XF    256
#define SMOOTH_MAX_VFX_QUAD  512
#define SMOOTH_MAX_VFX_RING  64
#define SMOOTH_MAX_CMDS      8192
#define SMOOTH_MAX_PRIMS     8192
#define SMOOTH_MAX_BK_PTRS   256
#define SMOOTH_CAM_BYTES     0x160u
#define SMOOTH_PANEL_OT_LO   0x0070u
#define SMOOTH_PANEL_OT_HI   0x2180u
#define SMOOTH_PANEL_SZ      0x11f98u /* 0x00a4a058 - 0x00a380c0 */
#define SMOOTH_TINT_SHORTS   64

#define NODE_HAS_EULER       (1u << 0)
#define NODE_HAS_AIM         (1u << 1)
#define NODE_HAS_XFM         (1u << 2)
#define CT_FLAG_HAS_LOOK     (1u << 3)

#define CN_FLAG_IN_XF        (1u << 0)
#define CN_FLAG_UPPER        (1u << 1)
#define CN_FLAG_LOOK         (1u << 2)

#define SMOOTH_MAX_TRACE_LINES 500

typedef struct VVert40 {
    uint32_t w[10];
} VVert40;
_Static_assert(sizeof(VVert40) == 0x28, "VVert size");

typedef struct GfxObjSmooth {
    int32_t type;
    uint8_t pad04[0x110];
    void (__attribute__((fastcall)) *fn114)(void *self);
} GfxObjSmooth;

typedef struct CallNode {
    uintptr_t node;
    uint8_t   nflags;     /* CN_FLAG_* */
    uint8_t   key46;      /* node + 0x46 */
    int16_t   vec10[3];
    int16_t   euler[3];   /* +0x40..+0x45 */
    int16_t   aim[3];     /* +0x48..+0x4d */
    int16_t   in_xf_m[9]; /* +0x18..+0x29 when sp10 & 4 */
} CallNode;

typedef struct CallTree {
    uintptr_t owner;
    uintptr_t root;
    uint8_t   kind;
    uint8_t   flags;
    uint16_t  occ;
    uint32_t  start;
    uint16_t  count;
    uint8_t   has_scale;
    int16_t   scale[4];   /* s0, pad, s4, flag6 */
    int16_t   look[3];    /* g_00a2d580..84 for t_44e920 */
} CallTree;

typedef struct BackupNode {
    uintptr_t node;
    uint8_t   flags;      /* NODE_HAS_EULER | NODE_HAS_AIM */
    uint8_t   vec10[6];
    uint8_t   xf[32];     /* +0x18..+0x37 */
    uint8_t   euler[6];   /* +0x40..+0x45 */
    uint8_t   aim[6];     /* +0x48..+0x4d */
} BackupNode;

typedef struct PropDraw {
    void     *obj;
    void     *root;
    void     *mat;
    void     *ot;
    uint32_t  flags;
    int32_t   arg5;
    uint32_t  ctx_f20;
    uint16_t  ct_idx;
    uint8_t   is_e710;
    int16_t   stream_idx;
    int16_t   gw;
    int16_t   gh;
} PropDraw;

typedef struct EntDrawSnap {
    void     *world;
    uint32_t  pre_flags248;
    int8_t    pre_f2ed;
    uint8_t   pre_f30f;
    uint32_t  pre_col258;
    int16_t   pre_tint[SMOOTH_TINT_SHORTS];
} EntDrawSnap;

typedef struct BackupEntDraw {
    void     *world;
    int8_t    f2ed;
    uint8_t   f30f;
    uint32_t  col258;
    int16_t   tint[SMOOTH_TINT_SHORTS];
} BackupEntDraw;

typedef struct BackupU32 {
    void    *addr;
    uint32_t val;
} BackupU32;

typedef struct EntShadowSnap {
    uintptr_t key;
    int32_t   f200;
    int32_t   f208;
    int16_t   f29c;
    int16_t   f29e;
    int16_t   f2b6;
    int16_t   f2a8;
    /* End-of-tick backup filled right before first write in run_subframes */
    uint8_t   backed;
    int32_t   end_f200;
    int32_t   end_f208;
    int16_t   end_f29c;
    int16_t   end_f29e;
    int16_t   end_f2b6;
    int16_t   end_f2a8;
} EntShadowSnap;

typedef struct StreamSnap {
    uintptr_t key;
    uint16_t  occ;
    uint16_t  count;
    int16_t   mats[SMOOTH_MAX_STREAM_M][16];
} StreamSnap;

typedef struct AimCmd {
    uintptr_t ctx_key;
    uintptr_t root_key;
    uintptr_t next_node_key;
    int32_t   f0c;
    int32_t   f10;
    uint32_t  f24c;
    int16_t   w2d2;
    int16_t   w2d4;
    uint8_t   key305;
    int16_t   eff_root_f44;
    int16_t   sp[4];
    int16_t   post_aim[3];
    int32_t   post_4c6534;
    /* End-of-tick backup */
    int32_t   end_f0c;
    int32_t   end_f10;
    uint32_t  end_f24c;
    int16_t   end_w2d2;
    int16_t   end_w2d4;
    uint8_t   end_key305;
    int16_t   end_sp[4];
    uint8_t   backed;
} AimCmd;

typedef struct XfFlagsSnap {
    int16_t flags[SMOOTH_TINT_SHORTS];
} XfFlagsSnap;

typedef struct SkelNodePair {
    uintptr_t node;
    uint8_t   key46;
    uint8_t   has_prev_eul;
    uint8_t   has_prev_eul_m;
    uint8_t   override_curr_eul;
    uint8_t   has_prev_aim;
    int16_t   prev_eul[3];
    int16_t   curr_eul[3];
    int16_t   prev_eul_m[9];
    int16_t   prev_aim[3];
    int16_t   curr_aim[3];
} SkelNodePair;

typedef struct VfxMeshSnap {
    uintptr_t owner;
    uint16_t  cls;
    uint16_t  occ;
    uintptr_t p0e;
    uint8_t   rec[0x48];
    int32_t   ot_base;
    uint32_t  rgb_code;
    int32_t   use_shade;
    uint8_t  *uv0_ptr;
    uint8_t   uv0[14];
    uint8_t  *next_node;
    int16_t   next_f10[3];
    int16_t   next_f40[3];
    uint8_t  *uv1_ptr;
    uint8_t   uv1[14];
} VfxMeshSnap;

typedef struct VfxXfSnap {
    uintptr_t owner;
    uint16_t  opcode;
    uint16_t  occ;
    int16_t   pos[3];
    int16_t   rot[3];
} VfxXfSnap;

typedef struct VfxQuadSnap {
    uintptr_t owner;
    uint16_t  opcode;
    uint16_t  occ;
    uint8_t   uses_cam;
    int16_t   v[4][4];
    int32_t   a5, a6, a7, a10;
    int16_t   a8, a9;
} VfxQuadSnap;

typedef struct VfxRingSnap {
    int32_t ot, a, s1, s2;
    uint8_t uses_cam;
    uint8_t has_s3;
    uint8_t s3[12];
} VfxRingSnap;

typedef struct SavedPrim {
    void    *head;
    uint8_t  size;
    uint8_t  nrefs;
    uint8_t  ref_off[4];
    uint8_t  bytes[52];
    VVert40  verts[4];
} SavedPrim;

typedef struct VisPair {
    uint16_t cell;
    int16_t  amb;
    uint32_t col_mask;
} VisPair;

typedef struct WaterRec {
    int32_t a;
    int32_t b;
} WaterRec;

typedef struct WeatherRec {
    int16_t cell;
    int16_t pos[3];
} WeatherRec;

enum SmoothCmdKind {
    CMD_PRIM = 1,
    CMD_WORLD,
    CMD_44E920,
    CMD_44E710,
    CMD_44E840,
    CMD_44EF30,
    CMD_446E90,
    CMD_4471B0,
    CMD_447450,
    CMD_44B650,
    CMD_4485E0,
    CMD_425720,
    CMD_422D50,
    CMD_425880,
    CMD_427A40,
    CMD_42BAD0
};

typedef struct SmoothCmd {
    uint8_t  kind;
    uint8_t  has_extra;
    int16_t  gw;
    int16_t  gh;
    union {
        uint32_t prim_idx;
        struct { void *ctx; void *node; void *mat; uint16_t ct_idx; int16_t xf_idx; } e920;
        struct { void *ctx; void *mat; uint16_t ct_idx; int16_t stream_idx; } e710;
        struct { void *node; void *mat; uint16_t ct_idx; } e840;
        struct { void *ctx; uint16_t ct_idx; uint16_t aim_idx; int16_t xf_idx; } ef30;
        struct { void *world; void *node; int32_t state; int16_t ed_idx; } d6e90;
        struct { void *ctx; void *src; void *tbl; } d71b0;
        struct { void *ctx; void *obj; void *ot; uint32_t flags; int32_t arg5; uint32_t ctx_f20; } d7450;
        struct { void *self; uint8_t arg2[16]; void *arg3; } db650;
        struct { void *self; } d85e0;
        uint16_t idx;
    } u;
} SmoothCmd;

/* Upstream / override globals */
extern uint32_t     *g_004b5c58;
extern uint32_t      g_004b5c80;
extern uint32_t      g_004b5c84;
extern int32_t       g_004c6498;
extern int32_t       g_004c6534;
extern void         *g_004c6560;
extern int32_t       g_0051056c;
extern int32_t       g_00510570;
extern uint32_t      g_0051057c;
extern uint32_t      g_00510580;
extern int32_t       g_00510588;
extern int32_t       g_00535854;
extern int32_t       g_00535850;
extern int16_t       g_00546bd8[9];
extern int32_t       g_00546c38;
extern int32_t       g_00546c3c;
extern int32_t       g_00546c40;
extern VVert40       g_00546c50[];
extern VVert40      *g_005d9410;
extern GfxObjSmooth *g_005ea754;
extern uint8_t       g_00a2d338[];
extern uint8_t       g_00a2d540[];
extern int16_t       g_00a2d580;
extern int16_t       g_00a2d582;
extern int16_t       g_00a2d584;
extern int32_t       g_00a2d7e0;
extern int32_t       g_00a2d7e4;
extern int32_t       g_00a2d810;
extern int32_t       g_00a2da58;
extern uint16_t      g_00a2da60[];
extern int16_t       g_00a2dc00[];
extern uint32_t      g_00a2dda0[];
extern int16_t       g_00a2e0c6;
extern int16_t       g_00a2e0c8[];
extern int32_t       g_00a2f0c0;
extern int32_t       g_00a2f0c4;
extern int32_t       g_00a2f0c8;
extern int32_t       g_00a2f0e0[];
extern void         *g_00a312e4[432];
extern void         *g_00a319fc;
extern int32_t       g_00a36620;
extern int32_t       g_00a36624;
extern int32_t       g_00a36628;
extern uint8_t       g_00a5c660[];
extern uint8_t       g_00a5c680[];

/* Upstream functions */
extern void  __attribute__((cdecl))    fn_42bad0(void);
extern void  __attribute__((cdecl))    fn_439530(void);
extern void  __attribute__((fastcall)) fn_43af40(void);
extern void  __attribute__((fastcall)) fn_43af90(void);
extern void  __attribute__((fastcall)) fn_43afb0(void);
extern void  __attribute__((fastcall)) fn_43afd0(void);
extern void  __attribute__((fastcall)) fn_43aff0(void);
extern void  __attribute__((fastcall)) fn_445d30(void);
extern void  __attribute__((fastcall)) fn_445db0(uint8_t *base);
extern void  __attribute__((fastcall)) fn_44fae0(void *cam);
extern void  __attribute__((fastcall)) fn_44e580(int16_t *out, int32_t a1, int32_t a2, int32_t a3);
extern void  __attribute__((fastcall)) fn_44e690(void *node, void *out);
extern void  __attribute__((fastcall)) fn_44e6c0(void *node, void *out);
extern int32_t __attribute__((fastcall)) fn_44f870(int32_t a, int32_t b, int32_t shift);
extern void  __attribute__((fastcall)) fn_453120(void *cam);
extern void  __attribute__((fastcall)) fn_454bd0(void *disp);
extern void *__attribute__((fastcall)) fn_454bf0(void *draw);
extern void  __attribute__((fastcall)) fn_454cf0(void *ot, int32_t count);
extern void  __attribute__((fastcall)) fn_456d70(uint32_t *ot_tail);
extern void  __attribute__((fastcall)) fn_4584a0(void);
extern void  __attribute__((fastcall)) fn_4585e0(void *mat);
extern void  __attribute__((fastcall)) fn_458630(void *mat);
extern void  __attribute__((fastcall)) fn_458ac0(int32_t w, int32_t h);

/* Unwrapped upstream entries exported by m32/overrides/ wrappers */
extern void    __attribute__((fastcall)) tfe_orig_422d50(void *self);
extern void    __attribute__((fastcall)) tfe_orig_425720(void *self, int32_t a2, int32_t a3, int32_t a4);
extern void    __attribute__((fastcall)) tfe_orig_425880(void *a1, void *a2, void *a3, void *a4,
                                                         int32_t a5, int32_t a6, int32_t a7,
                                                         int16_t a8, int16_t a9, int32_t a10);
extern int32_t __attribute__((fastcall)) tfe_orig_427a40(int32_t ot, int32_t A, int32_t s1, int32_t s2, void *s3);
extern void    __attribute__((fastcall)) tfe_orig_44e920(void *ctx, void *node, void *mat, void *scale);
extern void    __attribute__((fastcall)) tfe_orig_44e710(void *ctx, void *mat);
extern void    __attribute__((fastcall)) tfe_orig_44e840(void *node, void *mat);
extern void    __attribute__((fastcall)) tfe_orig_44ef30(void *ctx);
extern void    __attribute__((fastcall)) tfe_orig_446e90(void *world, void *node, int32_t state);
extern void    __attribute__((fastcall)) tfe_orig_4471b0(void *ctx, void *src, void *tbl);
extern void    __attribute__((fastcall)) tfe_orig_447450(void *ctx, void *obj, void *ot, uint32_t flags, int32_t arg5);
extern void    __attribute__((fastcall)) tfe_orig_4485e0(void *self);
extern void    __attribute__((fastcall)) tfe_orig_44b650(void *self, void *arg2, void *arg3);
extern void    __attribute__((fastcall)) tfe_orig_454d20(void **head, void *prim);

/* Runtime state */
static int       g_enabled = 0;
static int       g_trace = 0;
static int       g_trace_lines = 0;
static int       g_trace_tick_pending = 0;
static int       g_trace_this_sub = 0;
static uint64_t  g_diag_ticks = 0;
static uint64_t  g_diag_subframes = 0;
static uint32_t  g_diag_ovf = 0;
static uint32_t  g_diag_cam_snaps = 0;
static uint32_t  g_diag_ef30_on = 0;
static uint32_t  g_diag_ef30_off = 0;
static uint32_t  g_diag_bone_snaps = 0;
static uint32_t  g_diag_bone_jumps = 0;
static uint32_t  g_diag_ct_misses = 0;
static uint32_t  g_diag_catchups = 0;
static const char *g_ovf_reason = "";
static int       g_in_gameplay = 0;
static int       g_capturing = 0;
static int       g_replaying = 0;
static int       g_reemit_depth = 0;
static int       g_overflow = 0;
static int       g_prev_valid = 0;
static int       g_cam_snapped = 0;
static uint8_t  *g_panel = NULL;
static uint8_t  *g_prev_panel = NULL;
static uint64_t  g_tick_start_us = 0;
static int       g_tick_clock_init = 0;

/* Pairing tracker for t_44e840/t_44e710 -> t_447450 */
static int       g_last_xf_ct = -1;
static int       g_last_xf_is_e710 = 0;
static int       g_last_xf_stream = -1;
static void     *g_last_xf_root = NULL;
static void     *g_last_xf_mat = NULL;

/* VFX item & GTE tracker */
static uintptr_t g_cur_vfx_rec = 0;
static uint16_t  g_cur_vfx_op = 0;
static int       g_gte_from_422d50 = 0;

/* Camera & global end-of-tick backup */
static uint8_t   g_cam_curr_raw[SMOOTH_CAM_BYTES];
static uint8_t   g_cam_end_raw[SMOOTH_CAM_BYTES];
static int16_t   g_cam_prev_base[3], g_cam_prev_ang[3];
static int16_t   g_cam_curr_base[3], g_cam_curr_ang[3];
static int       g_cam_curr_set = 0;
static int16_t   g_look_end[3];
static int32_t   g_end_d810 = 0;
static int32_t   g_end_4c6534 = 0;
static int32_t   g_end_gw = 0xa0;
static int32_t   g_end_gh = 0x78;
static int32_t   g_end_f0c0 = 0;
static int32_t   g_end_f0c4 = 0;
static uint32_t  g_end_4b5c80 = 0x100u;
static uint32_t  g_end_4b5c84 = 0x100u;
static uint32_t  g_end_51057c = 0u;
static uint32_t  g_end_510580 = 0u;
static uint8_t   g_sh_scratch_backed = 0;
static void     *g_sh_scratch_ptr = NULL;
static uint8_t   g_sh_scratch_bytes[0x28]; /* +0x10..+0x37 of g_00a319fc->next */

/* World & water */
static int       g_world_ok = 0;
static int32_t   g_w1_prev_before = 0, g_w2_prev_before = 0;
static int32_t   g_w1_before = 0, g_w2_before = 0, g_w1_after = 0, g_w2_after = 0;
static int       g_world_prev_ok = 0;
static int32_t   g_wat_h_prev = 0, g_wat_h_curr = 0;
static int       g_vis_prev_n = 0, g_vis_curr_n = 0;
static VisPair   g_vis_prev[SMOOTH_MAX_VIS_CELLS];
static VisPair   g_vis_curr[SMOOTH_MAX_VIS_CELLS];
static int       g_wat_prev_n = 0, g_wat_curr_n = 0;
static WaterRec  g_wat_prev[SMOOTH_MAX_WATER];
static WaterRec  g_wat_curr[SMOOTH_MAX_WATER];

/* Ambient weather (t_42bad0) */
static int        g_weather_prev_valid = 0, g_weather_curr_valid = 0;
static int16_t    g_weather_ang_prev = 0, g_weather_ang_curr = 0;
static WeatherRec g_weather_prev[256];
static WeatherRec g_weather_curr[256];

/* Per-call scene-graph snapshots (double-buffered, lazily allocated) */
static CallTree  *g_ct_prev = NULL, *g_ct_curr = NULL;
static CallNode  *g_cn_prev = NULL, *g_cn_curr = NULL;
static int       *g_cthash_prev = NULL;
static int        g_ct_prev_n = 0, g_ct_curr_n = 0;
static uint32_t   g_cn_prev_n = 0, g_cn_curr_n = 0;

/* End-of-tick backups populated lazily before first mutation in run_subframes */
static BackupNode    *g_bk_nodes = NULL;
static int           *g_bk_nhash = NULL;
static int            g_bk_nodes_n = 0;
static BackupEntDraw  g_bk_entdraw[SMOOTH_MAX_ENT_DRAW];
static int            g_bk_entdraw_n = 0;
static BackupU32      g_bk_u32[SMOOTH_MAX_BK_PTRS];
static int            g_bk_u32_n = 0;

/* Prop draw lists (for frustum-edge continuity) */
static PropDraw  g_props_prev[SMOOTH_MAX_PROPS];
static PropDraw  g_props_curr[SMOOTH_MAX_PROPS];
static int       g_props_prev_n = 0, g_props_curr_n = 0;

/* Entity draw & shadow snapshots */
static EntDrawSnap   g_entdraw[SMOOTH_MAX_ENT_DRAW];
static int           g_entdraw_n = 0;
static EntShadowSnap g_ents_prev[SMOOTH_MAX_ENTS];
static EntShadowSnap g_ents_curr[SMOOTH_MAX_ENTS];
static int           g_ents_prev_n = 0, g_ents_curr_n = 0;

/* t_44e710 matrix streams (lazily allocated) */
static StreamSnap *g_streams_prev = NULL, *g_streams_curr = NULL;
static int         g_streams_prev_n = 0, g_streams_curr_n = 0;
static int16_t     g_stream_tmp[SMOOTH_MAX_STREAM_M][16];

/* t_44e920 / t_44ef30 pre-call flags snapshots & SLERP hooks */
static XfFlagsSnap  g_xfflags[SMOOTH_MAX_XFFLAGS];
static int          g_xfflags_n = 0;
static AimCmd       g_aim_prev[SMOOTH_MAX_AIM], g_aim_curr[SMOOTH_MAX_AIM];
static int          g_aim_prev_n = 0, g_aim_curr_n = 0;
static uintptr_t    g_replay_aim_node = 0;
static int16_t      g_replay_aim_f48 = 0;
static int16_t      g_replay_aim_f4c = 0;
static int32_t      g_saved_4c6534 = 0;
static int          g_skel_active = 0;
static int          g_skel_is_player = 0;
static float        g_skel_alpha = 1.0f;
static SkelNodePair g_skel_nodes[SMOOTH_MAX_SKEL];
static int          g_skel_nodes_n = 0;
static int          g_skel_look_has_prev = 0;
static int16_t      g_skel_look_prev[3];
static int16_t      g_skel_look_curr[3];

/* VFX / bullet snapshots (double-buffered, lazily allocated) */
static VfxMeshSnap *g_vm_prev = NULL, *g_vm_curr = NULL;
static int          g_vm_prev_n = 0, g_vm_curr_n = 0;
static VfxXfSnap   *g_vx_prev = NULL, *g_vx_curr = NULL;
static int          g_vx_prev_n = 0, g_vx_curr_n = 0;
static VfxQuadSnap *g_vq_prev = NULL, *g_vq_curr = NULL;
static int          g_vq_prev_n = 0, g_vq_curr_n = 0;
static VfxRingSnap  g_vr_curr[SMOOTH_MAX_VFX_RING];
static int          g_vr_curr_n = 0;

/* Command & saved-primitive buffers (lazily allocated) */
static SmoothCmd *g_cmds = NULL;
static int        g_cmds_n = 0;
static SavedPrim *g_prims = NULL;
static uint8_t  (*g_replay_prim_buf)[52] = NULL;
static int        g_prims_n = 0;

static int ensure_buffers(void)
{
    if (g_cmds) return 1;
    g_ct_prev = (CallTree *)malloc(SMOOTH_MAX_CALLS * sizeof(CallTree));
    g_ct_curr = (CallTree *)malloc(SMOOTH_MAX_CALLS * sizeof(CallTree));
    g_cn_prev = (CallNode *)malloc(SMOOTH_MAX_CNODES * sizeof(CallNode));
    g_cn_curr = (CallNode *)malloc(SMOOTH_MAX_CNODES * sizeof(CallNode));
    g_cthash_prev = (int *)malloc(SMOOTH_CTHASH_SIZE * sizeof(int));
    g_bk_nodes = (BackupNode *)malloc(SMOOTH_MAX_BK_NODES * sizeof(BackupNode));
    g_bk_nhash = (int *)malloc(SMOOTH_BKHASH_SIZE * sizeof(int));
    g_streams_prev = (StreamSnap *)malloc(SMOOTH_MAX_STREAMS * sizeof(StreamSnap));
    g_streams_curr = (StreamSnap *)malloc(SMOOTH_MAX_STREAMS * sizeof(StreamSnap));
    g_vm_prev = (VfxMeshSnap *)malloc(SMOOTH_MAX_VFX_MESH * sizeof(VfxMeshSnap));
    g_vm_curr = (VfxMeshSnap *)malloc(SMOOTH_MAX_VFX_MESH * sizeof(VfxMeshSnap));
    g_vx_prev = (VfxXfSnap *)malloc(SMOOTH_MAX_VFX_XF * sizeof(VfxXfSnap));
    g_vx_curr = (VfxXfSnap *)malloc(SMOOTH_MAX_VFX_XF * sizeof(VfxXfSnap));
    g_vq_prev = (VfxQuadSnap *)malloc(SMOOTH_MAX_VFX_QUAD * sizeof(VfxQuadSnap));
    g_vq_curr = (VfxQuadSnap *)malloc(SMOOTH_MAX_VFX_QUAD * sizeof(VfxQuadSnap));
    g_cmds = (SmoothCmd *)malloc(SMOOTH_MAX_CMDS * sizeof(SmoothCmd));
    g_prims = (SavedPrim *)malloc(SMOOTH_MAX_PRIMS * sizeof(SavedPrim));
    g_replay_prim_buf = (uint8_t (*)[52])malloc(SMOOTH_MAX_PRIMS * 52u);
    if (!g_ct_prev || !g_ct_curr || !g_cn_prev || !g_cn_curr || !g_cthash_prev ||
        !g_bk_nodes || !g_bk_nhash || !g_streams_prev || !g_streams_curr ||
        !g_vm_prev || !g_vm_curr || !g_vx_prev || !g_vx_curr ||
        !g_vq_prev || !g_vq_curr || !g_cmds || !g_prims || !g_replay_prim_buf) {
        tfe_smooth_shutdown();
        return 0;
    }
    return 1;
}

void tfe_smooth_shutdown(void)
{
    if (g_trace && g_diag_ticks > 0u) {
        fprintf(stderr,
                "TFE_SMOOTH: summary ticks=%llu subframes=%llu ovf=%u cam_snaps=%u "
                "ef30_on=%u ef30_off=%u bone_snaps=%u bone_jumps=%u ct_misses=%u catchups=%u\n",
                (unsigned long long)g_diag_ticks, (unsigned long long)g_diag_subframes,
                g_diag_ovf, g_diag_cam_snaps, g_diag_ef30_on, g_diag_ef30_off,
                g_diag_bone_snaps, g_diag_bone_jumps, g_diag_ct_misses, g_diag_catchups);
        fflush(stderr);
    }
    free(g_ct_prev); g_ct_prev = NULL;
    free(g_ct_curr); g_ct_curr = NULL;
    free(g_cn_prev); g_cn_prev = NULL;
    free(g_cn_curr); g_cn_curr = NULL;
    free(g_cthash_prev); g_cthash_prev = NULL;
    free(g_bk_nodes); g_bk_nodes = NULL;
    free(g_bk_nhash); g_bk_nhash = NULL;
    free(g_streams_prev); g_streams_prev = NULL;
    free(g_streams_curr); g_streams_curr = NULL;
    free(g_vm_prev); g_vm_prev = NULL;
    free(g_vm_curr); g_vm_curr = NULL;
    free(g_vx_prev); g_vx_prev = NULL;
    free(g_vx_curr); g_vx_curr = NULL;
    free(g_vq_prev); g_vq_prev = NULL;
    free(g_vq_curr); g_vq_curr = NULL;
    free(g_cmds); g_cmds = NULL;
    free(g_prims); g_prims = NULL;
    free(g_replay_prim_buf); g_replay_prim_buf = NULL;
    g_prev_valid = 0;
    g_in_gameplay = 0;
    g_capturing = 0;
    g_replaying = 0;
    g_skel_active = 0;
}

void tfe_smooth_set_enabled(int enabled) { g_enabled = enabled ? 1 : 0; }
void tfe_smooth_set_trace(int enabled) { g_trace = enabled ? 1 : 0; }
int  tfe_smooth_is_enabled(void) { return g_enabled; }
int  tfe_smooth_in_gameplay(void) { return g_enabled && g_in_gameplay; }
int  tfe_smooth_is_capturing(void) { return g_capturing; }
int  tfe_smooth_is_replaying(void) { return g_replaying; }
void tfe_smooth_reemit_push(void) { if (g_capturing) g_reemit_depth++; }
void tfe_smooth_reemit_pop(void) { if (g_capturing && g_reemit_depth > 0) g_reemit_depth--; }

void tfe_smooth_set_vfx_item(void *rec, uint16_t opcode)
{
    g_cur_vfx_rec = (uintptr_t)rec;
    g_cur_vfx_op = opcode;
    g_gte_from_422d50 = 0;
}

void tfe_smooth_reset(void)
{
    g_in_gameplay = 0;
    g_capturing = 0;
    g_replaying = 0;
    g_skel_active = 0;
    g_trace_this_sub = 0;
    g_trace_tick_pending = 0;
    g_reemit_depth = 0;
    g_overflow = 0;
    g_prev_valid = 0;
    g_cam_snapped = 0;
    g_panel = NULL;
    g_prev_panel = NULL;
    g_tick_clock_init = 0;
    g_last_xf_ct = -1;
    g_cur_vfx_rec = 0;
    g_cur_vfx_op = 0;
    g_gte_from_422d50 = 0;
    g_ct_prev_n = 0; g_ct_curr_n = 0;
    g_cn_prev_n = 0; g_cn_curr_n = 0;
    g_props_prev_n = 0; g_props_curr_n = 0;
    g_ents_prev_n = 0; g_ents_curr_n = 0;
    g_streams_prev_n = 0; g_streams_curr_n = 0;
    g_aim_prev_n = 0; g_aim_curr_n = 0;
    g_vm_prev_n = 0; g_vm_curr_n = 0;
    g_vx_prev_n = 0; g_vx_curr_n = 0;
    g_vq_prev_n = 0; g_vq_curr_n = 0;
    g_vr_curr_n = 0;
    g_world_prev_ok = 0;
    g_vis_prev_n = 0; g_vis_curr_n = 0;
    g_wat_prev_n = 0; g_wat_curr_n = 0;
    g_weather_prev_valid = 0; g_weather_curr_valid = 0;
    g_cam_curr_set = 0;
    g_entdraw_n = 0;
    g_xfflags_n = 0;
    g_cmds_n = 0;
    g_prims_n = 0;
    if (g_enabled) {
        tfe_hal_input_set_latch(0);
        tfe_hal_input_flush_latch();
    }
}

/* --- Hashing & math helpers --- */

static uint32_t mix32(uint32_t x)
{
    x ^= x >> 16;
    x *= 0x7feb352du;
    x ^= x >> 15;
    x *= 0x846ca68bu;
    x ^= x >> 16;
    return x;
}

static uint32_t ct_hash(uintptr_t owner, uintptr_t root, uint8_t kind, uint16_t occ)
{
    uint32_t h = (uint32_t)(owner >> 2);
    h ^= mix32((uint32_t)(root >> 2) + 0x9e3779b9u);
    h ^= ((uint32_t)kind << 16) | (uint32_t)occ;
    return mix32(h) & (SMOOTH_CTHASH_SIZE - 1u);
}

static int ct_find_prev(uintptr_t owner, uintptr_t root, uint8_t kind, uint16_t occ)
{
    uint32_t slot = ct_hash(owner, root, kind, occ);
    for (;;) {
        int idx = g_cthash_prev[slot];
        if (idx < 0) return -1;
        if (g_ct_prev[idx].owner == owner &&
            g_ct_prev[idx].root == root &&
            g_ct_prev[idx].kind == kind &&
            g_ct_prev[idx].occ == occ) {
            return idx;
        }
        slot = (slot + 1u) & (SMOOTH_CTHASH_SIZE - 1u);
    }
}

static int iabs32(int32_t x) { return (x < 0) ? -x : x; }

static int16_t round_i16(float v)
{
    return (int16_t)(v >= 0.0f ? (v + 0.5f) : (v - 0.5f));
}

static int16_t lerp_i16(int16_t a, int16_t b, float t)
{
    return round_i16((float)a + (float)((int32_t)b - (int32_t)a) * t);
}

static int32_t lerp_i32(int32_t a, int32_t b, float t)
{
    double v = (double)a + (double)(b - a) * (double)t;
    return (int32_t)(v >= 0.0 ? (v + 0.5) : (v - 0.5));
}

static int16_t lerp_ang12(int16_t a, int16_t b, float t)
{
    int32_t d = ((int32_t)b - (int32_t)a) & 0xfff;
    if (d >= 2048) d -= 4096;
    return round_i16((float)a + (float)d * t);
}

static int16_t lerp_ang16(int16_t a, int16_t b, float t)
{
    int32_t d = (int32_t)(int16_t)((uint16_t)b - (uint16_t)a);
    return round_i16((float)a + (float)d * t);
}

static uint32_t lerp_rgb24(uint32_t a, uint32_t b, float t)
{
    uint32_t r = (uint32_t)lerp_i16((int16_t)(a & 0xffu), (int16_t)(b & 0xffu), t) & 0xffu;
    uint32_t g = (uint32_t)lerp_i16((int16_t)((a >> 8) & 0xffu), (int16_t)((b >> 8) & 0xffu), t) & 0xffu;
    uint32_t bl = (uint32_t)lerp_i16((int16_t)((a >> 16) & 0xffu), (int16_t)((b >> 16) & 0xffu), t) & 0xffu;
    return (b & 0xff000000u) | (bl << 16) | (g << 8) | r;
}

static int mat_to_quat(const float m[9], float q[4])
{
    float c0 = m[0]*m[0] + m[3]*m[3] + m[6]*m[6];
    float c1 = m[1]*m[1] + m[4]*m[4] + m[7]*m[7];
    float c2 = m[2]*m[2] + m[5]*m[5] + m[8]*m[8];
    float det, tr, s, len;
    if (c0 < 0.70f || c0 > 1.35f || c1 < 0.70f || c1 > 1.35f || c2 < 0.70f || c2 > 1.35f)
        return 0;
    det = m[0]*(m[4]*m[8] - m[5]*m[7]) - m[1]*(m[3]*m[8] - m[5]*m[6]) + m[2]*(m[3]*m[7] - m[4]*m[6]);
    if (det < 0.65f || det > 1.40f)
        return 0;
    tr = m[0] + m[4] + m[8];
    if (tr > 0.0f) {
        s = sqrtf(tr + 1.0f) * 2.0f;
        q[3] = 0.25f * s;
        q[0] = (m[7] - m[5]) / s;
        q[1] = (m[2] - m[6]) / s;
        q[2] = (m[3] - m[1]) / s;
    } else if (m[0] > m[4] && m[0] > m[8]) {
        s = sqrtf(1.0f + m[0] - m[4] - m[8]) * 2.0f;
        q[3] = (m[7] - m[5]) / s;
        q[0] = 0.25f * s;
        q[1] = (m[1] + m[3]) / s;
        q[2] = (m[2] + m[6]) / s;
    } else if (m[4] > m[8]) {
        s = sqrtf(1.0f + m[4] - m[0] - m[8]) * 2.0f;
        q[3] = (m[2] - m[6]) / s;
        q[0] = (m[1] + m[3]) / s;
        q[1] = 0.25f * s;
        q[2] = (m[5] + m[7]) / s;
    } else {
        s = sqrtf(1.0f + m[8] - m[0] - m[4]) * 2.0f;
        q[3] = (m[3] - m[1]) / s;
        q[0] = (m[2] + m[6]) / s;
        q[1] = (m[5] + m[7]) / s;
        q[2] = 0.25f * s;
    }
    len = sqrtf(q[0]*q[0] + q[1]*q[1] + q[2]*q[2] + q[3]*q[3]);
    if (len < 1e-5f) return 0;
    s = 1.0f / len;
    q[0] *= s; q[1] *= s; q[2] *= s; q[3] *= s;
    return 1;
}

static int slerp_rotmat_q12_ex(const int16_t a[9], const int16_t b[9], float t,
                               int16_t out[9], float *out_deg)
{
    float ma[9], mb[9], qa[4], qb[4], q[4];
    int k;
    if (out_deg) *out_deg = 0.0f;
    for (k = 0; k < 9; k++) {
        ma[k] = (float)a[k] * (1.0f / 4096.0f);
        mb[k] = (float)b[k] * (1.0f / 4096.0f);
    }
    if (mat_to_quat(ma, qa) && mat_to_quat(mb, qb)) {
        float dot = qa[0]*qb[0] + qa[1]*qb[1] + qa[2]*qb[2] + qa[3]*qb[3];
        if (dot < 0.0f) {
            dot = -dot;
            qb[0] = -qb[0]; qb[1] = -qb[1]; qb[2] = -qb[2]; qb[3] = -qb[3];
        }
        if (dot > 1.0f) dot = 1.0f;
        if (out_deg) *out_deg = 2.0f * acosf(dot) * (180.0f / 3.14159265f);
        if (dot < 0.25f) {
            memcpy(out, b, 18);
            return 1;
        }
        if (dot > 0.9995f) {
            float len;
            for (k = 0; k < 4; k++) q[k] = qa[k] + (qb[k] - qa[k]) * t;
            len = sqrtf(q[0]*q[0] + q[1]*q[1] + q[2]*q[2] + q[3]*q[3]);
            if (len > 1e-5f) {
                float inv = 1.0f / len;
                for (k = 0; k < 4; k++) q[k] *= inv;
            }
        } else {
            float theta = acosf(dot);
            float inv_s = 1.0f / sinf(theta);
            float w0 = sinf((1.0f - t) * theta) * inv_s;
            float w1 = sinf(t * theta) * inv_s;
            for (k = 0; k < 4; k++) q[k] = qa[k] * w0 + qb[k] * w1;
        }
        {
            float x = q[0], y = q[1], z = q[2], w = q[3];
            float xx = x*x, yy = y*y, zz = z*z;
            float xy = x*y, xz = x*z, yz = y*z;
            float wx = w*x, wy = w*y, wz = w*z;
            out[0] = round_i16((1.0f - 2.0f*(yy + zz)) * 4096.0f);
            out[1] = round_i16((2.0f*(xy - wz)) * 4096.0f);
            out[2] = round_i16((2.0f*(xz + wy)) * 4096.0f);
            out[3] = round_i16((2.0f*(xy + wz)) * 4096.0f);
            out[4] = round_i16((1.0f - 2.0f*(xx + zz)) * 4096.0f);
            out[5] = round_i16((2.0f*(yz - wx)) * 4096.0f);
            out[6] = round_i16((2.0f*(xz - wy)) * 4096.0f);
            out[7] = round_i16((2.0f*(yz + wx)) * 4096.0f);
            out[8] = round_i16((1.0f - 2.0f*(xx + yy)) * 4096.0f);
        }
        return 0;
    }
    for (k = 0; k < 9; k++) {
        if (iabs32(b[k] - a[k]) > SMOOTH_SNAP_MAT) {
            memcpy(out, b, 18);
            return 1;
        }
    }
    for (k = 0; k < 9; k++) out[k] = lerp_i16(a[k], b[k], t);
    return 0;
}

static void lerp_rotmat_q12(const int16_t a[9], const int16_t b[9], float t, int16_t out[9])
{
    (void)slerp_rotmat_q12_ex(a, b, t, out, NULL);
}

static void euler_to_mat_q12(const int16_t e[3], int16_t out[16])
{
    fn_44e580(out, (int32_t)e[0] + 2, (int32_t)e[1] + 2, (int32_t)e[2] + 2);
}

static void mat3_mul_q12(const int16_t a[9], const int16_t b[9], int16_t out[9])
{
    int16_t tmp[9];
    int r, c;
    for (r = 0; r < 3; r++) {
        for (c = 0; c < 3; c++) {
            float v = ((float)a[r*3 + 0] * (float)b[0*3 + c] +
                       (float)a[r*3 + 1] * (float)b[1*3 + c] +
                       (float)a[r*3 + 2] * (float)b[2*3 + c]) * (1.0f / 4096.0f);
            tmp[r*3 + c] = round_i16(v);
        }
    }
    memcpy(out, tmp, 18);
}

static void mat3_transpose_q12(const int16_t a[9], int16_t out[9])
{
    int16_t tmp[9];
    int r, c;
    for (r = 0; r < 3; r++) {
        for (c = 0; c < 3; c++) {
            tmp[c*3 + r] = a[r*3 + c];
        }
    }
    memcpy(out, tmp, 18);
}

static void smooth_diagf(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
static void smooth_diagf(const char *fmt, ...)
{
    va_list ap;
    if (!g_trace) return;
    if (g_trace_lines >= SMOOTH_MAX_TRACE_LINES) {
        if (g_trace_lines == SMOOTH_MAX_TRACE_LINES) {
            fprintf(stderr, "TFE_SMOOTH_DIAG: trace cap (%d) reached; remaining events counted in summary\n",
                    SMOOTH_MAX_TRACE_LINES);
            g_trace_lines++;
        }
        return;
    }
    g_trace_lines++;
    fprintf(stderr, "TFE_SMOOTH_DIAG[t=%llu]: ", (unsigned long long)g_diag_ticks);
    va_start(ap, fmt);
    vfprintf(stderr, fmt, ap);
    va_end(ap);
    fputc('\n', stderr);
}

/* --- End-of-tick lazy backup helpers --- */

static void backup_node(uintptr_t node, uint8_t flags)
{
    uint32_t slot = mix32((uint32_t)(node >> 2)) & (SMOOTH_BKHASH_SIZE - 1u);
    uint8_t *np = (uint8_t *)node;
    for (;;) {
        int idx = g_bk_nhash[slot];
        if (idx < 0) {
            BackupNode *bn;
            if (g_bk_nodes_n >= SMOOTH_MAX_BK_NODES) return;
            idx = g_bk_nodes_n++;
            bn = &g_bk_nodes[idx];
            bn->node = node;
            bn->flags = (uint8_t)(flags & (NODE_HAS_EULER | NODE_HAS_AIM));
            memcpy(bn->vec10, np + 0x10, 6);
            memcpy(bn->xf, np + 0x18, 32);
            if (flags & NODE_HAS_EULER) memcpy(bn->euler, np + 0x40, 6);
            if (flags & NODE_HAS_AIM) memcpy(bn->aim, np + 0x48, 6);
            g_bk_nhash[slot] = idx;
            return;
        }
        if (g_bk_nodes[idx].node == node) {
            BackupNode *bn = &g_bk_nodes[idx];
            if ((flags & NODE_HAS_EULER) && !(bn->flags & NODE_HAS_EULER)) {
                memcpy(bn->euler, np + 0x40, 6);
                bn->flags |= NODE_HAS_EULER;
            }
            if ((flags & NODE_HAS_AIM) && !(bn->flags & NODE_HAS_AIM)) {
                memcpy(bn->aim, np + 0x48, 6);
                bn->flags |= NODE_HAS_AIM;
            }
            return;
        }
        slot = (slot + 1u) & (SMOOTH_BKHASH_SIZE - 1u);
    }
}

static void backup_u32(void *addr)
{
    int i;
    for (i = 0; i < g_bk_u32_n; i++) {
        if (g_bk_u32[i].addr == addr) return;
    }
    if (g_bk_u32_n >= SMOOTH_MAX_BK_PTRS) return;
    g_bk_u32[g_bk_u32_n].addr = addr;
    memcpy(&g_bk_u32[g_bk_u32_n].val, addr, 4);
    g_bk_u32_n++;
}

static void backup_entdraw(void *world)
{
    int i;
    uint8_t *wp = (uint8_t *)world;
    BackupEntDraw *be;
    for (i = 0; i < g_bk_entdraw_n; i++) {
        if (g_bk_entdraw[i].world == world) return;
    }
    if (g_bk_entdraw_n >= SMOOTH_MAX_ENT_DRAW) return;
    be = &g_bk_entdraw[g_bk_entdraw_n++];
    be->world = world;
    memcpy(&be->f2ed, wp + 0x2ed, 1);
    memcpy(&be->f30f, wp + 0x30f, 1);
    memcpy(&be->col258, wp + 0x258, 4);
    memcpy(be->tint, wp + 0xee, sizeof(be->tint));
}

static void backup_shadow_scratch(void)
{
    uint8_t *a1, *next;
    if (g_sh_scratch_backed || !g_00a319fc) return;
    a1 = (uint8_t *)g_00a319fc;
    memcpy(&next, a1 + 4, sizeof(next));
    if (!next) return;
    g_sh_scratch_ptr = next;
    memcpy(g_sh_scratch_bytes, next + 0x10, sizeof(g_sh_scratch_bytes));
    g_sh_scratch_backed = 1;
}

static SmoothCmd *push_cmd(uint8_t kind)
{
    SmoothCmd *c;
    if (!g_capturing || g_overflow) return NULL;
    if (g_cmds_n >= SMOOTH_MAX_CMDS) {
        g_overflow = 1;
        g_ovf_reason = "cmds";
        return NULL;
    }
    c = &g_cmds[g_cmds_n++];
    memset(c, 0, sizeof(*c));
    c->kind = kind;
    c->gw = (int16_t)g_00535854;
    c->gh = (int16_t)g_00535850;
    if (kind != CMD_422D50 && kind != CMD_425880 && kind != CMD_427A40 && kind != CMD_PRIM) {
        g_gte_from_422d50 = 0;
    }
    if (kind != CMD_44E840 && kind != CMD_44E710 && kind != CMD_447450 && kind != CMD_PRIM) {
        g_last_xf_ct = -1;
    }
    return c;
}

static int is_in_prop_table(void *obj)
{
    int i;
    if (!obj) return 0;
    for (i = 0; i < 432; i++) {
        if (g_00a312e4[i] == obj) return 1;
    }
    return 0;
}

/* --- Frame capture lifecycle --- */

static void assign_curr_occurrences(void)
{
    int i, j;
    for (i = 0; i < g_ct_curr_n; i++) {
        uint16_t occ = 0;
        for (j = 0; j < i; j++) {
            if (g_ct_curr[j].owner == g_ct_curr[i].owner &&
                g_ct_curr[j].root == g_ct_curr[i].root &&
                g_ct_curr[j].kind == g_ct_curr[i].kind) {
                occ++;
            }
        }
        g_ct_curr[i].occ = occ;
    }
    for (i = 0; i < g_streams_curr_n; i++) {
        uint16_t occ = 0;
        for (j = 0; j < i; j++) {
            if (g_streams_curr[j].key == g_streams_curr[i].key) occ++;
        }
        g_streams_curr[i].occ = occ;
    }
    for (i = 0; i < g_vm_curr_n; i++) {
        uint16_t occ = 0;
        for (j = 0; j < i; j++) {
            if (g_vm_curr[j].owner == g_vm_curr[i].owner &&
                g_vm_curr[j].cls == g_vm_curr[i].cls &&
                g_vm_curr[j].p0e == g_vm_curr[i].p0e) {
                occ++;
            }
        }
        g_vm_curr[i].occ = occ;
    }
    for (i = 0; i < g_vx_curr_n; i++) {
        uint16_t occ = 0;
        for (j = 0; j < i; j++) {
            if (g_vx_curr[j].owner == g_vx_curr[i].owner &&
                g_vx_curr[j].opcode == g_vx_curr[i].opcode) {
                occ++;
            }
        }
        g_vx_curr[i].occ = occ;
    }
    for (i = 0; i < g_vq_curr_n; i++) {
        uint16_t occ = 0;
        for (j = 0; j < i; j++) {
            if (g_vq_curr[j].owner == g_vq_curr[i].owner &&
                g_vq_curr[j].opcode == g_vq_curr[i].opcode) {
                occ++;
            }
        }
        g_vq_curr[i].occ = occ;
    }
}

static void swap_curr_to_prev(void)
{
    CallTree *tct;
    CallNode *tcn;
    StreamSnap *ts;
    VfxMeshSnap *tvm;
    VfxXfSnap *tvx;
    VfxQuadSnap *tvq;
    int i;

    g_prev_panel = g_panel;
    memcpy(g_cam_prev_base, g_cam_curr_base, sizeof(g_cam_prev_base));
    memcpy(g_cam_prev_ang, g_cam_curr_ang, sizeof(g_cam_prev_ang));

    g_world_prev_ok = g_world_ok;
    g_w1_prev_before = g_w1_before;
    g_w2_prev_before = g_w2_before;
    g_vis_prev_n = g_vis_curr_n;
    if (g_vis_prev_n > 0) memcpy(g_vis_prev, g_vis_curr, (size_t)g_vis_prev_n * sizeof(VisPair));
    g_wat_prev_n = g_wat_curr_n;
    if (g_wat_prev_n > 0) memcpy(g_wat_prev, g_wat_curr, (size_t)g_wat_prev_n * sizeof(WaterRec));
    g_wat_h_prev = g_wat_h_curr;

    g_weather_prev_valid = g_weather_curr_valid;
    g_weather_ang_prev = g_weather_ang_curr;
    if (g_weather_prev_valid) memcpy(g_weather_prev, g_weather_curr, sizeof(g_weather_prev));

    tct = g_ct_prev; g_ct_prev = g_ct_curr; g_ct_curr = tct;
    tcn = g_cn_prev; g_cn_prev = g_cn_curr; g_cn_curr = tcn;
    g_ct_prev_n = g_ct_curr_n;
    g_cn_prev_n = g_cn_curr_n;

    memset(g_cthash_prev, 0xff, SMOOTH_CTHASH_SIZE * sizeof(int));
    for (i = 0; i < g_ct_prev_n; i++) {
        uint32_t slot = ct_hash(g_ct_prev[i].owner, g_ct_prev[i].root,
                                g_ct_prev[i].kind, g_ct_prev[i].occ);
        while (g_cthash_prev[slot] >= 0) {
            slot = (slot + 1u) & (SMOOTH_CTHASH_SIZE - 1u);
        }
        g_cthash_prev[slot] = i;
    }

    g_props_prev_n = g_props_curr_n;
    if (g_props_prev_n > 0) memcpy(g_props_prev, g_props_curr, (size_t)g_props_prev_n * sizeof(PropDraw));

    g_ents_prev_n = g_ents_curr_n;
    if (g_ents_prev_n > 0) memcpy(g_ents_prev, g_ents_curr, (size_t)g_ents_prev_n * sizeof(EntShadowSnap));

    ts = g_streams_prev; g_streams_prev = g_streams_curr; g_streams_curr = ts;
    g_streams_prev_n = g_streams_curr_n;

    g_aim_prev_n = g_aim_curr_n;
    if (g_aim_prev_n > 0) memcpy(g_aim_prev, g_aim_curr, (size_t)g_aim_prev_n * sizeof(AimCmd));

    tvm = g_vm_prev; g_vm_prev = g_vm_curr; g_vm_curr = tvm;
    g_vm_prev_n = g_vm_curr_n;
    tvx = g_vx_prev; g_vx_prev = g_vx_curr; g_vx_curr = tvx;
    g_vx_prev_n = g_vx_curr_n;
    tvq = g_vq_prev; g_vq_prev = g_vq_curr; g_vq_curr = tvq;
    g_vq_prev_n = g_vq_curr_n;
}

void tfe_smooth_begin_capture(void *panel_base)
{
    if (!g_enabled || tfe_hal_is_headless()) {
        g_in_gameplay = 0;
        g_capturing = 0;
        return;
    }
    if (!ensure_buffers()) {
        g_in_gameplay = 0;
        g_capturing = 0;
        return;
    }
    if (g_cam_curr_set && !g_overflow) {
        swap_curr_to_prev();
        g_prev_valid = 1;
    } else if (g_overflow) {
        g_prev_valid = 0;
    }

    g_panel = (uint8_t *)panel_base;
    g_in_gameplay = 1;
    g_capturing = 1;
    g_reemit_depth = 0;
    g_overflow = 0;
    g_last_xf_ct = -1;
    g_cur_vfx_rec = 0;
    g_cur_vfx_op = 0;
    g_gte_from_422d50 = 0;
    g_cam_curr_set = 0;
    g_world_ok = 0;
    g_vis_curr_n = 0;
    g_wat_curr_n = 0;
    g_weather_curr_valid = 0;
    g_ct_curr_n = 0;
    g_cn_curr_n = 0;
    g_props_curr_n = 0;
    g_entdraw_n = 0;
    g_xfflags_n = 0;
    g_ents_curr_n = 0;
    g_streams_curr_n = 0;
    g_aim_curr_n = 0;
    g_vm_curr_n = 0;
    g_vx_curr_n = 0;
    g_vq_curr_n = 0;
    g_vr_curr_n = 0;
    g_cmds_n = 0;
    g_prims_n = 0;
}

void tfe_smooth_end_capture(void)
{
    if (!g_capturing) return;
    g_capturing = 0;
    g_reemit_depth = 0;
    g_last_xf_ct = -1;
    g_cur_vfx_rec = 0;
    g_cur_vfx_op = 0;
    g_gte_from_422d50 = 0;
    if (!g_overflow) {
        assign_curr_occurrences();
    }
}

void tfe_smooth_record_camera_after(void)
{
    if (!g_capturing) return;
    memcpy(g_cam_curr_raw, g_00a5c660, SMOOTH_CAM_BYTES);
    memcpy(g_cam_curr_base, g_00a5c660 + 0x00, 6);
    memcpy(g_cam_curr_ang, g_00a5c660 + 0x08, 6);
    g_cam_curr_set = 1;
}

void tfe_smooth_world_begin(void)
{
    if (!g_capturing) return;
    g_last_xf_ct = -1;
    g_gte_from_422d50 = 0;
    g_w1_before = g_00a36620;
    g_w2_before = g_00a36624;
    g_reemit_depth++;
}

void tfe_smooth_world_end(int world_ok)
{
    int i, n;
    if (!g_capturing) return;
    if (g_reemit_depth > 0) g_reemit_depth--;
    g_world_ok = world_ok ? 1 : 0;
    if (!g_world_ok) return;

    g_w1_after = g_00a36620;
    g_w2_after = g_00a36624;
    g_wat_h_curr = g_00a36628;
    /* fn_438d60 updates outF0..outFC (+0xf0..+0xff) via fn_453120 after record_camera_after */
    if (g_cam_curr_set) {
        memcpy(g_cam_curr_raw + 0xf0, g_00a5c660 + 0xf0, 16);
    }

    n = g_004c6498;
    if (n < 0) n = 0;
    if (n > SMOOTH_MAX_VIS_CELLS) n = SMOOTH_MAX_VIS_CELLS;
    g_vis_curr_n = n;
    for (i = 0; i < n; i++) {
        g_vis_curr[i].cell = g_00a2da60[i];
        g_vis_curr[i].amb = g_00a2dc00[i];
        g_vis_curr[i].col_mask = g_00a2dda0[i];
    }

    n = g_00a2f0c8;
    if (n < 0) n = 0;
    if (n > SMOOTH_MAX_WATER) n = SMOOTH_MAX_WATER;
    g_wat_curr_n = n;
    for (i = 0; i < n; i++) {
        g_wat_curr[i].a = g_00a2f0e0[i * 2];
        g_wat_curr[i].b = g_00a2f0e0[i * 2 + 1];
    }
    push_cmd(CMD_WORLD);
}

void tfe_smooth_record_42bad0(void)
{
    int i;
    const uint8_t *base;
    if (!g_capturing || g_overflow) return;
    if (!g_004b5c58 || ((*g_004b5c58) & 0x1e0u) == 0u) return;
    g_weather_ang_curr = g_00a2e0c6;
    base = (const uint8_t *)g_00a2e0c8;
    for (i = 0; i < 256; i++) {
        const uint8_t *rec = base + i * 16;
        memcpy(&g_weather_curr[i].cell, rec - 8, 2);
        memcpy(g_weather_curr[i].pos, rec, 6);
    }
    g_weather_curr_valid = 1;
    push_cmd(CMD_42BAD0);
}

/* --- Per-call scene-graph recording --- */

static int16_t save_xf_flags(const void *ctx)
{
    if (!ctx || g_xfflags_n >= SMOOTH_MAX_XFFLAGS) return -1;
    memcpy(g_xfflags[g_xfflags_n].flags, (const uint8_t *)ctx + 0xee,
           sizeof(g_xfflags[0].flags));
    return (int16_t)(g_xfflags_n++);
}

static int record_call_tree(uintptr_t owner, void *root, uint8_t kind, uint8_t flags,
                            const void *e920_ctx, int max_nodes)
{
    uint8_t *stk[32];
    int sp = 0;
    uint8_t *cur = (uint8_t *)root;
    uint8_t *root_next = NULL, *root_next_next = NULL;
    int visited = 0;
    int ct_idx;
    CallTree *ct;
    const int16_t *ctx_flags = NULL;

    if (!root || g_overflow) return -1;
    if (g_ct_curr_n >= SMOOTH_MAX_CALLS) {
        g_overflow = 1;
        g_ovf_reason = "ct";
        return -1;
    }
    ct_idx = g_ct_curr_n++;
    ct = &g_ct_curr[ct_idx];
    memset(ct, 0, sizeof(*ct));
    ct->owner = owner;
    ct->root = (uintptr_t)root;
    ct->kind = kind;
    ct->flags = flags;
    ct->start = g_cn_curr_n;

    if (e920_ctx) {
        ctx_flags = (const int16_t *)((const uint8_t *)e920_ctx + 0xee);
    }
    memcpy(&root_next, cur + 0x04, sizeof(root_next));
    if (root_next) memcpy(&root_next_next, root_next + 0x04, sizeof(root_next_next));

    while (cur && visited < max_nodes) {
        uint8_t *child, *next;
        CallNode *cn;
        if (g_cn_curr_n >= SMOOTH_MAX_CNODES) {
            g_overflow = 1;
            g_ovf_reason = "cn";
            return -1;
        }
        memcpy(&next, cur + 0x04, sizeof(next));
        memcpy(&child, cur + 0x0c, sizeof(child));
        cn = &g_cn_curr[g_cn_curr_n++];
        cn->node = (uintptr_t)cur;
        cn->nflags = 0;
        cn->key46 = (flags & (NODE_HAS_EULER | NODE_HAS_AIM | NODE_HAS_XFM)) ? cur[0x46] : 0u;
        memcpy(cn->vec10, cur + 0x10, 6);
        if (flags & NODE_HAS_EULER) memcpy(cn->euler, cur + 0x40, 6);
        if (flags & NODE_HAS_AIM) memcpy(cn->aim, cur + 0x48, 6);
        if (ctx_flags) {
            uint8_t key46 = cur[0x46];
            int16_t fl = 0;
            if (key46 != 0u) {
                memcpy(&fl, &ctx_flags[key46], 2);
            }
            if ((flags & NODE_HAS_XFM) && (fl & 4)) {
                cn->nflags |= CN_FLAG_IN_XF;
                memcpy(cn->in_xf_m, cur + 0x18, 18);
            }
            if ((fl & 0x20) || (kind == CMD_44EF30 && cur == root_next_next)) {
                cn->nflags |= CN_FLAG_UPPER;
            }
            if (fl & 8) {
                cn->nflags |= CN_FLAG_LOOK;
                ct->flags |= CT_FLAG_HAS_LOOK;
            }
        }
        visited++;
        if (child && sp < 32) stk[sp++] = child;
        if (next) cur = next;
        else if (sp > 0) cur = stk[--sp];
        else cur = NULL;
    }
    ct->count = (uint16_t)visited;
    return ct_idx;
}

void tfe_smooth_on_44e920_pre(void *ctx, void *node, void *mat, void *scale)
{
    int ct_idx;
    int16_t xf_idx;
    SmoothCmd *c;
    if (!g_capturing || !node) return;
    ct_idx = record_call_tree((uintptr_t)ctx, node, CMD_44E920,
                              NODE_HAS_EULER | NODE_HAS_XFM, ctx, SMOOTH_MAX_SKEL);
    if (ct_idx < 0) return;
    xf_idx = save_xf_flags(ctx);
    g_ct_curr[ct_idx].look[0] = g_00a2d580;
    g_ct_curr[ct_idx].look[1] = g_00a2d582;
    g_ct_curr[ct_idx].look[2] = g_00a2d584;
    if (scale) {
        g_ct_curr[ct_idx].has_scale = 1;
        memcpy(g_ct_curr[ct_idx].scale, scale, 8);
    }
    c = push_cmd(CMD_44E920);
    if (c) {
        c->u.e920.ctx = ctx;
        c->u.e920.node = node;
        c->u.e920.mat = mat;
        c->u.e920.ct_idx = (uint16_t)ct_idx;
        c->u.e920.xf_idx = xf_idx;
    }
}

void tfe_smooth_on_44e920_post(void *node)
{
    (void)node;
}

void tfe_smooth_on_44e840_pre(void *node, void *mat)
{
    int ct_idx;
    SmoothCmd *c;
    if (!g_capturing || !node) return;
    ct_idx = record_call_tree(0u, node, CMD_44E840, NODE_HAS_EULER, NULL, 64);
    if (ct_idx < 0) return;
    c = push_cmd(CMD_44E840);
    if (c) {
        c->u.e840.node = node;
        c->u.e840.mat = mat;
        c->u.e840.ct_idx = (uint16_t)ct_idx;
        g_last_xf_ct = ct_idx;
        g_last_xf_is_e710 = 0;
        g_last_xf_stream = -1;
        g_last_xf_root = node;
        g_last_xf_mat = mat;
    }
}

void tfe_smooth_on_44e840_post(void *node)
{
    (void)node;
}

/* Exact traversal matching t_44e710.c (only reads vec10/+0x10 and data stream, never +0x40). */
void tfe_smooth_on_44e710_pre(void *ctx, void *mat)
{
    uint8_t *cp = (uint8_t *)ctx;
    uint8_t *root, *node;
    int16_t *data;
    uint8_t *stk[16];
    int depth = 0;
    int mcount = 0;
    int sidx = -1;
    int ct_idx;
    SmoothCmd *c;

    if (!g_capturing || !cp) return;
    memcpy(&root, cp + 0x04, sizeof(root));
    memcpy(&data, cp + 0x08, sizeof(data));
    if (!root || !data) return;

    ct_idx = record_call_tree((uintptr_t)ctx, root, CMD_44E710, 0u, NULL, 64);
    if (ct_idx < 0) return;

    if (g_streams_curr_n < SMOOTH_MAX_STREAMS) {
        sidx = g_streams_curr_n;
        g_streams_curr[sidx].key = (uintptr_t)ctx;
        g_streams_curr[sidx].count = 0;
    }

    node = root;
    for (;;) {
        for (;;) {
            uint8_t *child, *next, *flags_ptr;
            uint8_t bits = 0;
            memcpy(&next, node + 0x04, sizeof(next));
            memcpy(&child, node + 0x0c, sizeof(child));
            memcpy(&flags_ptr, node + 0x38, sizeof(flags_ptr));
            if (child && depth < 16) stk[depth++] = child;
            if (!child && !next && flags_ptr) bits = flags_ptr[5];
            if (child || next || (bits & 2u)) {
                if (sidx >= 0 && mcount < SMOOTH_MAX_STREAM_M) {
                    memcpy(g_streams_curr[sidx].mats[mcount], data, 32);
                }
                data += 16;
                mcount++;
            }
            node = next;
            if (!node) break;
        }
        if (depth == 0) break;
        node = stk[--depth];
    }

    if (sidx >= 0 && mcount <= SMOOTH_MAX_STREAM_M) {
        g_streams_curr[sidx].count = (uint16_t)mcount;
        g_streams_curr_n++;
    } else {
        sidx = -1;
    }

    c = push_cmd(CMD_44E710);
    if (c) {
        c->u.e710.ctx = ctx;
        c->u.e710.mat = mat;
        c->u.e710.ct_idx = (uint16_t)ct_idx;
        c->u.e710.stream_idx = (int16_t)sidx;
        g_last_xf_ct = ct_idx;
        g_last_xf_is_e710 = 1;
        g_last_xf_stream = sidx;
        g_last_xf_root = root;
        g_last_xf_mat = mat;
    }
}

void tfe_smooth_on_44e710_post(void *ctx)
{
    (void)ctx;
}

static int g_pending_ef30_ct = -1;
static int g_pending_ef30_aim = -1;
static int16_t g_pending_ef30_xf = -1;

void tfe_smooth_on_44ef30_pre(void *ctx)
{
    uint8_t *cp = (uint8_t *)ctx;
    uint8_t *root, *next = NULL;
    g_pending_ef30_ct = -1;
    g_pending_ef30_aim = -1;
    g_pending_ef30_xf = -1;
    if (!g_capturing || !cp) return;
    memcpy(&root, cp + 0x20, sizeof(root));
    if (!root) return;
    /* Capture BOTH f40..f44 AND f48..f4c (upper-body skeletal animation) plus ctx->flags 0x20 bits. */
    g_pending_ef30_ct = record_call_tree((uintptr_t)ctx, root, CMD_44EF30,
                                         NODE_HAS_EULER | NODE_HAS_AIM, ctx, SMOOTH_MAX_SKEL);
    if (g_pending_ef30_ct < 0) return;
    g_pending_ef30_xf = save_xf_flags(ctx);
    memcpy(&next, root + 0x04, sizeof(next));
    if (g_aim_curr_n < SMOOTH_MAX_AIM) {
        int aidx = g_aim_curr_n++;
        AimCmd *ca = &g_aim_curr[aidx];
        int16_t root_f44 = 0;
        memset(ca, 0, sizeof(*ca));
        ca->ctx_key = (uintptr_t)ctx;
        ca->root_key = (uintptr_t)root;
        ca->next_node_key = (uintptr_t)next;
        memcpy(&ca->f0c, cp + 0x0c, 4);
        memcpy(&ca->f10, cp + 0x10, 4);
        memcpy(&ca->f24c, cp + 0x24c, 4);
        memcpy(&ca->w2d2, cp + 0x2d2, 2);
        memcpy(&ca->w2d4, cp + 0x2d4, 2);
        ca->key305 = cp[0x305];
        memcpy(ca->sp, cp + 0x230, 8);
        memcpy(&root_f44, root + 0x44, 2);
        if (ca->f10 != 0 || ca->f0c != 0) {
            ca->eff_root_f44 = (int16_t)(fn_44f870(ca->w2d2 >> 4, root_f44 >> 4, 1) << 4);
        } else {
            ca->eff_root_f44 = root_f44;
        }
        g_pending_ef30_aim = aidx;
    }
}

void tfe_smooth_on_44ef30_post(void *ctx)
{
    uint8_t *cp = (uint8_t *)ctx;
    uint8_t *root, *next = NULL;
    SmoothCmd *c;
    int ct_idx = g_pending_ef30_ct;
    int aidx = g_pending_ef30_aim;
    int16_t xf_idx = g_pending_ef30_xf;
    g_pending_ef30_ct = -1;
    g_pending_ef30_aim = -1;
    g_pending_ef30_xf = -1;

    if (!g_capturing || !cp || ct_idx < 0) return;
    memcpy(&root, cp + 0x20, sizeof(root));
    if (!root) return;
    memcpy(&next, root + 0x04, sizeof(next));

    if (aidx >= 0) {
        AimCmd *ca = &g_aim_curr[aidx];
        ca->post_4c6534 = g_004c6534;
        if (next) {
            memcpy(ca->post_aim, next + 0x48, 6);
        }
    }

    c = push_cmd(CMD_44EF30);
    if (c) {
        c->u.ef30.ctx = ctx;
        c->u.ef30.ct_idx = (uint16_t)ct_idx;
        c->has_extra = (aidx >= 0) ? 1u : 0u;
        c->u.ef30.aim_idx = (aidx >= 0) ? (uint16_t)aidx : 0u;
        c->u.ef30.xf_idx = xf_idx;
    }
}

static const SkelNodePair *find_skel_node(uintptr_t node)
{
    int i;
    for (i = 0; i < g_skel_nodes_n; i++) {
        if (g_skel_nodes[i].node == node) return &g_skel_nodes[i];
    }
    return NULL;
}

void __attribute__((fastcall)) tfe_smooth_44e690_hook(void *node, void *out)
{
    if (g_replaying && g_skel_active && g_skel_alpha < 0.999f) {
        int16_t ma[16], mb[16];
        int16_t *out16 = (int16_t *)out;
        if ((uint8_t *)node == g_00a2d540) {
            if (g_skel_look_has_prev) {
                euler_to_mat_q12(g_skel_look_prev, ma);
                euler_to_mat_q12(g_skel_look_curr, mb);
                lerp_rotmat_q12(ma, mb, g_skel_alpha, out16);
                memset((uint8_t *)out + 18, 0, 14);
                return;
            }
            euler_to_mat_q12(g_skel_look_curr, out16);
            return;
        }
        {
            const SkelNodePair *sp = find_skel_node((uintptr_t)node);
            if (sp) {
                if (sp->has_prev_eul) {
                    float deg = 0.0f;
                    int snapped;
                    if (sp->has_prev_eul_m) memcpy(ma, sp->prev_eul_m, 18);
                    else euler_to_mat_q12(sp->prev_eul, ma);
                    euler_to_mat_q12(sp->curr_eul, mb);
                    snapped = slerp_rotmat_q12_ex(ma, mb, g_skel_alpha, out16, &deg);
                    memset((uint8_t *)out + 18, 0, 14);
                    if (g_skel_is_player && g_trace_this_sub) {
                        if (snapped) {
                            g_diag_bone_snaps++;
                            smooth_diagf("BONE_SNAP(e690) k=%u deg=%.1f prev=(%d,%d,%d) curr=(%d,%d,%d)",
                                         (unsigned)sp->key46, deg,
                                         sp->prev_eul[0], sp->prev_eul[1], sp->prev_eul[2],
                                         sp->curr_eul[0], sp->curr_eul[1], sp->curr_eul[2]);
                        } else if (deg > 55.0f) {
                            g_diag_bone_jumps++;
                            smooth_diagf("BONE_JUMP(e690) k=%u deg=%.1f", (unsigned)sp->key46, deg);
                        }
                    }
                    return;
                }
                if (sp->override_curr_eul) {
                    euler_to_mat_q12(sp->curr_eul, out16);
                    return;
                }
            }
        }
    }
    fn_44e690(node, out);
}

void __attribute__((fastcall)) tfe_smooth_44e6c0_hook(void *node, void *out)
{
    if (g_replaying && (uintptr_t)node == g_replay_aim_node && g_replay_aim_node != 0u) {
        uint8_t *np = (uint8_t *)node;
        memcpy(np + 0x48, &g_replay_aim_f48, 2);
        memcpy(np + 0x4c, &g_replay_aim_f4c, 2);
        g_004c6534 = g_saved_4c6534;
    }
    if (g_replaying && g_skel_active && g_skel_alpha < 0.999f) {
        const SkelNodePair *sp = find_skel_node((uintptr_t)node);
        if (sp && sp->has_prev_aim) {
            int16_t ma[16], mb[16];
            int16_t *out16 = (int16_t *)out;
            float deg = 0.0f;
            int snapped;
            euler_to_mat_q12(sp->prev_aim, ma);
            euler_to_mat_q12(sp->curr_aim, mb);
            snapped = slerp_rotmat_q12_ex(ma, mb, g_skel_alpha, out16, &deg);
            memset((uint8_t *)out + 18, 0, 14);
            if (g_skel_is_player && g_trace_this_sub) {
                if (snapped) {
                    g_diag_bone_snaps++;
                    smooth_diagf("BONE_SNAP(e6c0) k=%u deg=%.1f prev=(%d,%d,%d) curr=(%d,%d,%d)",
                                 (unsigned)sp->key46, deg,
                                 sp->prev_aim[0], sp->prev_aim[1], sp->prev_aim[2],
                                 sp->curr_aim[0], sp->curr_aim[1], sp->curr_aim[2]);
                } else if (deg > 55.0f) {
                    g_diag_bone_jumps++;
                    smooth_diagf("BONE_JUMP(e6c0) k=%u deg=%.1f", (unsigned)sp->key46, deg);
                }
            }
            return;
        }
    }
    fn_44e6c0(node, out);
}

/* --- Draw command capture --- */

void tfe_smooth_record_446e90(void *world, void *node, int32_t state)
{
    SmoothCmd *c;
    int ed_idx = -1;
    if (!g_capturing || !world) return;
    if (g_entdraw_n < SMOOTH_MAX_ENT_DRAW) {
        uint8_t *wp = (uint8_t *)world;
        EntDrawSnap *ed = &g_entdraw[g_entdraw_n];
        ed_idx = g_entdraw_n++;
        ed->world = world;
        memcpy(&ed->pre_flags248, wp + 0x248, 4);
        memcpy(&ed->pre_f2ed, wp + 0x2ed, 1);
        memcpy(&ed->pre_f30f, wp + 0x30f, 1);
        memcpy(&ed->pre_col258, wp + 0x258, 4);
        memcpy(ed->pre_tint, wp + 0xee, sizeof(ed->pre_tint));
    }
    c = push_cmd(CMD_446E90);
    if (c) {
        c->u.d6e90.world = world;
        c->u.d6e90.node = node;
        c->u.d6e90.state = state;
        c->u.d6e90.ed_idx = (int16_t)ed_idx;
    }
}

void tfe_smooth_record_4471b0(void *ctx, void *src, void *tbl)
{
    SmoothCmd *c = push_cmd(CMD_4471B0);
    if (c) {
        c->u.d71b0.ctx = ctx;
        c->u.d71b0.src = src;
        c->u.d71b0.tbl = tbl;
    }
}

void tfe_smooth_record_447450(void *ctx, void *obj, void *ot, uint32_t flags, int32_t arg5)
{
    SmoothCmd *c;
    uint32_t f20 = 0;
    if (!g_capturing || !ctx || !obj) return;
    memcpy(&f20, (const uint8_t *)ctx + 0x20, 4);

    /* Pair immediately preceding t_44e840/t_44e710 with this owning prop ctx! */
    if (g_last_xf_ct >= 0 && g_last_xf_root == obj &&
        (!g_last_xf_is_e710 || g_ct_curr[g_last_xf_ct].owner == (uintptr_t)ctx)) {
        g_ct_curr[g_last_xf_ct].owner = (uintptr_t)ctx;
        if (g_props_curr_n < SMOOTH_MAX_PROPS && is_in_prop_table(ctx)) {
            PropDraw *pd = &g_props_curr[g_props_curr_n++];
            pd->obj = ctx;
            pd->root = obj;
            pd->mat = g_last_xf_mat;
            pd->ot = ot;
            pd->flags = flags;
            pd->arg5 = arg5;
            pd->ctx_f20 = f20;
            pd->ct_idx = (uint16_t)g_last_xf_ct;
            pd->is_e710 = (uint8_t)g_last_xf_is_e710;
            pd->stream_idx = (int16_t)g_last_xf_stream;
            pd->gw = (int16_t)g_00535854;
            pd->gh = (int16_t)g_00535850;
        }
    }
    g_last_xf_ct = -1;

    c = push_cmd(CMD_447450);
    if (c) {
        c->u.d7450.ctx = ctx;
        c->u.d7450.obj = obj;
        c->u.d7450.ot = ot;
        c->u.d7450.flags = flags;
        c->u.d7450.arg5 = arg5;
        c->u.d7450.ctx_f20 = f20;
    }
}

void tfe_smooth_record_4485e0(void *self)
{
    SmoothCmd *c;
    if (!g_capturing || !self) return;
    c = push_cmd(CMD_4485E0);
    if (c) c->u.d85e0.self = self;
}

void tfe_smooth_record_44b650(void *self, void *arg2, void *arg3)
{
    uint8_t *sp = (uint8_t *)self;
    SmoothCmd *c;
    int i, found = 0;
    if (!g_capturing || !sp) return;
    for (i = 0; i < g_ents_curr_n; i++) {
        if (g_ents_curr[i].key == (uintptr_t)sp) { found = 1; break; }
    }
    if (!found && g_ents_curr_n < SMOOTH_MAX_ENTS) {
        EntShadowSnap *es = &g_ents_curr[g_ents_curr_n++];
        memset(es, 0, sizeof(*es));
        es->key = (uintptr_t)sp;
        memcpy(&es->f200, sp + 0x200, 4);
        memcpy(&es->f208, sp + 0x208, 4);
        memcpy(&es->f29c, sp + 0x29c, 2);
        memcpy(&es->f29e, sp + 0x29e, 2);
        memcpy(&es->f2b6, sp + 0x2b6, 2);
        memcpy(&es->f2a8, sp + 0x2a8, 2);
    }
    c = push_cmd(CMD_44B650);
    if (c) {
        c->u.db650.self = self;
        c->u.db650.arg3 = arg3;
        if (arg2) {
            c->has_extra = 1;
            memcpy(c->u.db650.arg2, arg2, 16);
        }
    }
}

/* --- Flying bullets & 3D VFX capture --- */

static uint8_t *get_node_quad_uv(uint8_t *node)
{
    uint8_t *mesh, *quads;
    if (!node) return NULL;
    memcpy(&mesh, node + 0x38, sizeof(mesh));
    if (!mesh || mesh[1] == 0u) return NULL;
    memcpy(&quads, mesh + 0x18, sizeof(quads));
    return quads ? (quads + 4) : NULL;
}

int tfe_smooth_on_425720(void *self, int32_t ot_base, int32_t rgb_code, int32_t use_shade)
{
    uint8_t *sp = (uint8_t *)self;
    uint8_t *p0e, *node, *next;
    VfxMeshSnap *vm;
    SmoothCmd *c;
    if (!g_capturing || g_reemit_depth > 0 || g_overflow || !sp) return 0;
    if (g_vm_curr_n >= SMOOTH_MAX_VFX_MESH) { g_overflow = 1; g_ovf_reason = "vm"; return 0; }
    memcpy(&p0e, sp + 0x10, sizeof(p0e));
    if (!p0e) return 0;
    memcpy(&node, p0e + 4, sizeof(node));
    if (!node) return 0;

    vm = &g_vm_curr[g_vm_curr_n];
    memset(vm, 0, sizeof(*vm));
    vm->owner = g_cur_vfx_rec ? g_cur_vfx_rec : (uintptr_t)sp;
    memcpy(&vm->cls, sp + 0, 2);
    vm->p0e = (uintptr_t)p0e;
    memcpy(vm->rec, sp, 0x48);
    vm->ot_base = ot_base;
    vm->rgb_code = (uint32_t)rgb_code;
    vm->use_shade = use_shade;
    vm->uv0_ptr = get_node_quad_uv(node);
    if (vm->uv0_ptr) memcpy(vm->uv0, vm->uv0_ptr, 14);
    memcpy(&next, node + 4, sizeof(next));
    if (next) {
        vm->next_node = next;
        memcpy(vm->next_f10, next + 0x10, 6);
        memcpy(vm->next_f40, next + 0x40, 6);
        vm->uv1_ptr = get_node_quad_uv(next);
        if (vm->uv1_ptr) memcpy(vm->uv1, vm->uv1_ptr, 14);
    }

    c = push_cmd(CMD_425720);
    if (!c) return 0;
    c->u.idx = (uint16_t)g_vm_curr_n++;
    return 1;
}

void tfe_smooth_on_422d50(void *self)
{
    uint8_t *sp = (uint8_t *)self;
    VfxXfSnap *vx;
    SmoothCmd *c;
    if (!g_capturing || g_reemit_depth > 0 || g_overflow || !sp) return;
    if (g_vx_curr_n >= SMOOTH_MAX_VFX_XF) { g_gte_from_422d50 = 0; return; }
    vx = &g_vx_curr[g_vx_curr_n];
    vx->owner = g_cur_vfx_rec ? g_cur_vfx_rec : (uintptr_t)sp;
    vx->opcode = g_cur_vfx_op;
    vx->occ = 0;
    memcpy(vx->pos, sp + 0x14, 6);
    memcpy(vx->rot, sp + 0x1c, 6);
    c = push_cmd(CMD_422D50);
    if (!c) return;
    c->u.idx = (uint16_t)g_vx_curr_n++;
    g_gte_from_422d50 = 1;
}

static int gte_matches_cam(void)
{
    int32_t tx, ty, tz;
    if (memcmp(g_00546bd8, g_00a5c680, 18) != 0) return 0;
    memcpy(&tx, g_00a5c680 + 20, 4);
    memcpy(&ty, g_00a5c680 + 24, 4);
    memcpy(&tz, g_00a5c680 + 28, 4);
    return (g_00546c38 == tx && g_00546c3c == ty && g_00546c40 == tz);
}

int tfe_smooth_on_425880(const void *a1, const void *a2, const void *a3, const void *a4,
                         int32_t a5, int32_t a6, int32_t a7, int16_t a8, int16_t a9, int32_t a10)
{
    VfxQuadSnap *vq;
    SmoothCmd *c;
    int uses_cam;
    if (!g_capturing || g_reemit_depth > 0 || g_overflow) return 0;
    uses_cam = gte_matches_cam();
    if (!uses_cam && !g_gte_from_422d50) return 0;
    if (g_vq_curr_n >= SMOOTH_MAX_VFX_QUAD) return 0;
    vq = &g_vq_curr[g_vq_curr_n];
    vq->owner = g_cur_vfx_rec;
    vq->opcode = g_cur_vfx_op;
    vq->occ = 0;
    vq->uses_cam = (uint8_t)(uses_cam ? 1u : 0u);
    memcpy(vq->v[0], a1, 8);
    memcpy(vq->v[1], a2, 8);
    memcpy(vq->v[2], a3, 8);
    memcpy(vq->v[3], a4, 8);
    vq->a5 = a5; vq->a6 = a6; vq->a7 = a7;
    vq->a8 = a8; vq->a9 = a9; vq->a10 = a10;
    c = push_cmd(CMD_425880);
    if (!c) return 0;
    c->u.idx = (uint16_t)g_vq_curr_n++;
    return 1;
}

int tfe_smooth_on_427a40(int32_t ot, int32_t a, int32_t s1, int32_t s2, const void *s3)
{
    VfxRingSnap *vr;
    SmoothCmd *c;
    int uses_cam;
    if (!g_capturing || g_reemit_depth > 0 || g_overflow) return 0;
    uses_cam = gte_matches_cam();
    if (!uses_cam && !g_gte_from_422d50) return 0;
    if (g_vr_curr_n >= SMOOTH_MAX_VFX_RING) return 0;
    vr = &g_vr_curr[g_vr_curr_n];
    vr->ot = ot; vr->a = a; vr->s1 = s1; vr->s2 = s2;
    vr->uses_cam = (uint8_t)(uses_cam ? 1u : 0u);
    vr->has_s3 = s3 ? 1u : 0u;
    if (s3) memcpy(vr->s3, s3, 12);
    c = push_cmd(CMD_427A40);
    if (!c) return 0;
    c->u.idx = (uint16_t)g_vr_curr_n++;
    return 1;
}

/* --- Non-reemitted OT packet capture (2D HUD, fades, menus, debris) --- */

static uint8_t prim_info(uint8_t code, uint8_t ref_off[4], uint8_t *nrefs)
{
    *nrefs = 0;
    switch (code & 0xfcu) {
    case 0x20: ref_off[0]=0x08; ref_off[1]=0x0c; ref_off[2]=0x10; *nrefs=3; return 20;
    case 0x28: ref_off[0]=0x08; ref_off[1]=0x0c; ref_off[2]=0x10; ref_off[3]=0x14; *nrefs=4; return 24;
    case 0x24: ref_off[0]=0x08; ref_off[1]=0x10; ref_off[2]=0x18; *nrefs=3; return 32;
    case 0x2c: ref_off[0]=0x08; ref_off[1]=0x10; ref_off[2]=0x18; ref_off[3]=0x20; *nrefs=4; return 40;
    case 0x30: ref_off[0]=0x08; ref_off[1]=0x10; ref_off[2]=0x18; *nrefs=3; return 28;
    case 0x38: ref_off[0]=0x08; ref_off[1]=0x10; ref_off[2]=0x18; ref_off[3]=0x20; *nrefs=4; return 36;
    case 0x34: ref_off[0]=0x08; ref_off[1]=0x14; ref_off[2]=0x20; *nrefs=3; return 40;
    case 0x3c: ref_off[0]=0x08; ref_off[1]=0x14; ref_off[2]=0x20; ref_off[3]=0x2c; *nrefs=4; return 52;
    case 0x40: ref_off[0]=0x08; ref_off[1]=0x0c; *nrefs=2; return 16;
    case 0x60: return 16;
    case 0x64: return 20;
    case 0x74: return 16;
    case 0x7c: return 16;
    case 0x80: return 12;
    default:   return 0;
    }
}

void tfe_smooth_record_prim(void *head, void *prim)
{
    uint8_t *pp = (uint8_t *)prim;
    uintptr_t h = (uintptr_t)head;
    uintptr_t pbase = (uintptr_t)g_panel;
    uint8_t ref_off[4];
    uint8_t nrefs = 0;
    uint8_t sz;
    SavedPrim *sp;
    SmoothCmd *c;
    uint8_t j;

    if (!g_capturing || g_reemit_depth > 0 || g_overflow || !pp || !g_panel) return;
    if (h < pbase + SMOOTH_PANEL_OT_LO || h > pbase + SMOOTH_PANEL_OT_HI) return;

    sz = prim_info(pp[7], ref_off, &nrefs);
    if (sz == 0u) return;
    if (g_prims_n >= SMOOTH_MAX_PRIMS) {
        g_overflow = 1;
        g_ovf_reason = "prims";
        return;
    }

    sp = &g_prims[g_prims_n];
    memset(sp, 0, sizeof(*sp));
    sp->head = head;
    sp->size = sz;
    memcpy(sp->bytes, pp, sz);

    {
        uintptr_t vbase = (uintptr_t)g_00546c50;
        uintptr_t vcur = (uintptr_t)g_005d9410;
        uintptr_t vmax = vbase + (size_t)SMOOTH_MAX_VVERTS * sizeof(VVert40);
        if (vcur > vmax) vcur = vmax;
        for (j = 0; j < nrefs; j++) {
            uint32_t handle;
            uintptr_t va;
            memcpy(&handle, pp + ref_off[j], 4);
            va = (uintptr_t)(handle ^ 0xa5a5a5a5u);
            if (va >= vbase && va < vcur && ((va - vbase) % sizeof(VVert40)) == 0u) {
                sp->ref_off[sp->nrefs] = ref_off[j];
                memcpy(&sp->verts[sp->nrefs], (const void *)va, sizeof(VVert40));
                sp->nrefs++;
            }
        }
    }

    c = push_cmd(CMD_PRIM);
    if (c) {
        c->u.prim_idx = (uint32_t)g_prims_n++;
    }
}

/* --- Sub-frame replay --- */

static void apply_camera(float alpha)
{
    int k;
    int32_t dp, max_da = 0;
    memcpy(g_00a5c660, g_cam_curr_raw, SMOOTH_CAM_BYTES);
    dp = iabs32(g_cam_curr_base[0] - g_cam_prev_base[0]) +
         iabs32(g_cam_curr_base[1] - g_cam_prev_base[1]) +
         iabs32(g_cam_curr_base[2] - g_cam_prev_base[2]);
    for (k = 0; k < 3; k++) {
        int32_t d = ((int32_t)g_cam_curr_ang[k] - (int32_t)g_cam_prev_ang[k]) & 0xfff;
        if (d >= 2048) d -= 4096;
        if (iabs32(d) > max_da) max_da = iabs32(d);
    }
    g_cam_snapped = (dp > SMOOTH_SNAP_CAM_POS || max_da > SMOOTH_SNAP_CAM_ANG) ? 1 : 0;
    if (g_cam_snapped && g_trace_this_sub) {
        g_diag_cam_snaps++;
        smooth_diagf("CAM_SNAP dp=%d max_da=%d pos=(%d,%d,%d)->(%d,%d,%d) ang=(%d,%d,%d)->(%d,%d,%d)",
                     dp, max_da,
                     g_cam_prev_base[0], g_cam_prev_base[1], g_cam_prev_base[2],
                     g_cam_curr_base[0], g_cam_curr_base[1], g_cam_curr_base[2],
                     g_cam_prev_ang[0], g_cam_prev_ang[1], g_cam_prev_ang[2],
                     g_cam_curr_ang[0], g_cam_curr_ang[1], g_cam_curr_ang[2]);
    }
    if (!g_cam_snapped && alpha < 0.999f) {
        int16_t b[3], a[3];
        for (k = 0; k < 3; k++) {
            b[k] = lerp_i16(g_cam_prev_base[k], g_cam_curr_base[k], alpha);
            a[k] = lerp_ang12(g_cam_prev_ang[k], g_cam_curr_ang[k], alpha);
        }
        memcpy(g_00a5c660 + 0x00, b, 6);
        memcpy(g_00a5c660 + 0x08, a, 6);
        fn_44fae0(g_00a5c660);
        fn_453120(g_00a5c660);
        g_00a2f0c0 = (int32_t)b[0] / 512;
        g_00a2f0c4 = -((int32_t)b[2] / 512);
    }
}

static void apply_call_tree(int ct_idx, float alpha, int *out_prev_idx)
{
    const CallTree *ct = &g_ct_curr[ct_idx];
    const CallTree *pt = NULL;
    int pidx = -1;
    uint16_t i;

    if (alpha < 0.999f) {
        pidx = ct_find_prev(ct->owner, ct->root, ct->kind, ct->occ);
        if (pidx >= 0 && g_ct_prev[pidx].count == ct->count) {
            pt = &g_ct_prev[pidx];
        }
    }
    if (out_prev_idx) *out_prev_idx = pidx;

    for (i = 0; i < ct->count; i++) {
        const CallNode *cn = &g_cn_curr[ct->start + i];
        const CallNode *pn = (pt && g_cn_prev[pt->start + i].node == cn->node)
                                 ? &g_cn_prev[pt->start + i] : NULL;
        uint8_t *np = (uint8_t *)cn->node;
        int do_lerp = 0;

        backup_node(cn->node, ct->flags);

        if (pn) {
            int32_t dp = iabs32(cn->vec10[0] - pn->vec10[0]) +
                         iabs32(cn->vec10[1] - pn->vec10[1]) +
                         iabs32(cn->vec10[2] - pn->vec10[2]);
            if (dp <= SMOOTH_SNAP_NODE) {
                int16_t v[3];
                int k;
                for (k = 0; k < 3; k++) v[k] = lerp_i16(pn->vec10[k], cn->vec10[k], alpha);
                memcpy(np + 0x10, v, 6);
                if (ct->flags & NODE_HAS_EULER) {
                    if (pt->flags & NODE_HAS_EULER) {
                        int16_t e[3];
                        for (k = 0; k < 3; k++) e[k] = lerp_ang16(pn->euler[k], cn->euler[k], alpha);
                        memcpy(np + 0x40, e, 6);
                    } else {
                        memcpy(np + 0x40, cn->euler, 6);
                    }
                }
                if (ct->flags & NODE_HAS_AIM) {
                    if (pt->flags & NODE_HAS_AIM) {
                        int16_t a[3];
                        for (k = 0; k < 3; k++) a[k] = lerp_ang16(pn->aim[k], cn->aim[k], alpha);
                        memcpy(np + 0x48, a, 6);
                    } else {
                        memcpy(np + 0x48, cn->aim, 6);
                    }
                }
                if (cn->nflags & CN_FLAG_IN_XF) {
                    if (pn->nflags & CN_FLAG_IN_XF) {
                        int16_t m[9];
                        lerp_rotmat_q12(pn->in_xf_m, cn->in_xf_m, alpha, m);
                        memcpy(np + 0x18, m, 18);
                    } else {
                        memcpy(np + 0x18, cn->in_xf_m, 18);
                    }
                }
                do_lerp = 1;
            }
        }
        if (!do_lerp) {
            memcpy(np + 0x10, cn->vec10, 6);
            if (ct->flags & NODE_HAS_EULER) memcpy(np + 0x40, cn->euler, 6);
            if (ct->flags & NODE_HAS_AIM) memcpy(np + 0x48, cn->aim, 6);
            if (cn->nflags & CN_FLAG_IN_XF) memcpy(np + 0x18, cn->in_xf_m, 18);
        }
    }
}

static void apply_prev_call_tree_verbatim(int pt_idx)
{
    const CallTree *pt = &g_ct_prev[pt_idx];
    uint16_t i;
    for (i = 0; i < pt->count; i++) {
        const CallNode *pn = &g_cn_prev[pt->start + i];
        uint8_t *np = (uint8_t *)pn->node;
        backup_node(pn->node, pt->flags);
        memcpy(np + 0x10, pn->vec10, 6);
        if (pt->flags & NODE_HAS_EULER) memcpy(np + 0x40, pn->euler, 6);
        if (pt->flags & NODE_HAS_AIM) memcpy(np + 0x48, pn->aim, 6);
        if (pn->nflags & CN_FLAG_IN_XF) memcpy(np + 0x18, pn->in_xf_m, 18);
    }
}

static void replay_world(float alpha)
{
    int i, j;
    int un = 0, wn = 0;
    int add_prev = (alpha < 0.999f && !g_cam_snapped) ? 1 : 0;
    if (!g_world_ok) return;

    for (i = 0; i < g_vis_curr_n && un < SMOOTH_MAX_VIS_CELLS; i++) {
        g_00a2da60[un] = g_vis_curr[i].cell;
        g_00a2dc00[un] = g_vis_curr[i].amb;
        g_00a2dda0[un] = g_vis_curr[i].col_mask;
        un++;
    }
    if (add_prev) {
        for (i = 0; i < g_vis_prev_n && un < SMOOTH_MAX_VIS_CELLS; i++) {
            uint16_t cell = g_vis_prev[i].cell;
            int dup = 0;
            for (j = 0; j < g_vis_curr_n; j++) {
                if (g_vis_curr[j].cell == cell) { dup = 1; break; }
            }
            if (!dup) {
                g_00a2da60[un] = cell;
                g_00a2dc00[un] = g_vis_prev[i].amb;
                g_00a2dda0[un] = g_vis_prev[i].col_mask;
                un++;
            }
        }
    }
    g_004c6498 = un;

    for (i = 0; i < g_wat_curr_n && wn < SMOOTH_MAX_WATER; i++) {
        g_00a2f0e0[wn * 2] = g_wat_curr[i].a;
        g_00a2f0e0[wn * 2 + 1] = g_wat_curr[i].b;
        wn++;
    }
    if (add_prev) {
        for (i = 0; i < g_wat_prev_n && wn < SMOOTH_MAX_WATER; i++) {
            int dup = 0;
            for (j = 0; j < g_wat_curr_n; j++) {
                if (g_wat_curr[j].a == g_wat_prev[i].a && g_wat_curr[j].b == g_wat_prev[i].b) {
                    dup = 1; break;
                }
            }
            if (!dup) {
                g_00a2f0e0[wn * 2] = g_wat_prev[i].a;
                g_00a2f0e0[wn * 2 + 1] = g_wat_prev[i].b;
                wn++;
            }
        }
    }
    g_00a2f0c8 = wn;
    g_00a36628 = g_wat_h_curr;
    if (wn > 0 && g_wat_curr_n == 0) g_00a36628 = g_wat_h_prev;

    g_00a2da58 = 0;
    fn_4585e0(g_00a5c680);
    fn_458630(g_00a5c680);
    if (alpha < 0.999f && g_world_prev_ok) {
        g_00a36620 = lerp_i32(g_w1_prev_before, g_w1_before, alpha);
        g_00a36624 = lerp_i32(g_w2_prev_before, g_w2_before, alpha);
    } else {
        g_00a36620 = g_w1_before;
        g_00a36624 = g_w2_before;
    }
    fn_439530();
    g_00a36620 = g_w1_after;
    g_00a36624 = g_w2_after;

    fn_43af40();
    fn_43af90();
    fn_43afb0();
    fn_43afd0();
    fn_43aff0();

    g_004c6498 = g_vis_curr_n;
    for (i = 0; i < g_vis_curr_n; i++) {
        g_00a2da60[i] = g_vis_curr[i].cell;
        g_00a2dc00[i] = g_vis_curr[i].amb;
        g_00a2dda0[i] = g_vis_curr[i].col_mask;
    }
    g_00a2f0c8 = g_wat_curr_n;
    for (i = 0; i < g_wat_curr_n; i++) {
        g_00a2f0e0[i * 2] = g_wat_curr[i].a;
        g_00a2f0e0[i * 2 + 1] = g_wat_curr[i].b;
    }
    g_00a36628 = g_wat_h_curr;
}

static void apply_shadow_ents(float alpha)
{
    int i, j;
    for (i = 0; i < g_ents_curr_n; i++) {
        EntShadowSnap *ce = &g_ents_curr[i];
        uint8_t *ep = (uint8_t *)ce->key;
        int pidx = -1;
        if (!ce->backed) {
            memcpy(&ce->end_f200, ep + 0x200, 4);
            memcpy(&ce->end_f208, ep + 0x208, 4);
            memcpy(&ce->end_f29c, ep + 0x29c, 2);
            memcpy(&ce->end_f29e, ep + 0x29e, 2);
            memcpy(&ce->end_f2b6, ep + 0x2b6, 2);
            memcpy(&ce->end_f2a8, ep + 0x2a8, 2);
            ce->backed = 1;
        }
        if (alpha < 0.999f) {
            for (j = 0; j < g_ents_prev_n; j++) {
                if (g_ents_prev[j].key == ce->key) { pidx = j; break; }
            }
        }
        if (pidx >= 0) {
            const EntShadowSnap *pe = &g_ents_prev[pidx];
            int32_t dp = iabs32((ce->f200 >> 8) - (pe->f200 >> 8)) +
                         iabs32((ce->f208 >> 8) - (pe->f208 >> 8));
            if (dp <= SMOOTH_SNAP_NODE) {
                int32_t f200 = lerp_i32(pe->f200, ce->f200, alpha);
                int32_t f208 = lerp_i32(pe->f208, ce->f208, alpha);
                int16_t f29c = lerp_i16(pe->f29c, ce->f29c, alpha);
                int16_t f29e = lerp_i16(pe->f29e, ce->f29e, alpha);
                int16_t f2b6 = lerp_i16(pe->f2b6, ce->f2b6, alpha);
                int16_t f2a8 = lerp_i16(pe->f2a8, ce->f2a8, alpha);
                memcpy(ep + 0x200, &f200, 4);
                memcpy(ep + 0x208, &f208, 4);
                memcpy(ep + 0x29c, &f29c, 2);
                memcpy(ep + 0x29e, &f29e, 2);
                memcpy(ep + 0x2b6, &f2b6, 2);
                memcpy(ep + 0x2a8, &f2a8, 2);
                continue;
            }
        }
        memcpy(ep + 0x200, &ce->f200, 4);
        memcpy(ep + 0x208, &ce->f208, 4);
        memcpy(ep + 0x29c, &ce->f29c, 2);
        memcpy(ep + 0x29e, &ce->f29e, 2);
        memcpy(ep + 0x2b6, &ce->f2b6, 2);
        memcpy(ep + 0x2a8, &ce->f2a8, 2);
    }
}

static void replay_prev_only_props(float alpha, int32_t *cur_gw, int32_t *cur_gh)
{
    int i, j;
    if (alpha >= 0.999f || g_cam_snapped || !g_prev_panel || !g_panel) return;
    for (i = 0; i < g_props_prev_n; i++) {
        const PropDraw *pp = &g_props_prev[i];
        uint8_t *op = (uint8_t *)pp->obj;
        uint32_t f2c;
        void *cur_sub;
        void *ot;
        int seen = 0;

        if (pp->mat != (void *)g_00a5c680) continue;
        if (g_00a2d7e0 >= 0x240 || g_00a2d7e4 >= 0x2d0) break;
        for (j = 0; j < g_props_curr_n; j++) {
            if (g_props_curr[j].obj == pp->obj) { seen = 1; break; }
        }
        if (seen) continue;
        if (!is_in_prop_table(pp->obj)) continue;
        memcpy(&f2c, op + 0x2c, 4);
        if ((f2c & 1u) == 0u || op[0x30] == 0xffu) continue;
        memcpy(&cur_sub, op + 4, sizeof(cur_sub));
        if (cur_sub != pp->root) continue;

        ot = pp->ot;
        {
            uintptr_t ou = (uintptr_t)ot;
            uintptr_t pu = (uintptr_t)g_prev_panel;
            if (ou >= pu && ou < pu + SMOOTH_PANEL_SZ) {
                ot = g_panel + (ou - pu);
            }
        }

        if ((int32_t)pp->gw != *cur_gw || (int32_t)pp->gh != *cur_gh) {
            *cur_gw = pp->gw;
            *cur_gh = pp->gh;
            fn_458ac0(*cur_gw, *cur_gh);
        }
        apply_prev_call_tree_verbatim(pp->ct_idx);
        if (pp->is_e710) {
            void *cur_data = NULL;
            memcpy(&cur_data, op + 8, sizeof(cur_data));
            if (!cur_data) continue;
            if (pp->stream_idx >= 0) {
                int16_t *tmp_ptr = &g_streams_prev[pp->stream_idx].mats[0][0];
                memcpy(op + 8, &tmp_ptr, sizeof(tmp_ptr));
                tfe_orig_44e710(pp->obj, pp->mat);
                memcpy(op + 8, &cur_data, sizeof(cur_data));
            } else {
                tfe_orig_44e710(pp->obj, pp->mat);
            }
        } else {
            tfe_orig_44e840(pp->root, pp->mat);
        }
        backup_u32(op + 0x20);
        memcpy(op + 0x20, &pp->ctx_f20, 4);
        tfe_orig_447450(pp->obj, pp->root, ot, pp->flags, pp->arg5);
    }
}

static void replay_vfx_mesh(int idx, float alpha)
{
    const VfxMeshSnap *cm = &g_vm_curr[idx];
    const VfxMeshSnap *pm = NULL;
    uint8_t tmp_rec[0x48];
    uint8_t save_uv0[14], save_uv1[14];
    int16_t save_f10[3], save_f40[3];
    uint32_t rgb = cm->rgb_code;
    int i, k;

    memcpy(tmp_rec, cm->rec, 0x48);
    if (alpha < 0.999f) {
        for (i = 0; i < g_vm_prev_n; i++) {
            if (g_vm_prev[i].owner == cm->owner &&
                g_vm_prev[i].cls == cm->cls &&
                g_vm_prev[i].p0e == cm->p0e &&
                g_vm_prev[i].occ == cm->occ) {
                pm = &g_vm_prev[i];
                break;
            }
        }
    }
    if (pm) {
        int16_t cp[3], pp[3], lp[3];
        memcpy(cp, cm->rec + 0x14, 6);
        memcpy(pp, pm->rec + 0x14, 6);
        if (iabs32(cp[0] - pp[0]) + iabs32(cp[1] - pp[1]) + iabs32(cp[2] - pp[2]) <= SMOOTH_SNAP_VFX) {
            int16_t cr[3], pr[3], lr[3];
            int16_t cs[3], ps[3], ls[3];
            for (k = 0; k < 3; k++) lp[k] = lerp_i16(pp[k], cp[k], alpha);
            memcpy(tmp_rec + 0x14, lp, 6);
            memcpy(cr, cm->rec + 0x1c, 6);
            memcpy(pr, pm->rec + 0x1c, 6);
            for (k = 0; k < 3; k++) lr[k] = lerp_ang12(pr[k], cr[k], alpha);
            memcpy(tmp_rec + 0x1c, lr, 6);
            memcpy(cs, cm->rec + 0x2c, 6);
            memcpy(ps, pm->rec + 0x2c, 6);
            for (k = 0; k < 3; k++) ls[k] = lerp_i16(ps[k], cs[k], alpha);
            memcpy(tmp_rec + 0x2c, ls, 6);
            rgb = lerp_rgb24(pm->rgb_code, cm->rgb_code, alpha);
        } else {
            pm = NULL;
        }
    }
    /* Keep t_451480 billboard projectiles facing the interpolated camera yaw. */
    {
        uintptr_t base_end = (uintptr_t)g_00a2d338;
        if (alpha < 0.999f && cm->owner <= base_end && (base_end - cm->owner) < 64u * 0x48u) {
            uint16_t fl;
            memcpy(&fl, cm->rec + 2, 2);
            if (fl & 4u) {
                int16_t cam_yaw, rb;
                memcpy(&cam_yaw, g_00a5c660 + 0x0a, 2);
                rb = (int16_t)(0x400 - cam_yaw);
                memcpy(tmp_rec + 0x1e, &rb, 2);
            }
        }
    }

    if (cm->uv0_ptr) {
        memcpy(save_uv0, cm->uv0_ptr, 14);
        memcpy(cm->uv0_ptr, cm->uv0, 14);
    }
    if (cm->next_node) {
        memcpy(save_f10, cm->next_node + 0x10, 6);
        memcpy(save_f40, cm->next_node + 0x40, 6);
        if (pm && pm->next_node == cm->next_node) {
            int16_t nf10[3], nf40[3];
            for (k = 0; k < 3; k++) {
                nf10[k] = lerp_i16(pm->next_f10[k], cm->next_f10[k], alpha);
                nf40[k] = lerp_ang16(pm->next_f40[k], cm->next_f40[k], alpha);
            }
            memcpy(cm->next_node + 0x10, nf10, 6);
            memcpy(cm->next_node + 0x40, nf40, 6);
        } else {
            memcpy(cm->next_node + 0x10, cm->next_f10, 6);
            memcpy(cm->next_node + 0x40, cm->next_f40, 6);
        }
        if (cm->uv1_ptr) {
            memcpy(save_uv1, cm->uv1_ptr, 14);
            memcpy(cm->uv1_ptr, cm->uv1, 14);
        }
    }

    tfe_orig_425720(tmp_rec, cm->ot_base, (int32_t)rgb, cm->use_shade);

    if (cm->next_node) {
        if (cm->uv1_ptr) memcpy(cm->uv1_ptr, save_uv1, 14);
        memcpy(cm->next_node + 0x10, save_f10, 6);
        memcpy(cm->next_node + 0x40, save_f40, 6);
    }
    if (cm->uv0_ptr) {
        memcpy(cm->uv0_ptr, save_uv0, 14);
    }
}

static void replay_vfx_xf(int idx, float alpha)
{
    const VfxXfSnap *cx = &g_vx_curr[idx];
    uint8_t tmp[0x28];
    int i, k;
    memset(tmp, 0, sizeof(tmp));
    memcpy(tmp + 0x14, cx->pos, 6);
    memcpy(tmp + 0x1c, cx->rot, 6);
    if (alpha < 0.999f && cx->owner != 0u) {
        for (i = 0; i < g_vx_prev_n; i++) {
            if (g_vx_prev[i].owner == cx->owner &&
                g_vx_prev[i].opcode == cx->opcode &&
                g_vx_prev[i].occ == cx->occ) {
                const VfxXfSnap *px = &g_vx_prev[i];
                if (iabs32(cx->pos[0] - px->pos[0]) +
                    iabs32(cx->pos[1] - px->pos[1]) +
                    iabs32(cx->pos[2] - px->pos[2]) <= SMOOTH_SNAP_VFX) {
                    int16_t lp[3], lr[3];
                    for (k = 0; k < 3; k++) {
                        lp[k] = lerp_i16(px->pos[k], cx->pos[k], alpha);
                        lr[k] = lerp_ang12(px->rot[k], cx->rot[k], alpha);
                    }
                    memcpy(tmp + 0x14, lp, 6);
                    memcpy(tmp + 0x1c, lr, 6);
                }
                break;
            }
        }
    }
    tfe_orig_422d50(tmp);
}

static void replay_vfx_quad(int idx, float alpha)
{
    const VfxQuadSnap *cq = &g_vq_curr[idx];
    int16_t v[4][4];
    int i, c, k;
    memcpy(v, cq->v, sizeof(v));
    if (alpha < 0.999f && cq->owner != 0u) {
        for (i = 0; i < g_vq_prev_n; i++) {
            if (g_vq_prev[i].owner == cq->owner &&
                g_vq_prev[i].opcode == cq->opcode &&
                g_vq_prev[i].occ == cq->occ &&
                g_vq_prev[i].uses_cam == cq->uses_cam) {
                const VfxQuadSnap *pq = &g_vq_prev[i];
                int ok = 1;
                for (c = 0; c < 4; c++) {
                    if (iabs32(cq->v[c][0] - pq->v[c][0]) +
                        iabs32(cq->v[c][1] - pq->v[c][1]) +
                        iabs32(cq->v[c][2] - pq->v[c][2]) > SMOOTH_SNAP_VFX) {
                        ok = 0; break;
                    }
                }
                if (ok) {
                    for (c = 0; c < 4; c++) {
                        for (k = 0; k < 3; k++) {
                            v[c][k] = lerp_i16(pq->v[c][k], cq->v[c][k], alpha);
                        }
                    }
                }
                break;
            }
        }
    }
    if (cq->uses_cam) {
        fn_4585e0(g_00a5c680);
        fn_458630(g_00a5c680);
    }
    tfe_orig_425880(v[0], v[1], v[2], v[3], cq->a5, cq->a6, cq->a7, cq->a8, cq->a9, cq->a10);
}

static void replay_weather(float alpha)
{
    int i, k;
    uint8_t *base;
    if (!g_weather_curr_valid) return;
    base = (uint8_t *)g_00a2e0c8;
    if (alpha < 0.999f && g_weather_prev_valid) {
        g_00a2e0c6 = lerp_ang16(g_weather_ang_prev, g_weather_ang_curr, alpha);
        for (i = 0; i < 256; i++) {
            uint8_t *rec = base + i * 16;
            if (g_weather_curr[i].cell != -1 && g_weather_prev[i].cell == g_weather_curr[i].cell) {
                int16_t lp[3];
                if (iabs32(g_weather_curr[i].pos[0] - g_weather_prev[i].pos[0]) +
                    iabs32(g_weather_curr[i].pos[1] - g_weather_prev[i].pos[1]) +
                    iabs32(g_weather_curr[i].pos[2] - g_weather_prev[i].pos[2]) <= SMOOTH_SNAP_NODE) {
                    for (k = 0; k < 3; k++) {
                        lp[k] = lerp_i16(g_weather_prev[i].pos[k], g_weather_curr[i].pos[k], alpha);
                    }
                    memcpy(rec, lp, 6);
                } else {
                    memcpy(rec, g_weather_curr[i].pos, 6);
                }
            }
        }
    }
    fn_42bad0();
    g_00a2e0c6 = g_weather_ang_curr;
    for (i = 0; i < 256; i++) {
        memcpy(base + i * 16, g_weather_curr[i].pos, 6);
    }
}

static void restore_curr_state(void)
{
    int i;
    for (i = 0; i < g_bk_nodes_n; i++) {
        const BackupNode *bn = &g_bk_nodes[i];
        uint8_t *np = (uint8_t *)bn->node;
        memcpy(np + 0x10, bn->vec10, 6);
        memcpy(np + 0x18, bn->xf, 32);
        if (bn->flags & NODE_HAS_EULER) memcpy(np + 0x40, bn->euler, 6);
        if (bn->flags & NODE_HAS_AIM) memcpy(np + 0x48, bn->aim, 6);
    }
    for (i = 0; i < g_bk_entdraw_n; i++) {
        const BackupEntDraw *be = &g_bk_entdraw[i];
        uint8_t *wp = (uint8_t *)be->world;
        memcpy(wp + 0x2ed, &be->f2ed, 1);
        memcpy(wp + 0x30f, &be->f30f, 1);
        memcpy(wp + 0x258, &be->col258, 4);
        memcpy(wp + 0xee, be->tint, sizeof(be->tint));
    }
    for (i = 0; i < g_bk_u32_n; i++) {
        memcpy(g_bk_u32[i].addr, &g_bk_u32[i].val, 4);
    }
    for (i = 0; i < g_ents_curr_n; i++) {
        const EntShadowSnap *ce = &g_ents_curr[i];
        if (!ce->backed) continue;
        {
            uint8_t *ep = (uint8_t *)ce->key;
            memcpy(ep + 0x200, &ce->end_f200, 4);
            memcpy(ep + 0x208, &ce->end_f208, 4);
            memcpy(ep + 0x29c, &ce->end_f29c, 2);
            memcpy(ep + 0x29e, &ce->end_f29e, 2);
            memcpy(ep + 0x2b6, &ce->end_f2b6, 2);
            memcpy(ep + 0x2a8, &ce->end_f2a8, 2);
        }
    }
    for (i = 0; i < g_aim_curr_n; i++) {
        AimCmd *ca = &g_aim_curr[i];
        uint8_t *cp;
        if (!ca->backed) continue;
        cp = (uint8_t *)ca->ctx_key;
        memcpy(cp + 0x0c, &ca->end_f0c, 4);
        memcpy(cp + 0x10, &ca->end_f10, 4);
        memcpy(cp + 0x24c, &ca->end_f24c, 4);
        memcpy(cp + 0x2d2, &ca->end_w2d2, 2);
        memcpy(cp + 0x2d4, &ca->end_w2d4, 2);
        cp[0x305] = ca->end_key305;
        memcpy(cp + 0x230, ca->end_sp, 8);
    }
    if (g_sh_scratch_backed && g_sh_scratch_ptr) {
        memcpy((uint8_t *)g_sh_scratch_ptr + 0x10, g_sh_scratch_bytes, sizeof(g_sh_scratch_bytes));
    }
    g_004c6534 = g_end_4c6534;
    g_00a2d810 = g_end_d810;
    g_00a2f0c0 = g_end_f0c0;
    g_00a2f0c4 = g_end_f0c4;
    g_004b5c80 = g_end_4b5c80;
    g_004b5c84 = g_end_4b5c84;
    g_0051057c = g_end_51057c;
    g_00510580 = g_end_510580;
    g_00a2d580 = g_look_end[0];
    g_00a2d582 = g_look_end[1];
    g_00a2d584 = g_look_end[2];
    memcpy(g_00a5c660, g_cam_end_raw, SMOOTH_CAM_BYTES);
    if (g_00535854 != g_end_gw || g_00535850 != g_end_gh) {
        fn_458ac0(g_end_gw, g_end_gh);
    }
}

static const AimCmd *find_prev_aim(uintptr_t ctx_key, uintptr_t root_key)
{
    int i;
    for (i = 0; i < g_aim_prev_n; i++) {
        if (g_aim_prev[i].ctx_key == ctx_key && g_aim_prev[i].root_key == root_key) {
            return &g_aim_prev[i];
        }
    }
    return NULL;
}

static int has_curr_aim(uintptr_t ctx_key, uintptr_t root_key)
{
    int i;
    for (i = 0; i < g_aim_curr_n; i++) {
        if (g_aim_curr[i].ctx_key == ctx_key && g_aim_curr[i].root_key == root_key) {
            return 1;
        }
    }
    return 0;
}

static const CallNode *find_cn_in_tree(const CallTree *t, const CallNode *pool, uintptr_t node, uint16_t hint)
{
    uint16_t i;
    if (!t || !node) return NULL;
    if (hint < t->count && pool[t->start + hint].node == node) {
        return &pool[t->start + hint];
    }
    for (i = 0; i < t->count; i++) {
        if (pool[t->start + i].node == node) return &pool[t->start + i];
    }
    return NULL;
}

static void prepare_skel_e920(int ct_idx, float alpha, int *out_prev_idx)
{
    const CallTree *ct = &g_ct_curr[ct_idx];
    const CallTree *pt = NULL;
    const CallTree *pt_ef = NULL;
    const AimCmd *pa = NULL;
    const CallNode *pn_root = NULL;
    const CallNode *pn_next = NULL;
    int pidx = -1, pef_idx = -1;
    int is_ef30_off = 0;
    int is_player = (g_004c6560 != NULL && ct->owner == (uintptr_t)g_004c6560);
    uintptr_t root_next = 0, root_next_next = 0;
    uint16_t i;

    g_skel_active = 0;
    g_skel_is_player = is_player;
    g_skel_alpha = alpha;
    g_skel_nodes_n = 0;
    g_skel_look_has_prev = 0;
    memcpy(g_skel_look_curr, ct->look, 6);

    if (ct->root) {
        uint8_t *rn = NULL, *rnn = NULL;
        memcpy(&rn, (const uint8_t *)ct->root + 0x04, sizeof(rn));
        if (rn) {
            root_next = (uintptr_t)rn;
            memcpy(&rnn, rn + 0x04, sizeof(rnn));
            root_next_next = (uintptr_t)rnn;
        }
    }

    if (alpha < 0.999f) {
        pidx = ct_find_prev(ct->owner, ct->root, CMD_44E920, ct->occ);
        if (pidx >= 0) pt = &g_ct_prev[pidx];
        if (!has_curr_aim(ct->owner, ct->root)) {
            pef_idx = ct_find_prev(ct->owner, ct->root, CMD_44EF30, 0);
            if (pef_idx >= 0) {
                pt_ef = &g_ct_prev[pef_idx];
                pa = find_prev_aim(ct->owner, ct->root);
                is_ef30_off = 1;
            }
        }
        if (pt && (ct->flags & CT_FLAG_HAS_LOOK) && (pt->flags & CT_FLAG_HAS_LOOK)) {
            g_skel_look_has_prev = 1;
            memcpy(g_skel_look_prev, pt->look, 6);
        }
        if (is_player && g_trace_this_sub) {
            if (!pt) {
                g_diag_ct_misses++;
                smooth_diagf("CT_MISS(e920) root=0x%x occ=%u", (unsigned)ct->root, (unsigned)ct->occ);
            } else if (((ct->flags ^ pt->flags) & CT_FLAG_HAS_LOOK) != 0u) {
                smooth_diagf("LOOK_TOGGLE %d->%d look=(%d,%d,%d)",
                             (pt->flags & CT_FLAG_HAS_LOOK) ? 1 : 0,
                             (ct->flags & CT_FLAG_HAS_LOOK) ? 1 : 0,
                             ct->look[0], ct->look[1], ct->look[2]);
            }
            if (is_ef30_off) {
                const CallNode *cr = (ct->count > 0) ? &g_cn_curr[ct->start] : NULL;
                g_diag_ef30_off++;
                smooth_diagf("EF30_OFF root_v=(%d,%d,%d) root_e=(%d,%d,%d) prev_aim_lock=%d",
                             cr ? cr->vec10[0] : 0, cr ? cr->vec10[1] : 0, cr ? cr->vec10[2] : 0,
                             cr ? cr->euler[0] : 0, cr ? cr->euler[1] : 0, cr ? cr->euler[2] : 0,
                             (pa && (pa->f0c || pa->f10)) ? 1 : 0);
            }
        }
    }
    if (out_prev_idx) *out_prev_idx = pidx;

    if (pt) {
        pn_root = find_cn_in_tree(pt, g_cn_prev, ct->root, 0);
        pn_next = find_cn_in_tree(pt, g_cn_prev, root_next, 1);
    }

    for (i = 0; i < ct->count; i++) {
        const CallNode *cn = &g_cn_curr[ct->start + i];
        const CallNode *pn = (alpha < 0.999f) ? find_cn_in_tree(pt, g_cn_prev, cn->node, i) : NULL;
        uint8_t *np = (uint8_t *)cn->node;
        int pos_ok = 0;

        backup_node(cn->node, ct->flags);

        if (pn) {
            int32_t dp = iabs32(cn->vec10[0] - pn->vec10[0]) +
                         iabs32(cn->vec10[1] - pn->vec10[1]) +
                         iabs32(cn->vec10[2] - pn->vec10[2]);
            if (dp <= SMOOTH_SNAP_NODE) {
                int16_t v[3];
                int k;
                for (k = 0; k < 3; k++) v[k] = lerp_i16(pn->vec10[k], cn->vec10[k], alpha);
                memcpy(np + 0x10, v, 6);
                pos_ok = 1;
            } else if (is_player && g_trace_this_sub) {
                g_diag_bone_snaps++;
                smooth_diagf("DP_SNAP(e920) k=%u dp=%d", (unsigned)cn->key46, dp);
            }
        }
        if (!pos_ok) {
            memcpy(np + 0x10, cn->vec10, 6);
        }
        /* Restore exact tick-N euler; SLERP happens inside tfe_smooth_44e690_hook when alpha < 1. */
        memcpy(np + 0x40, cn->euler, 6);

        if (cn->nflags & CN_FLAG_IN_XF) {
            if (pos_ok && (pn->nflags & CN_FLAG_IN_XF)) {
                int16_t m[9];
                lerp_rotmat_q12(pn->in_xf_m, cn->in_xf_m, alpha, m);
                memcpy(np + 0x18, m, 18);
            } else {
                memcpy(np + 0x18, cn->in_xf_m, 18);
            }
        }

        if (alpha < 0.999f && g_skel_nodes_n < SMOOTH_MAX_SKEL) {
            SkelNodePair *sp = &g_skel_nodes[g_skel_nodes_n++];
            const CallNode *pef_n = is_ef30_off ? find_cn_in_tree(pt_ef, g_cn_prev, cn->node, i) : NULL;
            memset(sp, 0, sizeof(*sp));
            sp->node = cn->node;
            sp->key46 = cn->key46;
            memcpy(sp->curr_eul, cn->euler, 6);

            if (is_ef30_off && pef_n && (pef_n->nflags & CN_FLAG_UPPER) && (pos_ok || !pn)) {
                /* Upper body was rendered via t_44ef30 (f48..f4c) on tick N-1, not stale f40..f44! */
                if (cn->node == root_next_next && pa && pn_root && pn_next) {
                    int16_t pr_eff[3];
                    const int16_t *pnx_eff = (pa->key305 == 9) ? pn_next->euler : pa->post_aim;
                    pr_eff[0] = pn_root->euler[0];
                    pr_eff[1] = pn_root->euler[1];
                    pr_eff[2] = pa->eff_root_f44;
                    if (pr_eff[2] != pn_root->euler[2] ||
                        pnx_eff[0] != pn_next->euler[0] ||
                        pnx_eff[1] != pn_next->euler[1] ||
                        pnx_eff[2] != pn_next->euler[2]) {
                        int16_t mr[16], mnx[16], mre[16], mnxe[16], ma[16];
                        int16_t rt[9], nxt[9], t1[9], t2[9];
                        euler_to_mat_q12(pn_root->euler, mr);
                        euler_to_mat_q12(pn_next->euler, mnx);
                        euler_to_mat_q12(pr_eff, mre);
                        euler_to_mat_q12(pnx_eff, mnxe);
                        euler_to_mat_q12(pef_n->aim, ma);
                        mat3_transpose_q12(mr, rt);
                        mat3_transpose_q12(mnx, nxt);
                        mat3_mul_q12(rt, mre, t1);
                        mat3_mul_q12(nxt, t1, t2);
                        mat3_mul_q12(t2, mnxe, t1);
                        mat3_mul_q12(t1, ma, sp->prev_eul_m);
                        sp->has_prev_eul_m = 1;
                    }
                }
                memcpy(sp->prev_eul, pef_n->aim, 6);
                sp->has_prev_eul = 1;
            } else if (pos_ok && (pt->flags & NODE_HAS_EULER)) {
                memcpy(sp->prev_eul, pn->euler, 6);
                sp->has_prev_eul = 1;
            }
        }
    }

    if (alpha < 0.999f) g_skel_active = 1;
}

static void prepare_skel_ef30(int ct_idx, const AimCmd *ca, float alpha)
{
    const CallTree *ct = &g_ct_curr[ct_idx];
    const CallTree *pt_ef = NULL;
    const CallTree *pt_e9 = NULL;
    const CallTree *pt_pos = NULL;
    const AimCmd *pa = NULL;
    int pef_idx = -1, pe9_idx = -1;
    int is_ef30_on = 0;
    int is_player = (g_004c6560 != NULL && ct->owner == (uintptr_t)g_004c6560);
    uintptr_t root_next = 0;
    uint16_t i;

    g_skel_active = 0;
    g_skel_is_player = is_player;
    g_skel_alpha = alpha;
    g_skel_nodes_n = 0;
    g_skel_look_has_prev = 0;

    if (ct->root) {
        uint8_t *rn = NULL;
        memcpy(&rn, (const uint8_t *)ct->root + 0x04, sizeof(rn));
        root_next = (uintptr_t)rn;
    }

    if (alpha < 0.999f) {
        pef_idx = ct_find_prev(ct->owner, ct->root, CMD_44EF30, ct->occ);
        if (pef_idx >= 0) {
            pt_ef = &g_ct_prev[pef_idx];
            pa = find_prev_aim(ct->owner, ct->root);
            pt_pos = pt_ef;
        } else {
            pe9_idx = ct_find_prev(ct->owner, ct->root, CMD_44E920, 0);
            if (pe9_idx >= 0) {
                pt_e9 = &g_ct_prev[pe9_idx];
                pt_pos = pt_e9;
                is_ef30_on = 1;
            }
        }
        if (is_player && g_trace_this_sub) {
            if (is_ef30_on) {
                const CallNode *cr = (ct->count > 0) ? &g_cn_curr[ct->start] : NULL;
                g_diag_ef30_on++;
                smooth_diagf("EF30_ON root_v=(%d,%d,%d) eff_f44=%d k305=%u",
                             cr ? cr->vec10[0] : 0, cr ? cr->vec10[1] : 0, cr ? cr->vec10[2] : 0,
                             ca ? ca->eff_root_f44 : 0, ca ? (unsigned)ca->key305 : 0u);
            } else if (ca && pa) {
                int p_lock = (pa->f0c || pa->f10) ? 1 : 0;
                int c_lock = (ca->f0c || ca->f10) ? 1 : 0;
                int32_t dw = (int32_t)(int16_t)((uint16_t)ca->w2d2 - (uint16_t)pa->w2d2);
                if (p_lock != c_lock || (c_lock && iabs32(dw) > 2000)) {
                    smooth_diagf("AIM_LOCK %d->%d w2d2=%d->%d w2d4=%d->%d eff_f44=%d->%d",
                                 p_lock, c_lock, pa->w2d2, ca->w2d2, pa->w2d4, ca->w2d4,
                                 pa->eff_root_f44, ca->eff_root_f44);
                }
            }
        }
    }

    for (i = 0; i < ct->count; i++) {
        const CallNode *cn = &g_cn_curr[ct->start + i];
        const CallNode *pn_pos = (alpha < 0.999f) ? find_cn_in_tree(pt_pos, g_cn_prev, cn->node, i) : NULL;
        uint8_t *np = (uint8_t *)cn->node;
        int pos_ok = 0;

        backup_node(cn->node, ct->flags);

        if (pn_pos) {
            int32_t dp = iabs32(cn->vec10[0] - pn_pos->vec10[0]) +
                         iabs32(cn->vec10[1] - pn_pos->vec10[1]) +
                         iabs32(cn->vec10[2] - pn_pos->vec10[2]);
            if (dp <= SMOOTH_SNAP_NODE) {
                int16_t v[3];
                int k;
                for (k = 0; k < 3; k++) v[k] = lerp_i16(pn_pos->vec10[k], cn->vec10[k], alpha);
                memcpy(np + 0x10, v, 6);
                pos_ok = 1;
            }
        }
        if (!pos_ok) {
            memcpy(np + 0x10, cn->vec10, 6);
        }
        memcpy(np + 0x40, cn->euler, 6);
        memcpy(np + 0x48, cn->aim, 6);

        if (alpha < 0.999f && g_skel_nodes_n < SMOOTH_MAX_SKEL) {
            SkelNodePair *sp = &g_skel_nodes[g_skel_nodes_n++];
            memset(sp, 0, sizeof(*sp));
            sp->node = cn->node;
            sp->key46 = cn->key46;
            memcpy(sp->curr_eul, cn->euler, 6);
            memcpy(sp->curr_aim, cn->aim, 6);

            if (cn->node == ct->root) {
                if (ca) {
                    sp->curr_eul[2] = ca->eff_root_f44;
                    sp->override_curr_eul = 1;
                }
                if (pos_ok) {
                    memcpy(sp->prev_eul, pn_pos->euler, 6);
                    if (pt_ef && pa) sp->prev_eul[2] = pa->eff_root_f44;
                    sp->has_prev_eul = 1;
                }
            } else if (cn->node == root_next) {
                if (ca) memcpy(sp->curr_aim, ca->post_aim, 6);
                if (pos_ok) {
                    if (pt_ef && pa && pa->key305 != 9) {
                        memcpy(sp->prev_aim, pa->post_aim, 6);
                        sp->has_prev_aim = 1;
                    } else if (pt_ef && (pt_ef->flags & NODE_HAS_EULER)) {
                        memcpy(sp->prev_aim, pn_pos->euler, 6);
                        sp->has_prev_aim = 1;
                    } else if (is_ef30_on && (pt_e9->flags & NODE_HAS_EULER)) {
                        memcpy(sp->prev_aim, pn_pos->euler, 6);
                        sp->has_prev_aim = 1;
                    }
                    if (pt_pos->flags & NODE_HAS_EULER) {
                        memcpy(sp->prev_eul, pn_pos->euler, 6);
                        sp->has_prev_eul = 1;
                    }
                }
            } else {
                if (pos_ok) {
                    if (pt_ef && (pt_ef->flags & NODE_HAS_AIM)) {
                        memcpy(sp->prev_aim, pn_pos->aim, 6);
                        sp->has_prev_aim = 1;
                    } else if (is_ef30_on && (pt_e9->flags & NODE_HAS_EULER)) {
                        memcpy(sp->prev_aim, pn_pos->euler, 6);
                        sp->has_prev_aim = 1;
                    }
                }
            }
        }
    }

    if (alpha < 0.999f) g_skel_active = 1;
}

static void render_subframe(float alpha, uint32_t ot_tail_off)
{
    int i;
    int32_t cur_gw = g_00535854;
    int32_t cur_gh = g_00535850;
    VVert40 *vend = g_00546c50 + SMOOTH_MAX_VVERTS;

    g_005d9410 = g_00546c50;
    g_0051056c = 0;
    g_00510570 = 0;
    g_004b5c80 = g_end_4b5c80;
    g_004b5c84 = g_end_4b5c84;
    g_0051057c = g_end_51057c;
    g_00510580 = g_end_510580;
    g_trace_this_sub = (g_trace && g_trace_tick_pending && alpha < 0.999f) ? 1 : 0;
    g_diag_subframes++;
    fn_445d30();
    fn_445db0(g_panel);
    fn_4584a0();
    fn_454cf0(g_panel + 0x70, 0x845);

    g_replaying = 1;
    apply_camera(alpha);
    apply_shadow_ents(alpha);

    for (i = 0; i < g_cmds_n; i++) {
        SmoothCmd *c = &g_cmds[i];
        if ((int32_t)c->gw != cur_gw || (int32_t)c->gh != cur_gh) {
            cur_gw = c->gw;
            cur_gh = c->gh;
            fn_458ac0(cur_gw, cur_gh);
        }
        switch (c->kind) {
        case CMD_PRIM: {
            uint32_t pi = c->u.prim_idx;
            const SavedPrim *sp = &g_prims[pi];
            uint8_t *dst = g_replay_prim_buf[pi];
            uint8_t j;
            if (g_005d9410 + sp->nrefs > vend) break;
            memcpy(dst, sp->bytes, sp->size);
            for (j = 0; j < sp->nrefs; j++) {
                VVert40 *v = g_005d9410++;
                uint32_t h;
                *v = sp->verts[j];
                h = (uint32_t)(uintptr_t)v ^ 0xa5a5a5a5u;
                memcpy(dst + sp->ref_off[j], &h, 4);
            }
            tfe_orig_454d20((void **)sp->head, dst);
            break;
        }
        case CMD_WORLD:
            replay_world(alpha);
            break;
        case CMD_44E920: {
            int pidx = -1;
            const CallTree *ct = &g_ct_curr[c->u.e920.ct_idx];
            int16_t sc[4];
            void *sc_ptr = NULL;
            if (c->u.e920.ctx && c->u.e920.xf_idx >= 0) {
                backup_entdraw(c->u.e920.ctx);
                memcpy((uint8_t *)c->u.e920.ctx + 0xee,
                       g_xfflags[c->u.e920.xf_idx].flags, sizeof(g_xfflags[0].flags));
            }
            prepare_skel_e920(c->u.e920.ct_idx, alpha, &pidx);
            g_00a2d580 = ct->look[0];
            g_00a2d582 = ct->look[1];
            g_00a2d584 = ct->look[2];
            if (ct->has_scale) {
                memcpy(sc, ct->scale, 8);
                if (pidx >= 0 && alpha < 0.999f && g_ct_prev[pidx].has_scale &&
                    ct->scale[3] == 1 && g_ct_prev[pidx].scale[3] == 1) {
                    sc[0] = lerp_i16(g_ct_prev[pidx].scale[0], ct->scale[0], alpha);
                    sc[2] = lerp_i16(g_ct_prev[pidx].scale[2], ct->scale[2], alpha);
                }
                sc_ptr = sc;
            }
            tfe_orig_44e920(c->u.e920.ctx, c->u.e920.node, c->u.e920.mat, sc_ptr);
            g_skel_active = 0;
            break;
        }
        case CMD_44E840:
            apply_call_tree(c->u.e840.ct_idx, alpha, NULL);
            tfe_orig_44e840(c->u.e840.node, c->u.e840.mat);
            break;
        case CMD_44E710: {
            uint8_t *cp = (uint8_t *)c->u.e710.ctx;
            int16_t *orig_data = NULL;
            int swapped = 0;
            apply_call_tree(c->u.e710.ct_idx, alpha, NULL);
            if (c->u.e710.stream_idx >= 0) {
                const StreamSnap *cs = &g_streams_curr[c->u.e710.stream_idx];
                int j, pidx = -1;
                if (alpha < 0.999f) {
                    for (j = 0; j < g_streams_prev_n; j++) {
                        if (g_streams_prev[j].key == cs->key &&
                            g_streams_prev[j].occ == cs->occ &&
                            g_streams_prev[j].count == cs->count) {
                            pidx = j; break;
                        }
                    }
                }
                if (pidx >= 0) {
                    const StreamSnap *ps = &g_streams_prev[pidx];
                    uint16_t m;
                    int16_t *tmp_ptr = &g_stream_tmp[0][0];
                    for (m = 0; m < cs->count; m++) {
                        memcpy(g_stream_tmp[m], cs->mats[m], 32);
                        lerp_rotmat_q12(ps->mats[m], cs->mats[m], alpha, g_stream_tmp[m]);
                    }
                    memcpy(&orig_data, cp + 0x08, sizeof(orig_data));
                    memcpy(cp + 0x08, &tmp_ptr, sizeof(tmp_ptr));
                    swapped = 1;
                } else {
                    int16_t *cur_ptr = &g_streams_curr[c->u.e710.stream_idx].mats[0][0];
                    memcpy(&orig_data, cp + 0x08, sizeof(orig_data));
                    memcpy(cp + 0x08, &cur_ptr, sizeof(cur_ptr));
                    swapped = 1;
                }
            }
            tfe_orig_44e710(c->u.e710.ctx, c->u.e710.mat);
            if (swapped) memcpy(cp + 0x08, &orig_data, sizeof(orig_data));
            break;
        }
        case CMD_44EF30: {
            uint8_t *cp = (uint8_t *)c->u.ef30.ctx;
            AimCmd *ca = c->has_extra ? &g_aim_curr[c->u.ef30.aim_idx] : NULL;
            if (cp && c->u.ef30.xf_idx >= 0) {
                backup_entdraw(cp);
                memcpy(cp + 0xee, g_xfflags[c->u.ef30.xf_idx].flags, sizeof(g_xfflags[0].flags));
            }
            prepare_skel_ef30(c->u.ef30.ct_idx, ca, alpha);
            g_replay_aim_node = 0;
            g_saved_4c6534 = g_004c6534;
            if (ca) {
                if (!ca->backed) {
                    memcpy(&ca->end_f0c, cp + 0x0c, 4);
                    memcpy(&ca->end_f10, cp + 0x10, 4);
                    memcpy(&ca->end_f24c, cp + 0x24c, 4);
                    memcpy(&ca->end_w2d2, cp + 0x2d2, 2);
                    memcpy(&ca->end_w2d4, cp + 0x2d4, 2);
                    ca->end_key305 = cp[0x305];
                    memcpy(ca->end_sp, cp + 0x230, 8);
                    ca->backed = 1;
                }
                memcpy(cp + 0x0c, &ca->f0c, 4);
                memcpy(cp + 0x10, &ca->f10, 4);
                memcpy(cp + 0x24c, &ca->f24c, 4);
                memcpy(cp + 0x2d2, &ca->w2d2, 2);
                memcpy(cp + 0x2d4, &ca->w2d4, 2);
                cp[0x305] = ca->key305;
                memcpy(cp + 0x230, ca->sp, 8);
                g_replay_aim_node = ca->next_node_key;
                g_replay_aim_f48 = ca->post_aim[0];
                g_replay_aim_f4c = ca->post_aim[2];
                g_saved_4c6534 = ca->post_4c6534;
            }
            tfe_orig_44ef30(c->u.ef30.ctx);
            g_skel_active = 0;
            g_replay_aim_node = 0;
            g_004c6534 = g_saved_4c6534;
            break;
        }
        case CMD_446E90: {
            int skip = 0;
            if (c->u.d6e90.ed_idx >= 0) {
                const EntDrawSnap *ed = &g_entdraw[c->u.d6e90.ed_idx];
                uint8_t *wp = (uint8_t *)c->u.d6e90.world;
                if ((ed->pre_flags248 & 0x2000000u) && ed->pre_f2ed == -1) {
                    skip = 1;
                } else {
                    backup_entdraw(c->u.d6e90.world);
                    memcpy(wp + 0x2ed, &ed->pre_f2ed, 1);
                    memcpy(wp + 0x30f, &ed->pre_f30f, 1);
                    memcpy(wp + 0x258, &ed->pre_col258, 4);
                    memcpy(wp + 0xee, ed->pre_tint, sizeof(ed->pre_tint));
                }
            }
            if (!skip) {
                tfe_orig_446e90(c->u.d6e90.world, c->u.d6e90.node, c->u.d6e90.state);
            }
            break;
        }
        case CMD_4471B0:
            tfe_orig_4471b0(c->u.d71b0.ctx, c->u.d71b0.src, c->u.d71b0.tbl);
            break;
        case CMD_447450: {
            uint8_t *cp = (uint8_t *)c->u.d7450.ctx;
            backup_u32(cp + 0x20);
            memcpy(cp + 0x20, &c->u.d7450.ctx_f20, 4);
            tfe_orig_447450(c->u.d7450.ctx, c->u.d7450.obj, c->u.d7450.ot,
                            c->u.d7450.flags, c->u.d7450.arg5);
            break;
        }
        case CMD_44B650:
            backup_shadow_scratch();
            tfe_orig_44b650(c->u.db650.self, c->has_extra ? c->u.db650.arg2 : NULL,
                            c->u.db650.arg3);
            break;
        case CMD_4485E0:
            backup_shadow_scratch();
            tfe_orig_4485e0(c->u.d85e0.self);
            break;
        case CMD_425720:
            replay_vfx_mesh(c->u.idx, alpha);
            break;
        case CMD_422D50:
            replay_vfx_xf(c->u.idx, alpha);
            break;
        case CMD_425880:
            replay_vfx_quad(c->u.idx, alpha);
            break;
        case CMD_427A40: {
            VfxRingSnap *vr = &g_vr_curr[c->u.idx];
            if (vr->uses_cam) {
                fn_4585e0(g_00a5c680);
                fn_458630(g_00a5c680);
            }
            (void)tfe_orig_427a40(vr->ot, vr->a, vr->s1, vr->s2, vr->has_s3 ? vr->s3 : NULL);
            break;
        }
        case CMD_42BAD0:
            replay_weather(alpha);
            break;
        default:
            break;
        }
    }

    if (alpha < 0.999f) {
        replay_prev_only_props(alpha, &cur_gw, &cur_gh);
    }

    if (g_trace_this_sub) {
        g_trace_tick_pending = 0;
        g_trace_this_sub = 0;
    }
    g_replaying = 0;
    if (cur_gw != g_end_gw || cur_gh != g_end_gh) {
        fn_458ac0(g_end_gw, g_end_gh);
    }
    fn_454bf0(g_panel);
    fn_454bd0(g_panel + 0x5c);
    fn_456d70((uint32_t *)(g_panel + ot_tail_off));
}

void tfe_smooth_run_subframes_ex(void *panel_base, uint32_t ot_tail_off)
{
    uint8_t *panel = (uint8_t *)panel_base;
    uint64_t now_us;

    if (!g_enabled || !g_in_gameplay) {
        fn_454bf0(panel);
        fn_454bd0(panel + 0x5c);
        fn_456d70((uint32_t *)(panel + ot_tail_off));
        return;
    }

    g_diag_ticks++;
    g_trace_tick_pending = 1;
    tfe_hal_input_flush_latch();
    tfe_hal_input_set_latch(1);

    if (!g_prev_valid || g_overflow || !g_cam_curr_set || g_00510588 != 0) {
        if (g_overflow && g_trace) {
            g_diag_ovf++;
            smooth_diagf("OVF reason=%s cmds=%d prims=%d ct=%d cn=%u vm=%d",
                         g_ovf_reason, g_cmds_n, g_prims_n, g_ct_curr_n,
                         (unsigned)g_cn_curr_n, g_vm_curr_n);
        }
        fn_454bf0(panel);
        fn_454bd0(panel + 0x5c);
        fn_456d70((uint32_t *)(panel + ot_tail_off));
        if (g_005ea754 && g_005ea754->fn114) {
            g_005ea754->fn114(g_005ea754);
        }
        tfe_hal_wait_refresh();
        tfe_hal_pump_events();
        g_tick_start_us = tfe_hal_ticks_us();
        g_tick_clock_init = 1;
        tfe_hal_input_set_latch(0);
        return;
    }

    /* Snapshot exact end-of-tick globals (including any post-render camera update in t_436a10). */
    memcpy(g_cam_end_raw, g_00a5c660, SMOOTH_CAM_BYTES);
    g_look_end[0] = g_00a2d580;
    g_look_end[1] = g_00a2d582;
    g_look_end[2] = g_00a2d584;
    g_end_d810 = g_00a2d810;
    g_end_4c6534 = g_004c6534;
    g_end_gw = g_00535854;
    g_end_gh = g_00535850;
    g_end_f0c0 = g_00a2f0c0;
    g_end_f0c4 = g_00a2f0c4;
    g_end_4b5c80 = g_004b5c80;
    g_end_4b5c84 = g_004b5c84;
    g_end_51057c = g_0051057c;
    g_end_510580 = g_00510580;
    g_bk_nodes_n = 0;
    memset(g_bk_nhash, 0xff, SMOOTH_BKHASH_SIZE * sizeof(int));
    g_bk_entdraw_n = 0;
    g_bk_u32_n = 0;
    g_sh_scratch_backed = 0;
    g_sh_scratch_ptr = NULL;

    now_us = tfe_hal_ticks_us();
    if (!g_tick_clock_init) {
        g_tick_start_us = now_us;
        g_tick_clock_init = 1;
    }

    do {
        float alpha;
        int64_t elapsed = (int64_t)(now_us - g_tick_start_us);
        alpha = (float)elapsed / (float)SMOOTH_TICK_US;
        if (alpha < 0.0f) alpha = 0.0f;
        if (alpha > 1.0f) alpha = 1.0f;

        render_subframe(alpha, ot_tail_off);
        if (g_005ea754 && g_005ea754->fn114) {
            g_005ea754->fn114(g_005ea754);
        }
        tfe_hal_wait_refresh();
        tfe_hal_pump_events();
        if (tfe_should_quit() || g_00510588 != 0) break;
        now_us = tfe_hal_ticks_us();
    } while ((int64_t)(now_us - g_tick_start_us) < (int64_t)SMOOTH_TICK_US);

    restore_curr_state();

    if ((int64_t)(now_us - g_tick_start_us) > SMOOTH_MAX_CATCHUP) {
        if (g_trace) {
            g_diag_catchups++;
            smooth_diagf("CATCHUP elapsed_us=%lld", (long long)(now_us - g_tick_start_us));
        }
        g_tick_start_us = now_us;
    } else {
        g_tick_start_us += SMOOTH_TICK_US;
    }
    tfe_hal_input_set_latch(0);
}

void tfe_smooth_run_subframes(void *panel_base)
{
    tfe_smooth_run_subframes_ex(panel_base, 0x2180u);
}
