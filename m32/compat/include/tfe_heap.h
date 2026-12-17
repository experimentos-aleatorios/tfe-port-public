#ifndef TFE_HEAP_H
#define TFE_HEAP_H

/*
 * Clean shared Libsys arena allocator structs (TU 27 g05: 0x45e8c0..0x45ef60).
 * Verified against game/PC.EXE:
 *   - MemBlock (0x14 B header before payload):
 *       +0x00 size, +0x04 next, +0x08 prev, +0x0c state (1=top/grow-down, 2=base/grow-up), +0x10 pad.
 *     Note: t_45e8c0.c previously mislabeled these 4 fields as next/prev/size/type.
 *   - HeapSlot (0x20 B entry in g_00a84700[200] == 1600 dwords):
 *       +0x00 totalSize, +0x04 mode (0=grow up, 1=grow down), +0x08 list0 (base),
 *       +0x0c list1 (top), +0x10 magic ('HEAP' = 0x48454150), +0x14 pad[3].
 */

typedef struct MemBlock {
    int size;                 /* +0x00 payload size (0 on sentinels) */
    struct MemBlock *next;    /* +0x04 */
    struct MemBlock *prev;    /* +0x08 */
    int state;                /* +0x0c: 1 = top/down sentinel, 2 = base/up sentinel */
    int pad10;                /* +0x10 */
    unsigned char data[4];    /* +0x14 payload */
} MemBlock;

typedef struct HeapSlot {
    long totalSize;           /* +0x00 */
    long mode;                /* +0x04: 0 = grow up, 1 = grow down */
    MemBlock *list0;          /* +0x08 lowest sentinel (base) */
    MemBlock *list1;          /* +0x0c highest sentinel (top) */
    long magic;               /* +0x10 'HEAP' (0x48454150), 0 => unused */
    long pad[3];              /* +0x14..+0x1f */
} HeapSlot;                   /* sizeof == 0x20 */

#endif /* TFE_HEAP_H */
