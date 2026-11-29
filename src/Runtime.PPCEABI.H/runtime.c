const double __constants[3] = {0.0, 4294967296.0, 2147483648.0};

asm unsigned int __cvt_fp2unsigned(register double value)
{
    nofralloc
    stwu r1, -16(r1)
    lis r4, __constants@h
    ori r4, r4, __constants@l
    li r3, 0
    lfd f0, 0(r4)
    lfd f3, 8(r4)
    lfd f4, 16(r4)
    fcmpu cr0, f1, f0
    fcmpu cr6, f1, f3
    blt cvt_return
    subi r3, r3, 1
    bge cr6, cvt_return
    fcmpu cr7, f1, f4
    fmr f2, f1
    blt cr7, cvt_convert
    fsub f2, f1, f4
cvt_convert:
    fctiwz f2, f2
    stfd f2, 8(r1)
    lwz r3, 12(r1)
    blt cr7, cvt_return
    addis r3, r3, 0x8000
cvt_return:
    addi r1, r1, 16
    blr
}

extern void _savefpr_14(void);
extern void _savefpr_15(void);
extern void _savefpr_16(void);
extern void _savefpr_17(void);
extern void _savefpr_18(void);
extern void _savefpr_19(void);
extern void _savefpr_20(void);
extern void _savefpr_21(void);
extern void _savefpr_22(void);
extern void _savefpr_23(void);
extern void _savefpr_24(void);
extern void _savefpr_25(void);
extern void _savefpr_26(void);
extern void _savefpr_27(void);
extern void _savefpr_28(void);
extern void _savefpr_29(void);
extern void _savefpr_30(void);
extern void _savefpr_31(void);
extern void _restfpr_14(void);
extern void _restfpr_15(void);
extern void _restfpr_16(void);
extern void _restfpr_17(void);
extern void _restfpr_18(void);
extern void _restfpr_19(void);
extern void _restfpr_20(void);
extern void _restfpr_21(void);
extern void _restfpr_22(void);
extern void _restfpr_23(void);
extern void _restfpr_24(void);
extern void _restfpr_25(void);
extern void _restfpr_26(void);
extern void _restfpr_27(void);
extern void _restfpr_28(void);
extern void _restfpr_29(void);
extern void _restfpr_30(void);
extern void _restfpr_31(void);
extern void _savegpr_14(void);
extern void _savegpr_15(void);
extern void _savegpr_16(void);
extern void _savegpr_17(void);
extern void _savegpr_18(void);
extern void _savegpr_19(void);
extern void _savegpr_20(void);
extern void _savegpr_21(void);
extern void _savegpr_22(void);
extern void _savegpr_23(void);
extern void _savegpr_24(void);
extern void _savegpr_25(void);
extern void _savegpr_26(void);
extern void _savegpr_27(void);
extern void _savegpr_28(void);
extern void _savegpr_29(void);
extern void _savegpr_30(void);
extern void _savegpr_31(void);
extern void _restgpr_14(void);
extern void _restgpr_15(void);
extern void _restgpr_16(void);
extern void _restgpr_17(void);
extern void _restgpr_18(void);
extern void _restgpr_19(void);
extern void _restgpr_20(void);
extern void _restgpr_21(void);
extern void _restgpr_22(void);
extern void _restgpr_23(void);
extern void _restgpr_24(void);
extern void _restgpr_25(void);
extern void _restgpr_26(void);
extern void _restgpr_27(void);
extern void _restgpr_28(void);
extern void _restgpr_29(void);
extern void _restgpr_30(void);
extern void _restgpr_31(void);

