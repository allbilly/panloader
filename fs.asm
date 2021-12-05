IADD_IMM.i32 r0, 0x0, #0x00003C00
IADD_IMM.i32.wait0126 r1, 0x0, #0x3C000000
ATEST.td @r60, r60, 0x3F800000, atest_datum
NOP.barrier
BLEND.slot0.v4.f16.return @r0:r1, @r60, blend_descriptor_0_x, target:0x0
IADD_IMM.i32 r54, 0x0, #0x0
BRANCHZI.eq.wait0 0x0, blend_descriptor_0_y
