/* Semantic C reconstruction of PC.EXE VA 0x00441530..0x00441f5e (TU 23, 2608 B span).
 * Rewritten directly against PC.EXE disassembly to fix BEST_DRAFT errors in the
 * 2D segment-intersection, missing denom==0 guard (SIGFPE in session_20261215_193029),
 * missing xfirst/zfirst/prev_side edge update, doubled pp[5] advance, swapped ray/edge
 * terms, height-interval OR polarity, packed-wall *6 stride, and param&1/0x100 paths.
 */
#include <stdint.h>
#include <stdlib.h>

typedef struct AnimInfo {
    uint32_t field0;   /* +0x00 */
    uint32_t flags4;   /* +0x04 */
    uint8_t  field8;   /* +0x08 */
    uint8_t  field9;   /* +0x09 */
    int16_t  fieldA;   /* +0x0a */
    int16_t  fieldC;   /* +0x0c */
    int16_t  fieldE;   /* +0x0e */
    int16_t  field10;  /* +0x10 */
    int16_t  field12;  /* +0x12 */
    int16_t  field14;  /* +0x14 */
    int16_t  field16;  /* +0x16 */
    uint32_t field18;  /* +0x18 */
    int16_t *field1C;  /* +0x1c */
    uint8_t  pad20[4]; /* +0x20 */
} AnimInfo;            /* stride 0x24 */

extern int g_00a2d880;
extern int g_00a2d884;
extern int g_00a2d888;
extern int g_00a2d890;
extern int g_00a2d894;
extern int g_00a2d898;
extern int g_00a2d8a0;
extern int g_00a2d8a4;
extern int g_00a2d8a8;
extern int g_00a2d8b0;
extern int g_00a2d8b4;
extern uintptr_t g_00a35f98;
extern AnimInfo *g_00a2fa00;

extern int __fastcall fn_41ae40(int x);
extern void __fastcall fn_43b0f0(int index, int *out);

static inline int walk_wall(const int16_t *pp, int ix)
{
    int w;

    ix += (int)pp[ix] * 3;
    ix += (int)pp[ix + 1];
    w = (int)pp[ix + 2];
    if (w != 0) {
        int lo = w & 0xff;
        if (lo != 0) ix += lo * 3 + 2;
        if (w & 0xff00) ix += (w >> 8) * 3 + 2;
    }
    w = (int)pp[ix + 3];
    if (w != 0) {
        int lo = w & 0xff;
        if (lo != 0) ix += lo * 4 + 1;
        if (w & 0xff00) ix += (w >> 8) * 4 + 1;
    }
    ix += (int)pp[ix + 4] * 7;
    ix += (int)pp[ix + 5] * 6 + 6;
    return ix;
}

int __fastcall t_441530(unsigned int param)
{
    int query[8];
    const uint8_t *grid = (const uint8_t *)(g_00a35f98 + 4u);
    int best_dist2 = 0x05f5e100;
    int result = 0;
    int dx, dy, dz, len;
    int nx, nz, stepx, neg_stepx, stepz, ray_c;
    int x_major;
    int min_nx, max_nx, min_z, max_z;
    int cx0, cx1, cz0, cz1;
    int cz, cx;
    int hit_x = 0, hit_z = 0;

    if (g_00a2d880 == g_00a2d890 && g_00a2d888 == g_00a2d898) {
        g_00a2d8b0 = 0;
        return 0;
    }

    dx = g_00a2d880 - g_00a2d890;
    dy = g_00a2d884 - g_00a2d894;
    dz = g_00a2d888 - g_00a2d898;
    len = fn_41ae40(dx * dx + dz * dz);
    g_00a2d8b0 = len;
    if (len == 0) {
        return 0;
    }

    nx = (dx << 8) / len;
    nz = (dz << 8) / len;
    stepx = (nx * 70) >> 8;
    neg_stepx = -stepx;
    stepz = (nz * 70) >> 8;
    ray_c = (stepz + g_00a2d898) * neg_stepx + (stepx + g_00a2d890) * stepz;
    x_major = (abs(dx) >= abs(dz));

    if (dx < 0) {
        min_nx = -g_00a2d890;
        max_nx = -g_00a2d880;
    } else {
        min_nx = -g_00a2d880;
        max_nx = -g_00a2d890;
    }
    if (dz > 0) {
        min_z = g_00a2d898;
        max_z = g_00a2d888;
    } else {
        min_z = g_00a2d888;
        max_z = g_00a2d898;
    }

    cx0 = -(g_00a2d880 / 512);
    cx1 = -(g_00a2d890 / 512);
    cz0 = g_00a2d888 / 512;
    cz1 = g_00a2d898 / 512;
    if (cx1 < cx0) { int t = cx0; cx0 = cx1; cx1 = t; }
    if (cz1 < cz0) { int t = cz0; cz0 = cz1; cz1 = t; }

    for (cz = cz0; cz <= cz1; cz++) {
        int row_off = (cz << 9) / 8;
        for (cx = cx0; cx <= cx1; cx++) {
            uint16_t list_off = ((const uint16_t *)grid)[cx + row_off];
            const uint16_t *lp = (const uint16_t *)(grid + list_off);
            uint32_t ei;

            while ((ei = *lp++) != 0xffffu) {
                AnimInfo *ent = &g_00a2fa00[ei];
                uint32_t f0 = ent->field0;
                int is_flag80;
                int skip_height = 0;
                int ax, az, lim;
                uint32_t seg_flags;
                int seg_cnt, edge;
                const int16_t *pp;
                int xfirst, zfirst, prev_side;

                if (f0 & 0x20u) continue;
                ent->field0 = f0 | 0x20u;
                ent = &g_00a2fa00[ei];

                is_flag80 = (int)(param & 0x80u);
                if (!is_flag80) {
                    if ((param & 0x10u) == 0u && (ent->field0 & 0x20000u) != 0u) continue;
                    if (param & 8u) {
                        if (ent->field0 & 0x800u) skip_height = 1;
                    } else if (param & 4u) {
                        if (ent->field0 & 0x400u) {
                            skip_height = 1;
                        } else if (ent->field0 & 0x800u) {
                            if ((ent->field9 & 0x80u) != 0u || ent->field18 == 0u) continue;
                        }
                    } else {
                        if ((ent->field0 & 0x800u) != 0u && (param & 0x10u) == 0u) continue;
                        if (ent->field18 == 0u) continue;
                    }
                }

                if (min_nx > (int)ent->field10) continue;
                if (min_z > (int)ent->field14) continue;
                if (max_nx < (int)ent->fieldE) continue;
                if (max_z < (int)ent->field12) continue;

                ax = (int)ent->fieldA - g_00a2d880;
                az = (int)ent->fieldC - g_00a2d888;
                lim = (int)ent->field16 << 8;
                if (ax * nx + az * nz > lim) continue;
                if (-(((int)ent->fieldA - g_00a2d890) * nx +
                      ((int)ent->fieldC - g_00a2d898) * nz) > lim) continue;
                if (abs(az * nx - ax * nz) > lim) continue;

                seg_flags = ent->field18;
                seg_cnt = (int)(ent->flags4 & 0xfu);
                if (seg_cnt <= 0) continue;

                pp = ent->field1C;
                xfirst = (int)pp[0];
                zfirst = (int)pp[1];
                pp += 2;
                prev_side = ((g_00a2d888 - zfirst) * dx - (g_00a2d880 - xfirst) * dz) >= 0;

                for (edge = 0; edge < seg_cnt; edge++) {
                    int xnext = (int)pp[0];
                    int znext = (int)pp[1];
                    int cur_side = ((g_00a2d888 - znext) * dx - (g_00a2d880 - xnext) * dz) >= 0;
                    int ex, ez, s1, s2;
                    int edge_c, denom, hit_y;
                    int has_bot, mid_off, top_off;

                    if (prev_side == cur_side) goto edge_advance;

                    ex = xnext - xfirst;
                    ez = znext - zfirst;
                    s1 = ((g_00a2d888 - zfirst) * ex - (g_00a2d880 - xfirst) * ez) >= 0;
                    s2 = ((g_00a2d898 - zfirst) * ex - (g_00a2d890 - xfirst) * ez) >= 0;
                    if (s1 == s2) goto edge_advance;

                    if (is_flag80) {
                        fn_43b0f0((int)ei, query);
                        if ((query[0] & 0x2000) == 0) goto edge_next;
                        if (param & 0x100u) {
                            int y_plane = -(int)((const int16_t *)query)[3];
                            if ((g_00a2d884 > y_plane && g_00a2d894 < y_plane) ||
                                (g_00a2d894 > y_plane && g_00a2d884 < y_plane)) {
                                result = 1;
                                goto finish_all;
                            }
                            goto edge_next;
                        }
                        if ((param & 0x200u) != 0u &&
                            (g_00a2fa00[ei].flags4 & 0x1000000u) == 0u) {
                            goto edge_next;
                        }
                        g_00a2d8a4 = (int)((const int16_t *)query)[3];
                        result = 1;
                        goto finish_all;
                    }

                    edge_c = ex * zfirst - ez * xfirst;
                    denom = ex * stepz + ez * neg_stepx;
                    if (denom == 0) goto edge_advance;

                    if ((int16_t)x_major != 0) {
                        hit_x = (ex * ray_c - edge_c * neg_stepx) / denom;
                        hit_y = ((hit_x - g_00a2d890) * dy) / dx + g_00a2d894;
                    } else {
                        hit_z = (edge_c * stepz + ez * ray_c) / denom;
                        hit_y = ((hit_z - g_00a2d898) * dy) / dz + g_00a2d894;
                    }

                    has_bot = (int)(seg_flags & 1u);
                    mid_off = 6;
                    if (has_bot) {
                        mid_off = walk_wall(pp, (int)pp[11] * 2 + 12);
                    }
                    top_off = mid_off;
                    if (seg_flags & 0xau) {
                        top_off = walk_wall(pp, mid_off + (int)pp[mid_off + 5] * 2 + 6);
                    }

                    if (!skip_height) {
                        int ok = 0;
                        if (has_bot && hit_y <= (int)pp[9] && hit_y >= (int)pp[7]) {
                            ok = 1;
                        } else if ((seg_flags & 2u) &&
                                   hit_y <= (int)pp[mid_off + 3] &&
                                   hit_y >= (int)pp[mid_off + 1]) {
                            ok = 1;
                        } else if ((seg_flags & 4u) &&
                                   hit_y <= (int)pp[top_off + 3] &&
                                   hit_y >= (int)pp[top_off + 1]) {
                            ok = 1;
                        }
                        if (!ok) goto edge_advance;
                    }

                    result = 1;
                    if ((param & 0x30u) != 0u && (g_00a2fa00[ei].field0 & 4u) != 0u) {
                        result = 0x80;
                        goto finish_all;
                    }
                    if (param & 1u) {
                        if ((int16_t)x_major != 0) {
                            hit_z = (edge_c * stepz + ez * ray_c) / denom;
                        } else {
                            hit_x = (ex * ray_c - edge_c * neg_stepx) / denom;
                        }
                    }

                    {
                        int dzh = hit_z - g_00a2d898;
                        int dxh = hit_x - g_00a2d890;
                        int dist2 = dzh * dzh + dxh * dxh;
                        if (dist2 < best_dist2 && hit_x != 0 && hit_z != 0) {
                            best_dist2 = dist2;
                            g_00a2d8b4 = dist2;
                            g_00a2d8a0 = hit_x;
                            g_00a2d8a4 = hit_y;
                            g_00a2d8a8 = hit_z;
                        }
                    }
                    if ((param & 2u) == 0u) goto finish_all;

                edge_advance:
                    if (seg_flags & 0xfu) {
                        pp += (int)pp[5];
                    }
                edge_next:
                    prev_side = cur_side;
                    xfirst = xnext;
                    zfirst = znext;
                    pp += 5;
                    seg_flags >>= 4;
                }
            }
        }
    }

finish_all:
    for (cz = cz0; cz <= cz1; cz++) {
        int row_off = (cz << 9) / 8;
        for (cx = cx0; cx <= cx1; cx++) {
            uint16_t list_off = ((const uint16_t *)grid)[cx + row_off];
            const uint16_t *lp = (const uint16_t *)(grid + list_off);
            uint32_t ei;
            while ((ei = *lp++) != 0xffffu) {
                g_00a2fa00[ei].field0 &= ~0x20u;
            }
        }
    }
    return (int16_t)result;
}
