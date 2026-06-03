#ifndef BE_CART_H
#define BE_CART_H

#include <stdint.h>

/*
 * PI physical base for cartridge ROM (see N64brew memory map).
 * Uncached virtual: VirtualUncachedAddr(BE_CART_PHYS_BASE + offset) -> 0xB0xxxxxx
 */
#define BE_CART_PHYS_BASE   0x10000000u
/*
 * Offset of be_cart.bin in .z64 (PI phys = BE_CART_PHYS_BASE + this).
 * With n64tool --toc, -s 2M lands at file offset 0x201000.
 */
#define BE_CART_ROM_OFFSET  0x201000u

/* CP0 Status bit 25 (RE) */
#define CP0_STATUS_RE_BIT   25u
#define CP0_STATUS_RE_MASK  (1u << CP0_STATUS_RE_BIT)

typedef struct {
    uint64_t reg_be0;
    uint64_t reg_be1;
    uint64_t reg_be0_re;
    uint64_t reg_be1_re;
    uint32_t err;
    uint32_t cfg0;
    uint32_t cfg_after_clear;
    uint32_t cfg_after_set;
    uint32_t status_with_re;
} be_ldl_ldr_result_t;

/* R4300 D-cache ops: size must be a multiple of 16 bytes */
#define BE_LDL_LDR_RESULT_CACHE_BYTES \
    (((sizeof(be_ldl_ldr_result_t) + 15u) / 16u) * 16u)

typedef void (*be_ldl_ldr_fn)(const uint8_t *buf, be_ldl_ldr_result_t *out);

#endif
