#ifndef BE_CART_H
#define BE_CART_H

#include <stdint.h>

/*
 * PI physical base for cartridge ROM (see N64brew memory map).
 * Uncached virtual: VirtualUncachedAddr(BE_CART_PHYS_BASE + offset) -> 0xB0xxxxxx
 */
#define BE_CART_PHYS_BASE   0x10000000u
/* Offset of be_cart.bin in .z64 (must match Makefile BE_CART_ROM_OFFSET). */
#define BE_CART_ROM_OFFSET  0x200000u

typedef struct {
    uint64_t reg_be0;
    uint64_t reg_be1;
    uint32_t err;
    uint32_t cfg0;
    uint32_t cfg_after_clear;
    uint32_t cfg_after_set;
} be_ldl_ldr_result_t;

typedef void (*be_ldl_ldr_fn)(const uint8_t *buf, be_ldl_ldr_result_t *out);

#endif
