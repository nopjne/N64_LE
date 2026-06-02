/* Cart ROM: run via KSEG1 (uncached) alias from C. */
    .set noreorder
    .set noat
    .set mips3

    .section .text.be_cart, "ax", @progbits
    .align 4

    .equ OFF_REG_BE0, 0
    .equ OFF_REG_BE1, 8
    .equ OFF_ERR,     16
    .equ OFF_CFG0,    20
    .equ OFF_CFG_CLR, 24
    .equ OFF_CFG_SET, 28

    .globl be_ldl_ldr_test
    .globl be_ldl_ldr_test_end
    .ent be_ldl_ldr_test
be_ldl_ldr_test:
    /*
     * O32 args: $a0 ($4) = buf, $a1 ($5) = out.
     * $s0=buf  $s1=out  $s2=saved Status  $s3=cfg0
     * $s4=reg_be0  $s5=reg_be1  $s6=cfg_after_clear  $s7=cfg_after_set
     * OFF_* written only after Config.BE is set again.
     */
    addiu   $sp, $sp, -48
    sw      $ra, 44($sp)
    sw      $s0, 40($sp)
    sw      $s1, 36($sp)
    sw      $s2, 32($sp)
    sw      $s3, 28($sp)
    sw      $s4, 24($sp)
    sw      $s5, 20($sp)
    sw      $s6, 16($sp)
    sw      $s7, 12($sp)

    move    $s0, $4
    move    $s1, $5

    lui     $t0, 0
    ori     $t0, $t0, 0x2
    sw      $t0, OFF_ERR($s1)

    mfc0    $s2, $12
    mfc0    $s3, $16

    sw      $s3, OFF_CFG0($s1)

    /* Disable interrupts (Status.IE) */
    andi    $t0, $s2, 0xfffe
    mtc0    $t0, $12
    ehb

    ori     $t0, $zero, 0x3
    sw      $t0, OFF_ERR($s1)

    /* Clear Config.BE (bit 15) */
    mfc0    $t0, $16
    lui     $at, 0xffff
    ori     $at, $at, 0x7fff
    and     $t0, $t0, $at
    mtc0    $t0, $16
    ehb
    nop
    nop
    mfc0    $s6, $16

    /* LDL/LDR with BE=0 */
    move    $t0, $zero
    ldl     $t0, 7($s0)
    ldr     $t0, 0($s0)
    move    $s4, $t0

    /* Set Config.BE */
    mfc0    $t0, $16
    ori     $at, $zero, 0x8000
    or      $t0, $t0, $at
    mtc0    $t0, $16
    ehb
    nop
    nop
    mfc0    $s7, $16

    /* LDL/LDR with BE=1 */
    move    $t0, $zero
    ldl     $t0, 7($s0)
    ldr     $t0, 0($s0)
    move    $s5, $t0

    /* BE set again: publish deferred results */
    sd      $s4, OFF_REG_BE0($s1)
    sd      $s5, OFF_REG_BE1($s1)
    sw      $zero, OFF_ERR($s1)
    sw      $s6, OFF_CFG_CLR($s1)
    sw      $s7, OFF_CFG_SET($s1)

.Lrestore:
    mtc0    $s3, $16
    ehb
    mtc0    $s2, $12
    ehb

    lw      $ra, 44($sp)
    lw      $s0, 40($sp)
    lw      $s1, 36($sp)
    lw      $s2, 32($sp)
    lw      $s3, 28($sp)
    lw      $s4, 24($sp)
    lw      $s5, 20($sp)
    lw      $s6, 16($sp)
    lw      $s7, 12($sp)
    addiu   $sp, $sp, 48
    jr      $ra
    nop
    .end be_ldl_ldr_test

be_ldl_ldr_test_end:
