#ifndef TFE_COMMON_H
#define TFE_COMMON_H

/*
 * Clean shared base declarations for consolidated TUs (work/tu_merges/include).
 * All offsets/layouts verified against game/PC.EXE disassembly and exact src/ units.
 */

#ifdef __cplusplus
extern "C" {
#endif

/* Common engine logger (varargs printf-style, cdecl) */
extern int __cdecl fn_45b2b0(int level, const char *fmt, ...);

#ifdef __cplusplus
}
#endif

#endif /* TFE_COMMON_H */
