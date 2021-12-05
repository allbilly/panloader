LEA_ATTR.slot0 @r4:r5, `r59, unk:0xD
LSHIFT_AND.i32 r0, 0x1000000.b3, 0x0.b0000, r60
IADD_IMM.i32 r3, 0x0, #0xBF800000
CSEL.u32.eq r1, `r0, 0x0, r3, 0x3F800000
LSHIFT_AND.i32 r0, 0x3020100.b2, 0x0.b0000, `r60
CSEL.u32.eq r0, `r0, 0x0, `r3, 0x3F800000
IADD_IMM.i32.wait0 r2, 0x0, #0x3F800000
IADD_IMM.i32 r6, 0x0, #0x32E635D3
FMA.f32 r7, r2.abs, r6, 0x0.neg
FMA.f32 r7, r1.abs, r6, `r7
FMA.f32 r6, r0.abs, `r6, `r7
FMAX.f32 r6, 0x3F800000, `r6
FRCP.f32 r11, `r6
FMA.f32 r3, r0, u7, 0x0.neg
FMA.f32 r3, r1, u1, `r3
FMA.f32 r9, `r3, r11, u5
FMA.f32 r1, `r1, u3, 0x0.neg
FMA.f32 r0, `r0, u0, `r1
FMA.f32 r8, `r0, r11, u4
FMA.f32 r0, r2, u2, 0x0.neg
FMA.f32 r0, `r0, r11, 0x0.neg
FADD.f32.clamp_m1_1 r1, r0, 0x0.neg
FADD.f32 r2, `r2.abs, 0x0.neg
CSEL.f32.gt r0, `r2, 0x3F800000, `r0, `r1
FADD.f32 r10, `r0, u6
STORE.i128.pos.slot0.return @r8:r9:r10:r11, `r4, offset:0

