/* Cart ROM: run via KSEG1 (uncached) alias from C. */
    .set noreorder
    .set noat
    .set mips3

    .section .text.be_cart, "ax", @progbits
    .align 4

    .equ OFF_REG_BE0,     0
    .equ OFF_REG_BE1,     8
    .equ OFF_REG_BE0_RE,  16
    .equ OFF_REG_BE1_RE,  24
    .equ OFF_ERR,         32
    .equ OFF_CFG0,        36
    .equ OFF_CFG_CLR,     40
    .equ OFF_CFG_SET,     44
    .equ OFF_STATUS_RE,   48

    .equ SP_REG_BE0_RE,   8
    .equ SP_REG_BE1_RE,   16

    .globl be_ldl_ldr_test
    .globl be_ldl_ldr_test_end
    .ent be_ldl_ldr_test
be_ldl_ldr_test:
    /*
     * O32: $a0=buf, $a1=out.
     * Four LDL/LDR tests in order: BE0RE0, BE0RE1, BE1RE0, BE1RE1.
     * Results deferred until Config.BE=1 again.
     * $s0=buf $s1=out $s2=saved Status $s3=cfg0
     * $s4=reg_be0 $s5=reg_be1 $s6=cfg_clr $s7=cfg_set
     */
    addiu   $sp, $sp, -64
    sw      $ra, 60($sp)
    sw      $s0, 56($sp)
    sw      $s1, 52($sp)
    sw      $s2, 48($sp)
    sw      $s3, 44($sp)
    sw      $s4, 40($sp)
    sw      $s5, 36($sp)
    sw      $s6, 32($sp)
    sw      $s7, 28($sp)

    move    $s0, $4
    move    $s1, $5

    mfc0    $s2, $12
    mfc0    $s3, $16

    sw      $s3, OFF_CFG0($s1)

    /* Disable interrupts (Status.IE) */
    andi    $t0, $s2, 0xfffe
    mtc0    $t0, $12
    ehb

    /* --- BE=0, RE=0 --- */
    mfc0    $t0, $16
    lui     $at, 0xffff
    ori     $at, $at, 0x7fff
    and     $t0, $t0, $at
    mtc0    $t0, $16
    ehb
    nop
    nop
    mfc0    $s6, $16

    move    $t0, $zero
    ldl     $t0, 7($s0)
    ldr     $t0, 0($s0)
    move    $s4, $t0

    /* --- BE=0, RE=1 --- */
    mfc0    $t0, $12
    lui     $at, 0x0200
    or      $t0, $t0, $at
    mtc0    $t0, $12
    ehb
    mfc0    $t2, $12
    sw      $t2, OFF_STATUS_RE($s1)

    move    $t0, $zero
    ldl     $t0, 7($s0)
    ldr     $t0, 0($s0)
    sd      $t0, SP_REG_BE0_RE($sp)

    /* --- BE=1, RE=0 --- */
    mfc0    $t0, $12
    lui     $at, 0xfdff
    ori     $at, $at, 0xffff
    and     $t0, $t0, $at
    mtc0    $t0, $12
    ehb

    mfc0    $t0, $16
    ori     $at, $zero, 0x8000
    or      $t0, $t0, $at
    mtc0    $t0, $16
    ehb
    nop
    nop
    mfc0    $s7, $16

    move    $t0, $zero
    ldl     $t0, 7($s0)
    ldr     $t0, 0($s0)
    move    $s5, $t0

    /* --- BE=1, RE=1 --- */
    mfc0    $t0, $12
    lui     $at, 0x0200
    or      $t0, $t0, $at
    mtc0    $t0, $12
    ehb

    move    $t0, $zero
    ldl     $t0, 7($s0)
    ldr     $t0, 0($s0)
    sd      $t0, SP_REG_BE1_RE($sp)

    /* Config.BE=1: publish all LDL/LDR results */
    sd      $s4, OFF_REG_BE0($s1)
    sd      $s5, OFF_REG_BE1($s1)
    ld      $t0, SP_REG_BE0_RE($sp)
    sd      $t0, OFF_REG_BE0_RE($s1)
    ld      $t0, SP_REG_BE1_RE($sp)
    sd      $t0, OFF_REG_BE1_RE($s1)
    sw      $zero, OFF_ERR($s1)
    sw      $s6, OFF_CFG_CLR($s1)
    sw      $s7, OFF_CFG_SET($s1)

.Lrestore:
    mtc0    $s3, $16
    ehb
    mtc0    $s2, $12
    ehb

    lw      $ra, 60($sp)
    lw      $s0, 56($sp)
    lw      $s1, 52($sp)
    lw      $s2, 48($sp)
    lw      $s3, 44($sp)
    lw      $s4, 40($sp)
    lw      $s5, 36($sp)
    lw      $s6, 32($sp)
    lw      $s7, 28($sp)
    addiu   $sp, $sp, 64
    jr      $ra
    nop
    .end be_ldl_ldr_test

be_ldl_ldr_test_end:
