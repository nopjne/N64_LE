#ifndef BE_CART_H
#define BE_CART_H

#include <stdint.h>

#define BE_CART_PHYS_BASE   0x10000000u
#define BE_CART_ROM_OFFSET  0x201000u

#define BE_LB_OFFS          8
#define BE_LH_OFFS          4
#define BE_LW_OFFS          2
#define BE_BUF_ALIGN_COUNT  8   /* cart buf offsets 0..7 from C */

typedef struct {
    uint64_t ldl_ldr_be0;
    uint64_t ldl_ldr_be1;
    uint32_t lb_be0[BE_LB_OFFS];
    uint32_t lb_be1[BE_LB_OFFS];
} be_ldl_lb_result_t;

typedef struct {
    uint32_t lh_be0[BE_LH_OFFS];
    uint32_t lh_be1[BE_LH_OFFS];
    uint32_t lw_be0[BE_LW_OFFS];
    uint32_t lw_be1[BE_LW_OFFS];
    uint64_t ld_be0;
    uint64_t ld_be1;
    uint32_t err;
    uint32_t cfg0;
    uint32_t cfg_after_clear;
    uint32_t cfg_after_set;
} be_load_result_t;

#define BE_LOAD_RESULT_CACHE_BYTES \
    (((sizeof(be_load_result_t) + 15u) / 16u) * 16u)

#define BE_LDL_LB_RESULT_CACHE_BYTES \
    (((sizeof(be_ldl_lb_result_t) + 15u) / 16u) * 16u)

typedef void (*be_load_test_fn)(const uint8_t *buf, be_load_result_t *out);
typedef void (*be_ldl_lb_test_fn)(const uint8_t *buf, be_ldl_lb_result_t *out);

#endif
