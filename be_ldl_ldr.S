/* Cart ROM: run via KSEG1 (uncached) alias from C.
 * Internal calls use bal (PC-relative); jal would jump to low KSEG1.
 * Nested bal clobbers $ra, so test_* saves the caller link in $t9. */
    .set noreorder
    .set noat
    .set mips3

    .section .text.be_cart, "ax", @progbits
    .align 4

    .equ OFF_LDL_BE0,     0
    .equ OFF_LDL_BE1,     8
    .equ OFF_LB_BE0,      16
    .equ OFF_LB_BE1,      48
    .equ OFF_LH_BE0,      0
    .equ OFF_LH_BE1,      16
    .equ OFF_LW_BE0,      32
    .equ OFF_LW_BE1,      40
    .equ OFF_LD_BE0,      48
    .equ OFF_LD_BE1,      56
    .equ OFF_ERR,         64
    .equ OFF_CFG0,        68
    .equ OFF_CFG_CLR,     72
    .equ OFF_CFG_SET,     76

    .globl be_ldl_ldr_test
    .globl be_ldl_lb_test
    .globl be_ldl_ldr_test_end
    .ent be_ldl_ldr_test
be_ldl_ldr_test:
    /*
     * O32: $a0=buf, $a1=out.
     * Load tests: no stores while Config.BE=0; *out written only after BE=1.
     * test_sb_write: cached SB store while BE=0.
     * test_sb_write_uncached: uncached SB store while BE=0 (runs last).
     */
    addiu   $sp, $sp, -32
    sw      $ra, 28($sp)
    sw      $s0, 24($sp)
    sw      $s1, 20($sp)
    sw      $s2, 16($sp)
    sw      $s3, 12($sp)

    move    $s0, $4
    move    $s1, $5

    mfc0    $s2, $12
    mfc0    $s3, $16
    andi    $t0, $s2, 0xfffe
    mtc0    $t0, $12
    ehb

    sw      $zero, OFF_ERR($s1)
    sw      $s3, OFF_CFG0($s1)

    bal     be_clear
    nop
    mfc0    $t6, $16

    bal     be_set
    nop
    mfc0    $t7, $16
    sw      $t6, OFF_CFG_CLR($s1)
    sw      $t7, OFF_CFG_SET($s1)

    bal     test_lw
    nop
    bal     test_lh
    nop
    bal     test_ld
    nop
    bal     test_sb_write
    nop
    bal     test_sb_write_uncached
    nop
    
    mtc0    $s3, $16
    ehb
    mtc0    $s2, $12
    ehb

    lw      $ra, 28($sp)
    lw      $s0, 24($sp)
    lw      $s1, 20($sp)
    lw      $s2, 16($sp)
    lw      $s3, 12($sp)
    addiu   $sp, $sp, 32
    jr      $ra
    nop
    .end be_ldl_ldr_test

    /*
     * LDL/LDR + LB only. C calls 8x with buf = pattern + offset 0..7.
     * O32: $a0=buf, $a1=out (be_ldl_lb_result_t).
     */
    .ent be_ldl_lb_test
be_ldl_lb_test:
    addiu   $sp, $sp, -32
    sw      $ra, 28($sp)
    sw      $s0, 24($sp)
    sw      $s1, 20($sp)
    sw      $s2, 16($sp)
    sw      $s3, 12($sp)

    move    $s0, $4
    move    $s1, $5

    mfc0    $s2, $12
    mfc0    $s3, $16
    andi    $t0, $s2, 0xfffe
    mtc0    $t0, $12
    ehb

    bal     test_ldl_ldr
    nop
    bal     test_lb
    nop

    mtc0    $s3, $16
    ehb
    mtc0    $s2, $12
    ehb

    lw      $ra, 28($sp)
    lw      $s0, 24($sp)
    lw      $s1, 20($sp)
    lw      $s2, 16($sp)
    lw      $s3, 12($sp)
    addiu   $sp, $sp, 32
    jr      $ra
    nop
    .end be_ldl_lb_test

    .ent be_clear
be_clear:
    mfc0    $k0, $16
    lui     $k1, 0xffff
    ori     $k1, $k1, 0x7fff
    and     $k0, $k0, $k1
    mtc0    $k0, $16
    ehb
    nop
    nop
    jr      $ra
    nop
    .end be_clear

    .ent be_set
be_set:
    mfc0    $k0, $16
    nop
    nop
    ori     $k1, $zero, 0x8000
    nop
    nop
    or      $k0, $k0, $k1
    nop
    nop
    mtc0    $k0, $16
    nop
    nop
    ehb
    nop
    nop
    jr      $ra
    nop
    .end be_set

    .ent test_ldl_ldr
test_ldl_ldr:
    move    $t9, $ra
    bal     be_clear
    nop
    move    $t0, $zero
    nop
    nop
    lwl     $t0, 7($s0)
    lwr     $t0, 4($s0)
    lwl     $t1, 3($s0)
    lwr     $t1, 0($s0)
    dsll32   $t0, $t0, 0
    or      $t0, $t0, $t1
    nop
    bal     be_set
    nop
    sd      $t0, OFF_LDL_BE0($s1)
    move    $t0, $zero
    ldl     $t0, 7($s0)
    ldr     $t0, 0($s0)
    sd      $t0, OFF_LDL_BE1($s1)
    jr      $t9
    nop
    .end test_ldl_ldr

    .ent test_lw
