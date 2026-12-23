#pragma once
#include <x86intrin.h>
#include <cpuid.h>
#include <stdlib.h>
#undef __cpuid
#define __cpuid(out, leaf) __cpuid_count((unsigned)(leaf), 0, (out)[0], (out)[1], (out)[2], (out)[3])
#define __cpuidex(out, leaf, sub) __cpuid_count((unsigned)(leaf), (unsigned)(sub), (out)[0], (out)[1], (out)[2], (out)[3])
#ifdef __cplusplus
#undef _BitScanReverse
#undef _BitScanForward
static inline unsigned char _BitScanReverse(unsigned long* idx, unsigned long mask) { uint32_t m = (uint32_t)mask; if (!m) return 0; *idx = 31 - __builtin_clz(m); return 1; }
static inline unsigned char _BitScanForward(unsigned long* idx, unsigned long mask) { uint32_t m = (uint32_t)mask; if (!m) return 0; *idx = __builtin_ctz(m); return 1; }
#endif