asm void __save_fpr(void)
{
    nofralloc
    entry _savefpr_14
    stfd f14, -144(r11)
    entry _savefpr_15
    stfd f15, -136(r11)
    entry _savefpr_16
    stfd f16, -128(r11)
    entry _savefpr_17
    stfd f17, -120(r11)
    entry _savefpr_18
    stfd f18, -112(r11)
    entry _savefpr_19
    stfd f19, -104(r11)
    entry _savefpr_20
    stfd f20, -96(r11)
    entry _savefpr_21
    stfd f21, -88(r11)
    entry _savefpr_22
    stfd f22, -80(r11)
    entry _savefpr_23
    stfd f23, -72(r11)
    entry _savefpr_24
    stfd f24, -64(r11)
    entry _savefpr_25
    stfd f25, -56(r11)
    entry _savefpr_26
    stfd f26, -48(r11)
    entry _savefpr_27
    stfd f27, -40(r11)
    entry _savefpr_28
    stfd f28, -32(r11)
    entry _savefpr_29
    stfd f29, -24(r11)
    entry _savefpr_30
    stfd f30, -16(r11)
    entry _savefpr_31
    stfd f31, -8(r11)
    blr
}

asm void __restore_fpr(void)
{
    nofralloc
    entry _restfpr_14
    lfd f14, -144(r11)
    entry _restfpr_15
    lfd f15, -136(r11)
    entry _restfpr_16
    lfd f16, -128(r11)
    entry _restfpr_17
    lfd f17, -120(r11)
    entry _restfpr_18
    lfd f18, -112(r11)
    entry _restfpr_19
    lfd f19, -104(r11)
    entry _restfpr_20
    lfd f20, -96(r11)
    entry _restfpr_21
    lfd f21, -88(r11)
    entry _restfpr_22
    lfd f22, -80(r11)
    entry _restfpr_23
    lfd f23, -72(r11)
    entry _restfpr_24
    lfd f24, -64(r11)
    entry _restfpr_25
    lfd f25, -56(r11)
    entry _restfpr_26
    lfd f26, -48(r11)
    entry _restfpr_27
    lfd f27, -40(r11)
    entry _restfpr_28
    lfd f28, -32(r11)
    entry _restfpr_29
    lfd f29, -24(r11)
    entry _restfpr_30
    lfd f30, -16(r11)
    entry _restfpr_31
    lfd f31, -8(r11)
    blr
}

asm void __save_gpr(void)
{
    nofralloc
    entry _savegpr_14
    stw r14, -72(r11)
    entry _savegpr_15
    stw r15, -68(r11)
    entry _savegpr_16
    stw r16, -64(r11)
    entry _savegpr_17
    stw r17, -60(r11)
    entry _savegpr_18
    stw r18, -56(r11)
    entry _savegpr_19
    stw r19, -52(r11)
    entry _savegpr_20
    stw r20, -48(r11)
    entry _savegpr_21
    stw r21, -44(r11)
    entry _savegpr_22
    stw r22, -40(r11)
    entry _savegpr_23
    stw r23, -36(r11)
    entry _savegpr_24
    stw r24, -32(r11)
    entry _savegpr_25
    stw r25, -28(r11)
    entry _savegpr_26
    stw r26, -24(r11)
    entry _savegpr_27
    stw r27, -20(r11)
    entry _savegpr_28
    stw r28, -16(r11)
    entry _savegpr_29
    stw r29, -12(r11)
    entry _savegpr_30
    stw r30, -8(r11)
    entry _savegpr_31
    stw r31, -4(r11)
    blr
}

asm void __restore_gpr(void)
{
    nofralloc
    entry _restgpr_14
    lwz r14, -72(r11)
    entry _restgpr_15
    lwz r15, -68(r11)
    entry _restgpr_16
    lwz r16, -64(r11)
    entry _restgpr_17
    lwz r17, -60(r11)
    entry _restgpr_18
    lwz r18, -56(r11)
    entry _restgpr_19
    lwz r19, -52(r11)
    entry _restgpr_20
    lwz r20, -48(r11)
    entry _restgpr_21
    lwz r21, -44(r11)
    entry _restgpr_22
    lwz r22, -40(r11)
    entry _restgpr_23
    lwz r23, -36(r11)
    entry _restgpr_24
    lwz r24, -32(r11)
    entry _restgpr_25
    lwz r25, -28(r11)
    entry _restgpr_26
    lwz r26, -24(r11)
    entry _restgpr_27
    lwz r27, -20(r11)
    entry _restgpr_28
    lwz r28, -16(r11)
    entry _restgpr_29
    lwz r29, -12(r11)
    entry _restgpr_30
    lwz r30, -8(r11)
    entry _restgpr_31
    lwz r31, -4(r11)
    blr
}

