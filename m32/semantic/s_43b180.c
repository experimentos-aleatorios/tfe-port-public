/*
 * Clean semantic C reconstruction of PC.EXE VA 0x0043b180 (TU 20, GAME, 4848 B).
 * Verified directly against tfe-decomp/probes/r_43b180/disasm_intel.txt.
 *
 * Wall/panel geometry decoder, 3D transform/projection, fog shading, and
 * PolyGT4 / PolyGT3 ordering-table submission for AnimInfo[g_00a2da60[idx]].
 */
#include <stdint.h>
#include <stddef.h>

typedef struct AnimInfo {
    uint32_t field0;
    int32_t  field4;
    uint8_t  pad08[0x10];
    uint32_t field18;
    void    *field1C;
    uint32_t field20;
} AnimInfo; /* 0x24 bytes */

typedef struct SVector {
    int16_t vx, vy, vz, pad;
} SVector;

typedef struct Mat3x3s {
    int16_t m[9];
} Mat3x3s;

typedef struct Vec3i {
    int32_t x, y, z;
} Vec3i;

typedef struct Color4 {
    uint8_t r, g, b, a;
} Color4;

typedef struct VRec {
    int16_t  x;      /* +0x00 */
    int16_t  y;      /* +0x02 */
    int16_t  z;      /* +0x04 */
    int16_t  sz;     /* +0x06 */
    int16_t  sx;     /* +0x08 */
    int16_t  sy;     /* +0x0a */
    uint32_t color;  /* +0x0c */
} VRec; /* 0x10 bytes */

extern AnimInfo *g_00a2fa00;
extern uint16_t  g_00a2da60[];
extern int16_t   g_00a2dc00[];
extern uint32_t  g_00a2dda0[];
extern int32_t   g_00a2f270;
extern uint8_t  *g_00a2d7f0;
extern uint8_t  *g_00a2d7f4;
extern int32_t   g_00a2d7d8;
extern int32_t   g_00a2d7dc;
extern void    **g_00a2d814;
extern int32_t   g_00a2da50;
extern int32_t   g_00a371c8;
extern int32_t   g_00a371cc;
extern uint8_t   g_00a2f980[];
extern uint16_t  g_00a31f94[];
extern int16_t   g_00a5c660;
extern int16_t   g_00a5c664;

extern SVector   g_546b60[3];
extern SVector   g_546b96[3];
extern int16_t   g_546bae;
extern int16_t   g_546bb0;
extern int16_t   g_546bb2;
extern int32_t   g_546bb8;
extern Mat3x3s   g_546bd8;
extern int32_t   g_00546c38;
extern int32_t   g_00546c3c;
extern int32_t   g_00546c40;
extern Vec3i     g_5d9418;

extern Color4    g_00546b78;
extern int16_t   g_00546b7c;
extern int16_t   g_00546b7e;
extern int16_t   g_00546b80;
extern int32_t   g_00546b84;
extern int32_t   g_00546b88;
extern int32_t   g_00546b8c;
extern int16_t   g_00546b94;
extern uint32_t  g_00546bcc;
extern uint8_t   g_00546bcd;
extern uint8_t   g_00546bce;

extern void __fastcall fn_40bd90(Mat3x3s *m, SVector *v, int32_t *out);
extern void __fastcall fn_425b80(Vec3i *p);
extern int  __fastcall fn_459ee0(void);
extern void __fastcall fn_45ef80(Vec3i *in, void *out, float scale);
extern void __fastcall fn_454d20(void **head, void *prim);

static inline int16_t rd_s16(const uint8_t *p) { return *(const int16_t *)(const void *)p; }
static inline uint16_t rd_u16(const uint8_t *p) { return *(const uint16_t *)(const void *)p; }
static inline void wr_u16(uint8_t *p, uint16_t v) { *(uint16_t *)(void *)p = v; }
static inline void wr_u32(uint8_t *p, uint32_t v) { *(uint32_t *)(void *)p = v; }

static inline int32_t clamp_u8(int32_t v)
{
    if (v > 0xff) return 0xff;
    if (v < 0) return 0;
    return v;
}

static uint32_t apply_fog(uint32_t base_col, int32_t sz)
{
    int16_t t16;
    int32_t t, inv, r, g, b;
    if (sz <= 0xbea) {
        return base_col;
    }
    t16 = (int16_t)(sz * 4 - 0x2fa8);
    g_00546b94 = t16;
    *(uint32_t *)(void *)&g_00546b78 = base_col;
    t = (int32_t)t16;
    inv = 0x1000 - t;
    r = (((int32_t)(base_col & 0xffu) * inv) + ((int32_t)(g_00546bcc & 0xffu) * t)) >> 12;
    g = (((int32_t)((base_col >> 8) & 0xffu) * inv) + ((int32_t)g_00546bcd * t)) >> 12;
    b = (((int32_t)((base_col >> 16) & 0xffu) * inv) + ((int32_t)g_00546bce * t)) >> 12;
    r = clamp_u8(r);
    g = clamp_u8(g);
    b = clamp_u8(b);
    g_00546b78.r = (uint8_t)r;
    g_00546b78.g = (uint8_t)g;
    g_00546b78.b = (uint8_t)b;
    g_00546b7c = (int16_t)(uint8_t)r;
    g_00546b7e = (int16_t)(uint8_t)g;
    g_00546b80 = (int16_t)(uint8_t)b;
    g_00546b84 = (int32_t)g_00546b7c;
    g_00546b88 = (int32_t)g_00546b7e;
    g_00546b8c = (int32_t)g_00546b80;
    return *(uint32_t *)(void *)&g_00546b78;
}

static uint16_t select_clut(uint32_t clut_idx, int32_t otz)
{
    uint16_t *base = &g_00a31f94[clut_idx * 8];
    if (fn_459ee0() || g_00a2da50 == 0) {
        return base[0];
    }
    int32_t d = otz - 0x17d;
    if (d <= 0) {
        return base[0];
    }
    int32_t step = (d > 0x1c0) ? 7 : (d >> 6);
    return base[step];
}

void __fastcall t_43b180(int32_t idx)
{
    VRec verts[256];
    AnimInfo *a = &g_00a2fa00[g_00a2da60[idx]];
    int32_t ambient = (int32_t)g_00a2dc00[idx] + g_00a2f270;
    uint32_t colorMask = g_00a2dda0[idx];
    uint8_t *polyQ = g_00a2d7f0;
    uint8_t *polyT = g_00a2d7f4;
    int32_t cntQ = g_00a2d7d8;
    int32_t cntT = g_00a2d7dc;
    uint32_t wallBits = a->field18;
    uint8_t *pb;
    int16_t prevX, prevZ;
    uint32_t wallIdx;

    if (wallBits == 0) {
        return;
    }

    pb = (uint8_t *)a->field1C;
    prevX = rd_s16(pb); pb += 2;
    prevZ = rd_s16(pb); pb += 2;

    if ((a->field4 & 0xf) == 0) {
        goto done;
    }

    for (wallIdx = 0; wallIdx < (uint32_t)(a->field4 & 0xf); wallIdx++) {
        int16_t nextX, nextZ;
        int32_t sub;

        if ((wallBits & 7u) == 0) {
            prevX = rd_s16(pb + 0);
            prevZ = rd_s16(pb + 2);
            if (wallBits & 8u) {
                pb += rd_s16(pb + 0xa) * 2 + 0xa;
            } else {
                pb += 0xa;
            }
            wallBits >>= 4;
            continue;
        }

        nextX = rd_s16(pb + 0);
        nextZ = rd_s16(pb + 2);
        {
            int32_t dx = (int32_t)prevX + (int32_t)g_00a5c660;
            int32_t dz = (int32_t)prevZ + (int32_t)g_00a5c664;
            int32_t cross = dz * (int32_t)rd_s16(pb + 6) - dx * (int32_t)rd_s16(pb + 4);
            if (cross >= 0) {
                pb += rd_s16(pb + 0xa) * 2 + 0xa;
                wallBits >>= 4;
                prevX = nextX;
                prevZ = nextZ;
                continue;
            }
        }

        pb += 0xc;

        for (sub = 0; sub < 3; sub++) {
            if (wallBits & 1u) {
                uint8_t *hdr = pb;
                int32_t nMid = rd_s16(hdr + 0xa);
                int32_t hdrFlags = rd_s16(hdr + 0x0);
                int32_t rowLen, nBands, nExtraRows, totalV;
                int32_t vIdx, yIdx, nExtraV, yVal, yStep;
                int32_t vi, nTriples, grp, hdrWord;
                uint8_t *colorPtr;
                uint16_t uv0 = 0, uv1 = 0, uv2 = 0, uv3 = 0;
                uint16_t tpage = 0;
                uint32_t clutIdx = 0;

                pb += 0xc;
                verts[0].x = prevX;
                verts[0].z = prevZ;
                vIdx = 1;
                for (int32_t j = 0; j < nMid; j++) {
                    verts[vIdx].x = rd_s16(pb); pb += 2;
                    verts[vIdx].z = rd_s16(pb); pb += 2;
                    vIdx++;
                }
                verts[vIdx].x = nextX;
                verts[vIdx].z = nextZ;
                vIdx++;

                rowLen = nMid + 2;
                nBands = hdrFlags & 0xff;
                nExtraRows = nBands + (((uint32_t)hdrFlags >> 15) & 1u) + (((uint32_t)hdrFlags >> 14) & 1u);
                totalV = rowLen;
                if (nExtraRows > 0) {
                    totalV += nExtraRows * rowLen;
                    for (int32_t r = 0; r < nExtraRows; r++) {
                        for (int32_t m = 0; m < rowLen; m++) {
                            verts[vIdx].x = verts[m].x;
                            verts[vIdx].z = verts[m].z;
                            vIdx++;
                        }
                    }
                }

                yIdx = 0;
                yVal = rd_s16(hdr + 2);
                if (hdrFlags & 0x4000) {
                    for (int32_t m = 0; m < rowLen; m++) {
                        verts[yIdx++].y = (int16_t)yVal;
                    }
                    yVal = rd_s16(hdr + 4);
                }
                yStep = rd_s16(hdr + 8);
                for (int32_t r = 0; r < nBands + 1; r++) {
                    for (int32_t m = 0; m < rowLen; m++) {
                        verts[yIdx++].y = (int16_t)yVal;
                    }
                    yVal -= yStep;
                }
                if (hdrFlags & 0x8000) {
                    yVal = rd_s16(hdr + 6);
                    for (int32_t m = 0; m < rowLen; m++) {
                        verts[yIdx++].y = (int16_t)yVal;
                    }
                }

                nExtraV = rd_s16(pb);
                if (nExtraV != 0) {
                    for (int32_t k = 0; k < nExtraV; k++) {
                        verts[yIdx].x = rd_s16(pb + 2);
                        pb += 6;
                        verts[yIdx].y = rd_s16(pb - 2);
                        verts[yIdx].z = rd_s16(pb);
                        yIdx++;
                    }
                    totalV += nExtraV;
                }

                colorPtr = pb + 4;
                nTriples = (int32_t)g_00a2f980[totalV];
                vi = 0;
                while ((vi & 0xffff) < nTriples) {
                    uint32_t c0, c1, c2;
                    int32_t sz0, sz1, sz2;

                    g_546b60[0].vx = verts[vi + 0].x;
                    g_546b60[0].vy = verts[vi + 0].y;
                    g_546b60[0].vz = verts[vi + 0].z;
                    g_546b60[1].vx = verts[vi + 1].x;
                    g_546b60[1].vy = verts[vi + 1].y;
                    g_546b60[1].vz = verts[vi + 1].z;
                    g_546b60[2].vx = verts[vi + 2].x;
                    g_546b60[2].vy = verts[vi + 2].y;
                    g_546b60[2].vz = verts[vi + 2].z;

                    fn_40bd90(&g_546bd8, &g_546b60[0], &g_5d9418.x);
                    g_5d9418.x += g_00546c38;
                    g_5d9418.y += g_00546c3c;
                    g_5d9418.z += g_00546c40;
                    g_546bae = (int16_t)g_5d9418.z;
                    fn_45ef80(&g_5d9418, &g_546b96[0], 1.0f);

                    fn_40bd90(&g_546bd8, &g_546b60[2], &g_5d9418.x);
                    g_5d9418.x += g_00546c38;
                    g_5d9418.y += g_00546c3c;
                    g_5d9418.z += g_00546c40;
                    g_546bb2 = (int16_t)g_5d9418.z;
                    fn_45ef80(&g_5d9418, &g_546b96[2], 1.0f);

                    fn_40bd90(&g_546bd8, &g_546b60[1], &g_5d9418.x);
                    fn_425b80(&g_5d9418);
                    g_546bb0 = (int16_t)g_5d9418.z;
                    fn_45ef80(&g_5d9418, &g_546b96[1], 1.0f);
                    g_546bb8 = g_5d9418.z / 4;

                    c0 = ((uint32_t)clamp_u8((int32_t)(*colorPtr++) + ambient) * 0x010101u) & colorMask;
                    c1 = ((uint32_t)clamp_u8((int32_t)(*colorPtr++) + ambient) * 0x010101u) & colorMask;
                    c2 = ((uint32_t)clamp_u8((int32_t)(*colorPtr++) + ambient) * 0x010101u) & colorMask;

                    verts[vi + 0].sx = g_546b96[0].vx;
                    verts[vi + 0].sy = g_546b96[0].vy;
                    verts[vi + 1].sx = g_546b96[1].vx;
                    verts[vi + 1].sy = g_546b96[1].vy;
                    verts[vi + 2].sx = g_546b96[2].vx;
                    verts[vi + 2].sy = g_546b96[2].vy;
                    sz0 = (int32_t)g_546bae;
                    sz1 = (int32_t)g_546bb0;
                    sz2 = (int32_t)g_546bb2;
                    verts[vi + 0].sz = (int16_t)sz0;
                    verts[vi + 1].sz = (int16_t)sz1;
                    verts[vi + 2].sz = (int16_t)sz2;

                    if (fn_459ee0()) {
                        verts[vi + 0].color = c0;
                        verts[vi + 1].color = c1;
                        verts[vi + 2].color = c2;
                    } else {
                        verts[vi + 0].color = apply_fog(c0, sz0);
                        verts[vi + 1].color = apply_fog(c1, sz1);
                        verts[vi + 2].color = apply_fog(c2, sz2);
                    }
                    vi += 3;
                }

                while ((vi & 0xffff) < totalV) {
                    int32_t x = verts[vi].x, y = verts[vi].y, z = verts[vi].z;
                    int32_t rx, ry, rz, sz0;
                    uint32_t c0;

                    g_546b60[0].vx = (int16_t)x;
                    g_546b60[0].vy = (int16_t)y;
                    g_546b60[0].vz = (int16_t)z;
                    rx = ((int32_t)g_546bd8.m[0] * x + (int32_t)g_546bd8.m[1] * y + (int32_t)g_546bd8.m[2] * z) >> 12;
                    ry = ((int32_t)g_546bd8.m[3] * x + (int32_t)g_546bd8.m[4] * y + (int32_t)g_546bd8.m[5] * z) >> 12;
                    rz = ((int32_t)g_546bd8.m[6] * x + (int32_t)g_546bd8.m[7] * y + (int32_t)g_546bd8.m[8] * z) >> 12;
                    g_5d9418.x = rx + g_00546c38;
                    g_5d9418.y = ry + g_00546c3c;
                    g_5d9418.z = rz + g_00546c40;
                    g_546bae = (int16_t)g_5d9418.z;
                    fn_45ef80(&g_5d9418, &g_546b96[0], 1.0f);
                    g_546bb8 = g_5d9418.z / 4;

                    c0 = ((uint32_t)clamp_u8((int32_t)(*colorPtr++) + ambient) * 0x010101u) & colorMask;
                    sz0 = (int32_t)g_546bae;
                    verts[vi].sx = g_546b96[0].vx;
                    verts[vi].sy = g_546b96[0].vy;
                    verts[vi].sz = (int16_t)sz0;
                    verts[vi].color = fn_459ee0() ? c0 : apply_fog(c0, sz0);
                    vi++;
                }

                pb += rd_s16(pb + 2) * 2;
                hdrWord = 0;
                for (grp = 0; grp < 5; grp++) {
                    int32_t cnt;
                    if (grp == 0) hdrWord = rd_s16(pb + 4);
                    if (grp == 2) hdrWord = rd_s16(pb + 6);
                    if (grp == 4) hdrWord = rd_s16(pb + 8);
                    cnt = hdrWord & 0xff;
                    if (cnt != 0) {
                        if (grp == 0 || grp == 1) {
                            uint16_t u0 = rd_u16(pb + 6);
                            uint16_t u1 = rd_u16(pb + 8);
                            uv0 = u0;
                            uv3 = u1;
                            uv1 = (uint16_t)((u0 & 0xff00u) | (u1 & 0x00ffu));
                            uv2 = (uint16_t)((u1 & 0xff00u) | (u0 & 0x00ffu));
                        } else if (grp == 2 || grp == 3) {
                            uint16_t tw = rd_u16(pb + 8);
                            tpage = (uint16_t)(tw >> 12);
                            clutIdx = (uint32_t)(tw & 0x3ffu);
                        }

                        for (int32_t q = 0; q < cnt; q++) {
                            if (grp == 4) {
                                uv0 = rd_u16(pb + 0x10);
                                uv1 = rd_u16(pb + 0x12);
                                uv2 = rd_u16(pb + 0x14);
                                uv3 = rd_u16(pb + 0x16);
                                uint16_t tw = rd_u16(pb + 0x0e);
                                tpage = (uint16_t)(tw >> 12);
                                clutIdx = (uint32_t)(tw & 0x3ffu);
                            } else if (grp == 2 || grp == 3) {
                                uint16_t u0 = rd_u16(pb + 0x0e);
                                uint16_t u1 = rd_u16(pb + 0x10);
                                uv0 = u0;
                                uv3 = u1;
                                uv1 = (uint16_t)((u0 & 0xff00u) | (u1 & 0x00ffu));
                                uv2 = (uint16_t)((u1 & 0xff00u) | (u0 & 0x00ffu));
                            } else {
                                uint16_t tw = rd_u16(pb + 0x0e);
                                tpage = (uint16_t)(tw >> 12);
                                clutIdx = (uint32_t)(tw & 0x3ffu);
                            }

                            if (cntQ >= 0x3b8) {
                                g_00a371c8 = 0x1e;
                                g_00a371cc = 1;
                                goto done;
                            }

                            {
                                uint32_t ia = pb[0xa];
                                uint32_t ib = pb[0xb];
                                uint32_t ic = pb[0xc];
                                uint32_t id = pb[0xd];
                                int32_t otz = ((int32_t)verts[ia].sz + (int32_t)verts[ic].sz +
                                               (int32_t)verts[ib].sz + (int32_t)verts[id].sz) >> 4;
                                if (otz < 0) otz = 0;
                                if (otz > 0x7ff) otz = 0x7ff;

                                wr_u32(polyQ + 0x04, verts[ia].color);
                                wr_u16(polyQ + 0x08, (uint16_t)verts[ia].sx);
                                wr_u16(polyQ + 0x0a, (uint16_t)verts[ia].sy);
                                wr_u16(polyQ + 0x0c, uv0);
                                wr_u16(polyQ + 0x0e, select_clut(clutIdx, otz));

                                wr_u32(polyQ + 0x10, verts[ib].color);
                                wr_u16(polyQ + 0x14, (uint16_t)verts[ib].sx);
                                wr_u16(polyQ + 0x16, (uint16_t)verts[ib].sy);
                                wr_u16(polyQ + 0x18, uv1);
                                wr_u16(polyQ + 0x1a, tpage);

                                wr_u32(polyQ + 0x1c, verts[ic].color);
                                wr_u16(polyQ + 0x20, (uint16_t)verts[ic].sx);
                                wr_u16(polyQ + 0x22, (uint16_t)verts[ic].sy);
                                wr_u16(polyQ + 0x24, uv2);

                                wr_u32(polyQ + 0x28, verts[id].color);
                                wr_u16(polyQ + 0x2c, (uint16_t)verts[id].sx);
                                wr_u16(polyQ + 0x2e, (uint16_t)verts[id].sy);
                                wr_u16(polyQ + 0x30, uv3);
                                polyQ[0x07] = 0x3c;

                                fn_454d20(&g_00a2d814[otz], polyQ);
                                polyQ += 0x34;
                                cntQ++;
                            }

                            if (grp == 4) pb += 0xe;
                            else if (grp < 2) pb += 0x6;
                            else pb += 0x8;
                        }

                        if (grp != 4) {
                            pb += (grp < 2) ? 0x4 : 0x2;
                        }
                    }
                    hdrWord >>= 8;
                }

                {
                    int32_t nTri = rd_s16(pb + 0xa);
                    for (int32_t q = 0; q < nTri; q++) {
                        uint16_t tw = rd_u16(pb + 0x10);
                        uint32_t ia, ib, ic;
                        int32_t otz;

                        if (cntT >= 0x2fc) {
                            g_00a371c8 = 0x1e;
                            g_00a371cc = 0;
                            goto done;
                        }

                        ia = pb[0xc];
                        ib = pb[0xd];
                        ic = pb[0xe];
                        g_546bae = verts[ia].sz;
                        g_546bb0 = verts[ib].sz;
                        g_546bb2 = verts[ic].sz;
                        tpage = (uint16_t)(tw >> 12);
                        clutIdx = (uint32_t)(tw & 0x3ffu);
                        otz = (int32_t)verts[ia].sz / 4;
                        g_546bb8 = otz;
                        if (otz < 0) otz = 0;
                        if (otz > 0x7ff) otz = 0x7ff;

                        wr_u32(polyT + 0x04, verts[ia].color);
                        wr_u16(polyT + 0x08, (uint16_t)verts[ia].sx);
                        wr_u16(polyT + 0x0a, (uint16_t)verts[ia].sy);
                        wr_u16(polyT + 0x0c, rd_u16(pb + 0x12));
                        wr_u16(polyT + 0x0e, select_clut(clutIdx, otz));

                        wr_u32(polyT + 0x10, verts[ib].color);
                        wr_u16(polyT + 0x14, (uint16_t)verts[ib].sx);
                        wr_u16(polyT + 0x16, (uint16_t)verts[ib].sy);
                        wr_u16(polyT + 0x18, rd_u16(pb + 0x14));
                        wr_u16(polyT + 0x1a, tpage);

                        wr_u32(polyT + 0x1c, verts[ic].color);
                        wr_u16(polyT + 0x20, (uint16_t)verts[ic].sx);
                        wr_u16(polyT + 0x22, (uint16_t)verts[ic].sy);
                        wr_u16(polyT + 0x24, rd_u16(pb + 0x16));
                        polyT[0x07] = 0x34;

                        fn_454d20(&g_00a2d814[otz], polyT);
                        polyT += 0x28;
                        cntT++;
                        pb += 0xc;
                    }
                    pb += 0xc;
                }
            } else if ((sub & 1) && (wallBits & 4u)) {
                int32_t nMid = rd_s16(pb + 0xa);
                int32_t nExtraV, nColWords, w4, w6, w8, nTri;
                pb += nMid * 4 + 0xc;
                nExtraV = rd_s16(pb);
                nColWords = rd_s16(pb + nExtraV * 6 + 2);
                pb += nExtraV * 6 + nColWords * 2;
                w4 = rd_s16(pb + 4);
                if (w4 != 0) {
                    if (w4 & 0xff) pb += (w4 & 0xff) * 6 + 4;
                    if (w4 & ~0xff) pb += (w4 >> 8) * 6 + 4;
                }
                w6 = rd_s16(pb + 6);
                if (w6 != 0) {
                    if (w6 & 0xff) pb += (w6 & 0xff) * 8 + 2;
                    if (w6 & ~0xff) pb += (w6 >> 8) * 8 + 2;
                }
                w8 = rd_s16(pb + 8);
                pb += w8 * 14;
                nTri = rd_s16(pb + 0xa);
                pb += (nTri + 1) * 12;
            }
            wallBits >>= 1;
        }

        wallBits >>= 1;
        prevX = nextX;
        prevZ = nextZ;
    }

done:
    g_00a2d7f0 = polyQ;
    g_00a2d7f4 = polyT;
    g_00a2d7d8 = cntQ;
    g_00a2d7dc = cntT;
}