test_lw:
    move    $t9, $ra
    bal     be_clear
    nop
    nop
    nop
    lw      $t0, 0($s0)
    nop
    nop
    lw      $t1, 4($s0)
    nop
    nop
    bal     be_set
    nop
    sw      $t0, OFF_LW_BE0($s1)
    sw      $t1, OFF_LW_BE0+4($s1)
    lw      $t0, 0($s0)
    lw      $t1, 4($s0)
    sw      $t0, OFF_LW_BE1($s1)
    sw      $t1, OFF_LW_BE1+4($s1)
    jr      $t9
    nop
    .end test_lw

    .ent test_lh
test_lh:
    move    $t9, $ra
    bal     be_clear
    nop
    nop
    nop
    lh      $t0, 0($s0)
    nop
    nop
    lh      $t1, 2($s0)
    nop
    nop
    lh      $t2, 4($s0)
    nop
    nop
    lh      $t3, 6($s0)
    nop
    nop
    bal     be_set
    nop
    sw      $t0, OFF_LH_BE0($s1)
    sw      $t1, OFF_LH_BE0+4($s1)
    sw      $t2, OFF_LH_BE0+8($s1)
    sw      $t3, OFF_LH_BE0+12($s1)
    lh      $t0, 0($s0)
    lh      $t1, 2($s0)
    lh      $t2, 4($s0)
    lh      $t3, 6($s0)
    sw      $t0, OFF_LH_BE1($s1)
    sw      $t1, OFF_LH_BE1+4($s1)
    sw      $t2, OFF_LH_BE1+8($s1)
    sw      $t3, OFF_LH_BE1+12($s1)
    jr      $t9
    nop
    .end test_lh

    .ent test_lb
test_lb:
    move    $t9, $ra
    bal     be_clear
    nop
    nop
    nop
    lb      $t0, 0($s0)
    nop
    nop
    lb      $t1, 1($s0)
    nop
    nop
    lb      $t2, 2($s0)
    nop
    nop
    lb      $t3, 3($s0)
    nop
    nop
    lb      $t4, 4($s0)
    nop
    nop
    lb      $t5, 5($s0)
    nop
    nop
    lb      $t6, 6($s0)
    nop
    nop
    lb      $t7, 7($s0)
    nop
    nop
    bal     be_set
    nop
    sw      $t0, OFF_LB_BE0($s1)
    sw      $t1, OFF_LB_BE0+4($s1)
    sw      $t2, OFF_LB_BE0+8($s1)
    sw      $t3, OFF_LB_BE0+12($s1)
    sw      $t4, OFF_LB_BE0+16($s1)
    sw      $t5, OFF_LB_BE0+20($s1)
    sw      $t6, OFF_LB_BE0+24($s1)
    sw      $t7, OFF_LB_BE0+28($s1)
    lb      $t0, 0($s0)
    lb      $t1, 1($s0)
    lb      $t2, 2($s0)
    lb      $t3, 3($s0)
    lb      $t4, 4($s0)
    lb      $t5, 5($s0)
    lb      $t6, 6($s0)
    lb      $t7, 7($s0)
    sw      $t0, OFF_LB_BE1($s1)
    sw      $t1, OFF_LB_BE1+4($s1)
    sw      $t2, OFF_LB_BE1+8($s1)
    sw      $t3, OFF_LB_BE1+12($s1)
    sw      $t4, OFF_LB_BE1+16($s1)
    sw      $t5, OFF_LB_BE1+20($s1)
    sw      $t6, OFF_LB_BE1+24($s1)
    sw      $t7, OFF_LB_BE1+28($s1)
    jr      $t9
    nop
    .end test_lb

    .ent test_ld
test_ld:
    move    $t9, $ra
    bal     be_clear
    nop
    nop
    nop
    ld      $t0, 0($s0)
    nop
    nop
    move    $t8, $t0
    bal     be_set
    nop
    sd      $t8, OFF_LD_BE0($s1)
    ld      $t0, 0($s0)
    sd      $t0, OFF_LD_BE1($s1)
    jr      $t9
    nop
    .end test_ld

    .ent test_sb_write
test_sb_write:
    move    $t9, $ra
    lui     $t1, 0x2000
    subu    $t1, $s0, $t1
    bal     be_clear
    nop
    ori     $t0, $zero, 0xC8
    nop
    nop
    sb      $t0, 0xc($t1)
    nop
    nop
    ori     $t0, $zero, 0xC9
    nop
    nop
    sb      $t0, 0x8($t1)
    nop
    nop
    bal     be_set
    nop
    jr      $t9
    nop
    .end test_sb_write

    .ent test_sb_write_uncached
test_sb_write_uncached:
    move    $t9, $ra
    addiu   $t1, $s0, -16           # uncached alias of prefix (test_buf base)
    bal     be_clear
    nop
    ori     $t0, $zero, 0xC8
    nop
    nop
    sb      $t0, 0xc($t1)           # store via uncached (KSEG1) alias
    nop
    nop
    bal     be_set
    nop
    jr      $t9
    nop
    .end test_sb_write_uncached

be_ldl_ldr_test_end:
