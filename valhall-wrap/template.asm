IADD_IMM.i32 r0, 0x0, #0xDEADBEEF

# Elect a single lane
BRANCHZ.reconverge.id lane_id, offset:3

# Try to read a value from an inactive thread
CLPER.u32 r0, r0, 0x07060504.b0, inactive_result:VALUE

# Store the snarfed value
SHADDX.u64 r2, u0, r60.w0, shift:2
STORE.i32.slot0.reconverge @r0, r2, offset:0

# End shader
NOP.return