asm unsigned long long __div2u(register unsigned long long dividend,
                                 register unsigned long long divisor)
{
    nofralloc
    cmpwi r3, 0
    cntlzw r0, r3
    cntlzw r9, r4
    bne divu_dividend_known
    addi r0, r9, 32
divu_dividend_known:
    cmpwi r5, 0
    cntlzw r9, r5
    cntlzw r10, r6
    bne divu_divisor_known
    addi r9, r10, 32
divu_divisor_known:
    cmpw r0, r9
    subfic r10, r0, 64
    bgt divu_zero
    addi r9, r9, 1
    subfic r9, r9, 64
    add r0, r0, r9
    subf r9, r9, r10
    mtctr r9
    cmpwi r9, 32
    subi r7, r9, 32
    blt divu_partial_remainder
    srw r8, r3, r7
    li r7, 0
    b divu_aligned_remainder
divu_partial_remainder:
    srw r8, r4, r9
    subfic r7, r9, 32
    slw r7, r3, r7
    or r8, r8, r7
    srw r7, r3, r9
divu_aligned_remainder:
    cmpwi r0, 32
    subic r9, r0, 32
    blt divu_partial_quotient
    slw r3, r4, r9
    li r4, 0
    b divu_loop
divu_partial_quotient:
    slw r3, r3, r0
    subfic r9, r0, 32
    srw r9, r4, r9
    or r3, r3, r9
    slw r4, r4, r0
divu_loop:
    li r10, -1
    addic r7, r7, 0
divu_next:
    adde r4, r4, r4
    adde r3, r3, r3
    adde r8, r8, r8
    adde r7, r7, r7
    subfc r0, r6, r8
    subfe. r9, r5, r7
    blt divu_no_subtract
    mr r8, r0
    mr r7, r9
    addic r0, r10, 1
divu_no_subtract:
    bdnz divu_next
    adde r4, r4, r4
    adde r3, r3, r3
    blr
divu_zero:
    li r4, 0
    li r3, 0
    blr
}

asm long long __div2i(register long long dividend, register long long divisor)
{
    nofralloc
    stwu r1, -16(r1)
    clrrwi. r9, r3, 31
    beq divi_dividend_positive
    subfic r4, r4, 0
    subfze r3, r3
divi_dividend_positive:
    stw r9, 8(r1)
    clrrwi. r10, r5, 31
    beq divi_divisor_positive
    subfic r6, r6, 0
    subfze r5, r5
divi_divisor_positive:
    stw r10, 12(r1)
    cmpwi r3, 0
    cntlzw r0, r3
    cntlzw r9, r4
    bne divi_dividend_known
    addi r0, r9, 32
divi_dividend_known:
    cmpwi r5, 0
    cntlzw r9, r5
    cntlzw r10, r6
    bne divi_divisor_known
    addi r9, r10, 32
divi_divisor_known:
    cmpw r0, r9
    subfic r10, r0, 64
    bgt divi_zero
    addi r9, r9, 1
    subfic r9, r9, 64
    add r0, r0, r9
    subf r9, r9, r10
    mtctr r9
    cmpwi r9, 32
    subi r7, r9, 32
    blt divi_partial_remainder
    srw r8, r3, r7
    li r7, 0
    b divi_aligned_remainder
divi_partial_remainder:
    srw r8, r4, r9
    subfic r7, r9, 32
    slw r7, r3, r7
    or r8, r8, r7
    srw r7, r3, r9
divi_aligned_remainder:
    cmpwi r0, 32
    subic r9, r0, 32
    blt divi_partial_quotient
    slw r3, r4, r9
    li r4, 0
    b divi_loop
divi_partial_quotient:
    slw r3, r3, r0
    subfic r9, r0, 32
    srw r9, r4, r9
    or r3, r3, r9
    slw r4, r4, r0
divi_loop:
    li r10, -1
    addic r7, r7, 0
divi_next:
    adde r4, r4, r4
    adde r3, r3, r3
    adde r8, r8, r8
    adde r7, r7, r7
    subfc r0, r6, r8
    subfe. r9, r5, r7
    blt divi_no_subtract
    mr r8, r0
    mr r7, r9
    addic r0, r10, 1
divi_no_subtract:
    bdnz divi_next
    adde r4, r4, r4
    adde r3, r3, r3
    lwz r9, 8(r1)
    lwz r10, 12(r1)
    xor. r7, r9, r10
    beq divi_done
    cmpwi r9, 0
    subfic r4, r4, 0
    subfze r3, r3
    b divi_done
divi_zero:
    li r4, 0
    li r3, 0
divi_done:
    addi r1, r1, 16
    blr
}

asm unsigned long long __mod2u(register unsigned long long dividend,
                                 register unsigned long long divisor)
{
    nofralloc
    cmpwi r3, 0
    cntlzw r0, r3
    cntlzw r9, r4
    bne modu_dividend_known
    addi r0, r9, 32
modu_dividend_known:
    cmpwi r5, 0
    cntlzw r9, r5
    cntlzw r10, r6
    bne modu_divisor_known
    addi r9, r10, 32
modu_divisor_known:
    cmpw r0, r9
    subfic r10, r0, 64
    bgtlr
    addi r9, r9, 1
    subfic r9, r9, 64
    add r0, r0, r9
    subf r9, r9, r10
    mtctr r9
    cmpwi r9, 32
    subi r7, r9, 32
    blt modu_partial_remainder
    srw r8, r3, r7
    li r7, 0
    b modu_aligned_remainder
modu_partial_remainder:
    srw r8, r4, r9
    subfic r7, r9, 32
    slw r7, r3, r7
    or r8, r8, r7
    srw r7, r3, r9
modu_aligned_remainder:
    cmpwi r0, 32
    subic r9, r0, 32
    blt modu_partial_quotient
    slw r3, r4, r9
    li r4, 0
    b modu_loop
modu_partial_quotient:
    slw r3, r3, r0
    subfic r9, r0, 32
    srw r9, r4, r9
    or r3, r3, r9
    slw r4, r4, r0
modu_loop:
    li r10, -1
    addic r7, r7, 0
modu_next:
    adde r4, r4, r4
    adde r3, r3, r3
    adde r8, r8, r8
    adde r7, r7, r7
    subfc r0, r6, r8
    subfe. r9, r5, r7
    blt modu_no_subtract
    mr r8, r0
    mr r7, r9
    addic r0, r10, 1
modu_no_subtract:
    bdnz modu_next
    mr r4, r8
    mr r3, r7
    blr
    blr
}

asm long long __mod2i(register long long dividend, register long long divisor)
{
    nofralloc
    cmpwi cr7, r3, 0
    bge cr7, modi_dividend_positive
    subfic r4, r4, 0
    subfze r3, r3
modi_dividend_positive:
    cmpwi r5, 0
    bge modi_divisor_positive
    subfic r6, r6, 0
    subfze r5, r5
modi_divisor_positive:
    cmpwi r3, 0
    cntlzw r0, r3
    cntlzw r9, r4
    bne modi_dividend_known
    addi r0, r9, 32
modi_dividend_known:
    cmpwi r5, 0
    cntlzw r9, r5
    cntlzw r10, r6
    bne modi_divisor_known
    addi r9, r10, 32
modi_divisor_known:
    cmpw r0, r9
    subfic r10, r0, 64
    bgt modi_zero
    addi r9, r9, 1
    subfic r9, r9, 64
    add r0, r0, r9
    subf r9, r9, r10
    mtctr r9
    cmpwi r9, 32
    subi r7, r9, 32
    blt modi_partial_remainder
    srw r8, r3, r7
    li r7, 0
    b modi_aligned_remainder
modi_partial_remainder:
    srw r8, r4, r9
    subfic r7, r9, 32
    slw r7, r3, r7
    or r8, r8, r7
    srw r7, r3, r9
modi_aligned_remainder:
    cmpwi r0, 32
    subic r9, r0, 32
    blt modi_partial_quotient
    slw r3, r4, r9
    li r4, 0
    b modi_loop
modi_partial_quotient:
    slw r3, r3, r0
    subfic r9, r0, 32
    srw r9, r4, r9
    or r3, r3, r9
    slw r4, r4, r0
modi_loop:
    li r10, -1
    addic r7, r7, 0
modi_next:
    adde r4, r4, r4
    adde r3, r3, r3
    adde r8, r8, r8
    adde r7, r7, r7
    subfc r0, r6, r8
    subfe. r9, r5, r7
    blt modi_no_subtract
    mr r8, r0
    mr r7, r9
    addic r0, r10, 1
modi_no_subtract:
    bdnz modi_next
    mr r4, r8
    mr r3, r7
modi_zero:
    bgelr cr7
    subfic r4, r4, 0
    subfze r3, r3
    blr
}

asm unsigned long long __shl2i(register unsigned long long value, register unsigned long shift)
{
    nofralloc
    subfic r8, r5, 32
    subic r9, r5, 32
    slw r3, r3, r5
    srw r10, r4, r8
    or r3, r3, r10
    slw r10, r4, r9
    or r3, r3, r10
    slw r4, r4, r5
    blr
}

asm unsigned long long __shr2u(register unsigned long long value, register unsigned long shift)
{
    nofralloc
    subfic r8, r5, 32
    subic r9, r5, 32
    srw r4, r4, r5
    slw r10, r3, r8
    or r4, r4, r10
    srw r10, r3, r9
    or r4, r4, r10
    srw r3, r3, r5
    blr
}

asm long long __shr2i(register long long value, register unsigned long shift)
{
    nofralloc
    subfic r8, r5, 32
    subic. r9, r5, 32
    srw r4, r4, r5
    slw r10, r3, r8
    or r4, r4, r10
    sraw r10, r3, r9
    ble shr2i_high_done
    or r4, r4, r10
shr2i_high_done:
    sraw r3, r3, r5
    blr
}

asm unsigned long long __cvt_dbl_usll(register double value)
{
    nofralloc
    stwu r1, -16(r1)
    stfd f1, 8(r1)
    lwz r3, 8(r1)
    lwz r4, 12(r1)
    extrwi r5, r3, 11, 1
    cmplwi r5, 0x3FF
    bge cvt_exponent_valid
    li r3, 0
    li r4, 0
    b cvt_done
cvt_exponent_valid:
    mr r6, r3
    clrlwi r3, r3, 12
    oris r3, r3, 0x10
    subi r5, r5, 0x433
    cmpwi r5, 0
    bge cvt_shift_left
    neg r5, r5
    subfic r8, r5, 32
    subic r9, r5, 32
    srw r4, r4, r5
    slw r10, r3, r8
    or r4, r4, r10
    srw r10, r3, r9
    or r4, r4, r10
    srw r3, r3, r5
    b cvt_sign
cvt_shift_left:
    cmpwi r5, 10
    ble+ cvt_shift_left_small
    clrrwi. r6, r6, 31
    beq cvt_overflow_positive
    lis r3, 0x8000
    li r4, 0
    b cvt_done
cvt_overflow_positive:
    lis r3, 0x7FFF
    ori r3, r3, 0xFFFF
    li r4, -1
    b cvt_done
cvt_shift_left_small:
    subfic r8, r5, 32
    subic r9, r5, 32
    slw r3, r3, r5
    srw r10, r4, r8
    or r3, r3, r10
    slw r10, r4, r9
    or r3, r3, r10
    slw r4, r4, r5
cvt_sign:
    clrrwi. r6, r6, 31
    beq cvt_done
    subfic r4, r4, 0
    subfze r3, r3
cvt_done:
    addi r1, r1, 16
    blr
}
