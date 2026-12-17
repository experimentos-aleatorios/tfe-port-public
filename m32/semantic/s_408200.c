/* Imported semantic C from tfe-decomp-work/probes/screen_408200/BEST_DRAFT.c */
/* PORT NOTES:
 * Target: PC.EXE VA 0x00408200..0x004086ff (TU 0, 1280 B span).
 *
 * Per-segment proximity/visibility query against one AnimInfo record of the
 * g_00a2fa00 table (0x24-byte stride).  The record is marked busy (bit 0x20),
 * a mask pair is picked from flags&1, already-masked or empty records are
 * rejected, then the packed segment table is walked: each segment is
 * range-tested against the query rect, projected onto the segment axis and,
 * when visible, two angle endpoints are queued through fn_408140.
 *
 * Calling convention: __fastcall, ecx = rect, edx = radius,
 * stack args (id, unused, flags) -> ret 0xC.  The 5th argument is only ever
 * read as a byte, hence unsigned char.
 *
 * Table layout notes: segData points at packed shorts; the first two shorts
 * are the running origin (sx, sz) and each 5-short row is followed by
 * p[5] extra shorts when the low nibble of segFlags is set.  segFlags is
 * consumed 4 bits at a time, one nibble per segment.  AnimInfo.count holds
 * the segment count in its low nibble.
 *
 * The record origin (sx, sz) advances to the previous segment's head each
 * iteration, and the query box is projected onto the segment axis to decide
 * which of the two segment endpoints (or the origin) is the visible one.
 *
 * Compiler: MSVC 5.0 SP3 CL 11.00.7022 (/nologo /Gr /O2 /c).
 */

typedef struct Rect {
    int left;      /* +0x00 */
    int top;       /* +0x04 */
    int right;     /* +0x08 */
    int bottom;    /* +0x0c */
} Rect;

typedef struct AnimInfo {
    unsigned int flags;       /* +0x00 busy bit 0x20, mask bits */
    unsigned int count;       /* +0x04 low nibble = segment count */
    unsigned char pad08[0x10]; /* +0x08..+0x17 */
    unsigned int segFlags;    /* +0x18 nibble per segment */
    short *segData;           /* +0x1c packed segment table */
    int field20;              /* +0x20 */
} AnimInfo;                   /* stride 0x24 */

extern AnimInfo *g_00a2fa00;

extern int __fastcall fn_408140(short a, short b, short c, short d,
                                short e, short f, short g, short h);
extern int __fastcall fn_41ae40(int x);
extern int __fastcall fn_41ae90(int dx, int dy);

/* Decode one packed segment-table entry and return the next table offset. */
static __inline int walk(short *p, int a)
{
    int v, t;

    v = p[a];
    a += v;
    a += v * 2;
    v = p[a + 1];
    a += v;
    v = p[a + 2];
    if (v != 0) {
        t = v & 0xff;
        if (t != 0) {
            a += t;
            a = a + t * 2 + 2;
        }
        if (v & 0xff00) {
            v >>= 8;
            t = a + v;
            a = t + v * 2 + 2;
        }
    }
    v = p[a + 3];
    if (v != 0) {
        t = v & 0xff;
        if (t != 0)
            a = a + t * 4 + 1;
        if (v & 0xff00) {
            v >>= 8;
            a = a + v * 4 + 1;
        }
    }
    v = p[a + 4];
    a += v * 7;
    v = p[a + 5];
    a = a + v * 6 + 6;
    return a;
}

void __fastcall t_408200(Rect *rect, int radius, unsigned int id,
                         int unused, unsigned char flags)
{
    AnimInfo *e;
    unsigned int fl, maskBit, maskAnd, has, segFlags;
    short *p;
    int count, sx, sz;
    int segX, segZ, nz, nx, nibble;
    int dx, dz, distSq;
    int ediOff, eaxOff;
    int posX, posZ;
    int px, pz, lenSq, d2, t, c1, c2, b2, in1, in2;
    int ex, ez, fz, fx, out1, out2, a, b;

    e = &g_00a2fa00[id];
    fl = e->flags;
    if (fl & 0x20)
        return;
    g_00a2fa00[id].flags |= 0x20;

    if (!(flags & 1)) {
        maskBit = 0x10000;
        maskAnd = 0x48080000;
    } else {
        maskBit = 0x2000000;
        maskAnd = 0x400000;
    }
    maskAnd += 0x800;
    if (fl & maskBit)
        return;
    has = fl & maskAnd;
    if (e->segFlags == 0 && has == 0)
        return;

    p = e->segData;
    segFlags = e->segFlags;
    sx = *p++;
    sz = *p++;
    count = g_00a2fa00[id].count & 0xf;
    if (count <= 0)
        return;

    do {
        segX = p[0];
        segZ = p[1];
        nz = -p[2];
        nx = p[3];
        nibble = segFlags & 0xf;
        if (nibble != 0 || has != 0) {
            dx = rect->left - sx;
            dz = rect->right - sz;
            distSq = nz * dx + nx * dz;
            if (distSq >= 0 && distSq <= (radius << 12)) {
                if (has != 0)
                    goto project;
                ediOff = 6;
                if (segFlags & 1)
                    ediOff = walk(p, 12 + p[11] * 2);
                if (segFlags & 0xa)
                    eaxOff = walk(p, ediOff + 6 + p[ediOff + 5] * 2);
                else
                    eaxOff = ediOff;
                if (segFlags & 1) {
                    int lo = p[7] - 50;
                    int hi = p[9];
                    int y = rect->top;
                    if (y <= hi && y >= lo)
                        goto project;
                }
                if (segFlags & 2) {
                    int lo = p[ediOff + 1];
                    int hi = p[ediOff + 3];
                    int y = rect->top;
                    if (y <= hi && y >= lo)
                        goto project;
                }
                if (segFlags & 4) {
                    int lo = p[eaxOff + 1] - 50;
                    int hi = p[eaxOff + 3];
                    int y = rect->top;
                    if (y <= hi && y >= lo)
                        goto project;
                }
                goto next;

project:
                px = segX - sx;
                pz = segZ - sz;
                d2 = distSq >> 12;
                lenSq = px * px + pz * pz;
                if (lenSq != 0) {
                    t = pz * dz + px * dx;
                    c1 = fn_41ae40(radius * radius - d2 * d2) *
                         fn_41ae40(lenSq);
                    c2 = t - c1;
                    b2 = c1 + t;
                    if ((c2 < 0 && b2 < 0) || (c2 > lenSq && b2 > lenSq))
                        goto next;
                    in1 = (c2 >= 0 && c2 <= lenSq);
                    in2 = (b2 >= 0 && b2 <= lenSq);
                    posX = rect->left;
                    posZ = rect->right;
                    ex = b2 * px / lenSq + sx - posX;
                    ez = posZ - b2 * pz / lenSq - sz;
                    fz = posZ - c2 * pz / lenSq - sz;
                    fx = c2 * px / lenSq + sx - posX;
                    out1 = fn_41ae90(fx, fz);
                    out1 <<= 4;
                    out2 = fn_41ae90(ex, ez);
                    out2 <<= 4;
                    if (!in1 && !in2) {
                        a = fn_41ae90(segX - posX, posZ - segZ) << 4;
                    } else if (!in1) {
                        a = out2;
                    } else if (!in2) {
                        a = fn_41ae90(segX - posX, posZ - segZ) << 4;
                    } else {
                        a = out2;
                    }
                    b = in1 ? out1 : fn_41ae90(sx - posX, posZ - sz) << 4;
                    fn_408140((short)a, (short)b, (short)out2, (short)out1,
                              (short)nz, (short)nx, (short)segX, (short)segZ);
                }
            }
        }
next:
        p += 5;
        if (nibble != 0)
            p += p[0];
        segFlags >>= 4;
        sz = segZ;
        sx = segX;
    } while (--count != 0);
}
