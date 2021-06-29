
#include "disassemble.h"

void
va_disasm_instr(FILE *fp, uint64_t instr)
{
   unsigned primary_opc = (instr >> 48) & MASK(9);
   unsigned secondary_opc = 0;

   switch (primary_opc) {
    
   case 0x0:
    fputs("NOP", fp);
    va_print_metadata(fp, instr >> 56);
    fputs(" ", fp);
     break;

    
   case 0x1f:
    fputs("BRANCH", fp);
    va_print_metadata(fp, instr >> 56);
    fputs(" ", fp);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    fprintf(fp, ", offset:0x%X",
            (uint32_t) ((instr >> 8) & MASK(27)));
     break;

    
   case 0x20:
    fputs("DISCARD", fp);
    va_print_metadata(fp, instr >> 56);
    va_print_cmp(instr, fp);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_float_src(fp, instr >> 0,
            instr & BIT(38),
            instr & BIT(39));
    fputs(", ", fp);
    va_print_float_src(fp, instr >> 8,
            instr & BIT(36),
            instr & BIT(37));
     break;

    
   case 0x2f:
    fputs("TODO.postfrag", fp);
    va_print_metadata(fp, instr >> 56);
    fputs(" ", fp);
     break;

    
   case 0x154:
    fputs("CSEL.f32", fp);
    va_print_metadata(fp, instr >> 56);
    va_print_cmp(instr, fp);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_float_src(fp, instr >> 0, false, false);
    fputs(", ", fp);
    va_print_float_src(fp, instr >> 8, false, false);
    fputs(", ", fp);
    va_print_float_src(fp, instr >> 16, false, false);
    fputs(", ", fp);
    va_print_float_src(fp, instr >> 24, false, false);
     break;

    
   case 0x55:
    fputs("CSEL.v2f16", fp);
    va_print_metadata(fp, instr >> 56);
    va_print_cmp(instr, fp);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_float_src(fp, instr >> 0, false, false);
    fputs(", ", fp);
    va_print_float_src(fp, instr >> 8, false, false);
    fputs(", ", fp);
    va_print_float_src(fp, instr >> 16, false, false);
    fputs(", ", fp);
    va_print_float_src(fp, instr >> 24, false, false);
     break;

    
   case 0x50:
    fputs("CSEL.u32", fp);
    va_print_metadata(fp, instr >> 56);
    va_print_cmp(instr, fp);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    fputs(", ", fp);
    va_print_src(fp, instr >> 8);
    fputs(", ", fp);
    va_print_src(fp, instr >> 16);
    fputs(", ", fp);
    va_print_src(fp, instr >> 24);
     break;

    
   case 0x51:
    fputs("CSEL.v2u16", fp);
    va_print_metadata(fp, instr >> 56);
    va_print_cmp(instr, fp);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    fputs(", ", fp);
    va_print_src(fp, instr >> 8);
    fputs(", ", fp);
    va_print_src(fp, instr >> 16);
    fputs(", ", fp);
    va_print_src(fp, instr >> 24);
     break;

    
   case 0x58:
    fputs("CSEL.i32", fp);
    va_print_metadata(fp, instr >> 56);
    va_print_cmp(instr, fp);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    fputs(", ", fp);
    va_print_src(fp, instr >> 8);
    fputs(", ", fp);
    va_print_src(fp, instr >> 16);
    fputs(", ", fp);
    va_print_src(fp, instr >> 24);
     break;

    
   case 0x59:
    fputs("CSEL.v2i16", fp);
    va_print_metadata(fp, instr >> 56);
    va_print_cmp(instr, fp);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    fputs(", ", fp);
    va_print_src(fp, instr >> 8);
    fputs(", ", fp);
    va_print_src(fp, instr >> 16);
    fputs(", ", fp);
    va_print_src(fp, instr >> 24);
     break;

    
   case 0x5c:
    fputs("LD_VAR_IMM_F32", fp);
    va_print_metadata(fp, instr >> 56);
    va_print_regfmt(instr, fp);
    va_print_vecsize(instr, fp);
    va_print_slot(instr, fp);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    fputs(", ", fp);
    va_print_src(fp, instr >> 8);
     break;

    
   case 0x5d:
    fputs("LD_VAR_IMM_F16", fp);
    va_print_metadata(fp, instr >> 56);
    va_print_regfmt(instr, fp);
    va_print_vecsize(instr, fp);
    va_print_slot(instr, fp);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    fputs(", ", fp);
    va_print_src(fp, instr >> 8);
     break;

    
   case 0x66:
    fputs("LD_ATTR_IMM", fp);
    va_print_metadata(fp, instr >> 56);
    va_print_regfmt(instr, fp);
    va_print_vecsize(instr, fp);
    va_print_slot(instr, fp);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    fputs(", ", fp);
    va_print_src(fp, instr >> 8);
     break;

    
   case 0x67:
    fputs("LD_ATTR", fp);
    va_print_metadata(fp, instr >> 56);
    va_print_regfmt(instr, fp);
    va_print_vecsize(instr, fp);
    va_print_slot(instr, fp);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    fputs(", ", fp);
    va_print_src(fp, instr >> 8);
    fputs(", ", fp);
    va_print_src(fp, instr >> 16);
     break;

    
   case 0x5e:
    fputs("TODO.lea_attr", fp);
    va_print_metadata(fp, instr >> 56);
    va_print_slot(instr, fp);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
     break;

    
   case 0x60:
    fputs("TODO.load", fp);
    va_print_metadata(fp, instr >> 56);
    va_print_slot(instr, fp);
    fputs(" ", fp);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
     break;

    
   case 0x61:
    fputs("TODO.store", fp);
    va_print_metadata(fp, instr >> 56);
    va_print_slot(instr, fp);
    fputs(" ", fp);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
     break;

    
   case 0x7c:
    fputs("BLEND", fp);
    va_print_metadata(fp, instr >> 56);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
     break;

    
   case 0x7d:
    fputs("ATEST", fp);
    va_print_metadata(fp, instr >> 56);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    fputs(", ", fp);
    va_print_src(fp, instr >> 8);
     break;

    
   case 0x7e:
    fputs("ZS_EMIT", fp);
    va_print_metadata(fp, instr >> 56);
    if (instr & BIT(25)) fputs(".z", fp);
    if (instr & BIT(24)) fputs(".stencil", fp);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    fputs(", ", fp);
    va_print_src(fp, instr >> 8);
    fputs(", ", fp);
    va_print_src(fp, instr >> 16);
     break;

    
   case 0x90:
	secondary_opc = (instr >> 8) & MASK(8);
    if (secondary_opc == 0x0) { 
    fputs("S8_TO_S32", fp);
    va_print_metadata(fp, instr >> 56);
    va_print_roundmode(instr, fp);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    }
    if (secondary_opc == 0x1) { 
    fputs("S8_TO_F32", fp);
    va_print_metadata(fp, instr >> 56);
    va_print_roundmode(instr, fp);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    }
    if (secondary_opc == 0x2) { 
    fputs("S8_TO_S16", fp);
    va_print_metadata(fp, instr >> 56);
    va_print_roundmode(instr, fp);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    }
    if (secondary_opc == 0x3) { 
    fputs("S8_TO_F16", fp);
    va_print_metadata(fp, instr >> 56);
    va_print_roundmode(instr, fp);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    }
    if (secondary_opc == 0x4) { 
    fputs("S16_TO_S32", fp);
    va_print_metadata(fp, instr >> 56);
    va_print_roundmode(instr, fp);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    }
    if (secondary_opc == 0x5) { 
    fputs("S16_TO_F32", fp);
    va_print_metadata(fp, instr >> 56);
    va_print_roundmode(instr, fp);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    }
    if (secondary_opc == 0x7) { 
    fputs("S16_TO_F16", fp);
    va_print_metadata(fp, instr >> 56);
    va_print_roundmode(instr, fp);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    }
    if (secondary_opc == 0x9) { 
    fputs("S32_TO_F32", fp);
    va_print_metadata(fp, instr >> 56);
    va_print_roundmode(instr, fp);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    }
    if (secondary_opc == 0xB) { 
    fputs("F16_TO_F32", fp);
    va_print_metadata(fp, instr >> 56);
    va_print_roundmode(instr, fp);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    }
    if (secondary_opc == 0xC) { 
    fputs("F32_TO_S32", fp);
    va_print_metadata(fp, instr >> 56);
    va_print_roundmode(instr, fp);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    }
    if (secondary_opc == 0xD) { 
    fputs("FROUND.f32", fp);
    va_print_metadata(fp, instr >> 56);
    va_print_roundmode(instr, fp);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    }
    if (secondary_opc == 0xE) { 
    fputs("F16_TO_S16", fp);
    va_print_metadata(fp, instr >> 56);
    va_print_roundmode(instr, fp);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    }
    if (secondary_opc == 0xF) { 
    fputs("FROUND.v2f16", fp);
    va_print_metadata(fp, instr >> 56);
    va_print_roundmode(instr, fp);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    }
    if (secondary_opc == 0x10) { 
    fputs("U8_TO_U32", fp);
    va_print_metadata(fp, instr >> 56);
    va_print_roundmode(instr, fp);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    }
    if (secondary_opc == 0x11) { 
    fputs("U8_TO_F32", fp);
    va_print_metadata(fp, instr >> 56);
    va_print_roundmode(instr, fp);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    }
    if (secondary_opc == 0x12) { 
    fputs("U8_TO_U16", fp);
    va_print_metadata(fp, instr >> 56);
    va_print_roundmode(instr, fp);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    }
    if (secondary_opc == 0x13) { 
    fputs("U8_TO_F16", fp);
    va_print_metadata(fp, instr >> 56);
    va_print_roundmode(instr, fp);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    }
    if (secondary_opc == 0x14) { 
    fputs("U16_TO_U32", fp);
    va_print_metadata(fp, instr >> 56);
    va_print_roundmode(instr, fp);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    }
    if (secondary_opc == 0x15) { 
    fputs("U16_TO_F32", fp);
    va_print_metadata(fp, instr >> 56);
    va_print_roundmode(instr, fp);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    }
    if (secondary_opc == 0x17) { 
    fputs("U16_TO_F16", fp);
    va_print_metadata(fp, instr >> 56);
    va_print_roundmode(instr, fp);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    }
    if (secondary_opc == 0x19) { 
    fputs("U32_TO_F32", fp);
    va_print_metadata(fp, instr >> 56);
    va_print_roundmode(instr, fp);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    }
    if (secondary_opc == 0x1C) { 
    fputs("F32_TO_U32", fp);
    va_print_metadata(fp, instr >> 56);
    va_print_roundmode(instr, fp);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    }
    if (secondary_opc == 0x1E) { 
    fputs("F16_TO_U16", fp);
    va_print_metadata(fp, instr >> 56);
    va_print_roundmode(instr, fp);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    }
     break;

    
   case 0x91:
	secondary_opc = (instr >> 8) & MASK(8);
    if (secondary_opc == 0x0) { 
    fputs("MOV.i32", fp);
    va_print_metadata(fp, instr >> 56);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    }
    if (secondary_opc == 0x4) { 
    fputs("CLZ.i32", fp);
    va_print_metadata(fp, instr >> 56);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    }
    if (secondary_opc == 0x8) { 
    fputs("ABS.i32", fp);
    va_print_metadata(fp, instr >> 56);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    }
    if (secondary_opc == 0xC) { 
    fputs("POPCOUNT.i32", fp);
    va_print_metadata(fp, instr >> 56);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    }
    if (secondary_opc == 0xD) { 
    fputs("BITREV.i32", fp);
    va_print_metadata(fp, instr >> 56);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    }
     break;

    
   case 0x99:
	secondary_opc = (instr >> 8) & MASK(8);
    if (secondary_opc == 0) { 
    fputs("FREXPM.f32", fp);
    va_print_metadata(fp, instr >> 56);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_float_src(fp, instr >> 0, false, false);
    }
    if (secondary_opc == 1) { 
    fputs("FREXPM.v2f16", fp);
    va_print_metadata(fp, instr >> 56);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_float_src(fp, instr >> 0, false, false);
    }
    if (secondary_opc == 2) { 
    fputs("FREXPE.f32", fp);
    va_print_metadata(fp, instr >> 56);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_float_src(fp, instr >> 0, false, false);
    }
    if (secondary_opc == 3) { 
    fputs("FREXPE.v2f16", fp);
    va_print_metadata(fp, instr >> 56);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_float_src(fp, instr >> 0, false, false);
    }
     break;

    
   case 0x9c:
	secondary_opc = (instr >> 8) & MASK(8);
    if (secondary_opc == 0) { 
    fputs("FRCP.f32", fp);
    va_print_metadata(fp, instr >> 56);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_float_src(fp, instr >> 0, false, false);
    }
    if (secondary_opc == 1) { 
    fputs("FRCP.f16", fp);
    va_print_metadata(fp, instr >> 56);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_float_src(fp, instr >> 0, false, false);
    }
    if (secondary_opc == 2) { 
    fputs("FRSQ.f32", fp);
    va_print_metadata(fp, instr >> 56);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_float_src(fp, instr >> 0, false, false);
    }
    if (secondary_opc == 3) { 
    fputs("FRSQ.f16", fp);
    va_print_metadata(fp, instr >> 56);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_float_src(fp, instr >> 0, false, false);
    }
    if (secondary_opc == 4) { 
    fputs("FSIN_TABLE.u6", fp);
    va_print_metadata(fp, instr >> 56);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_float_src(fp, instr >> 0, false, false);
    }
    if (secondary_opc == 5) { 
    fputs("FCOS_TABLE.u6", fp);
    va_print_metadata(fp, instr >> 56);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_float_src(fp, instr >> 0, false, false);
    }
    if (secondary_opc == 8) { 
    fputs("FLOGD.f32", fp);
    va_print_metadata(fp, instr >> 56);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_float_src(fp, instr >> 0, false, false);
    }
     break;

    
   case 0xa4:
	secondary_opc = (instr >> 16) & MASK(8);
    if (secondary_opc == 0) { 
    fputs("FADD.f32", fp);
    va_print_metadata(fp, instr >> 56);
    va_print_clamp(instr, fp);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_float_src(fp, instr >> 0,
            instr & BIT(38),
            instr & BIT(39));
    fputs(", ", fp);
    va_print_float_src(fp, instr >> 8,
            instr & BIT(36),
            instr & BIT(37));
    }
    if (secondary_opc == 2) { 
    fputs("FMIN.f32", fp);
    va_print_metadata(fp, instr >> 56);
    va_print_clamp(instr, fp);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_float_src(fp, instr >> 0,
            instr & BIT(38),
            instr & BIT(39));
    fputs(", ", fp);
    va_print_float_src(fp, instr >> 8,
            instr & BIT(36),
            instr & BIT(37));
    }
    if (secondary_opc == 3) { 
    fputs("FMAX.f32", fp);
    va_print_metadata(fp, instr >> 56);
    va_print_clamp(instr, fp);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_float_src(fp, instr >> 0,
            instr & BIT(38),
            instr & BIT(39));
    fputs(", ", fp);
    va_print_float_src(fp, instr >> 8,
            instr & BIT(36),
            instr & BIT(37));
    }
    if (secondary_opc == 6) { 
    fputs("FRSCALE.f32", fp);
    va_print_metadata(fp, instr >> 56);
    va_print_clamp(instr, fp);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_float_src(fp, instr >> 0,
            instr & BIT(38),
            instr & BIT(39));
    fputs(", ", fp);
    va_print_float_src(fp, instr >> 8,
            instr & BIT(36),
            instr & BIT(37));
    }
    if (secondary_opc == 8) { 
    fputs("FEXP.f32", fp);
    va_print_metadata(fp, instr >> 56);
    va_print_clamp(instr, fp);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    fputs(", ", fp);
    va_print_float_src(fp, instr >> 8,
            instr & BIT(36),
            instr & BIT(37));
    }
    if (secondary_opc == 9) { 
    fputs("FADD_LSCALE.f32", fp);
    va_print_metadata(fp, instr >> 56);
    va_print_clamp(instr, fp);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_float_src(fp, instr >> 0,
            instr & BIT(38),
            instr & BIT(39));
    fputs(", ", fp);
    va_print_float_src(fp, instr >> 8,
            instr & BIT(36),
            instr & BIT(37));
    }
     break;

    
   case 0xa5:
	secondary_opc = (instr >> 16) & MASK(8);
    if (secondary_opc == 0) { 
    fputs("FADD.v2f16", fp);
    va_print_metadata(fp, instr >> 56);
    va_print_clamp(instr, fp);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_float_src(fp, instr >> 0,
            instr & BIT(38),
            instr & BIT(39));
    fputs(", ", fp);
    va_print_float_src(fp, instr >> 8,
            instr & BIT(36),
            instr & BIT(37));
    }
    if (secondary_opc == 2) { 
    fputs("FMIN.v2f16", fp);
    va_print_metadata(fp, instr >> 56);
    va_print_clamp(instr, fp);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_float_src(fp, instr >> 0,
            instr & BIT(38),
            instr & BIT(39));
    fputs(", ", fp);
    va_print_float_src(fp, instr >> 8,
            instr & BIT(36),
            instr & BIT(37));
    }
    if (secondary_opc == 3) { 
    fputs("FMAX.v2f16", fp);
    va_print_metadata(fp, instr >> 56);
    va_print_clamp(instr, fp);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_float_src(fp, instr >> 0,
            instr & BIT(38),
            instr & BIT(39));
    fputs(", ", fp);
    va_print_float_src(fp, instr >> 8,
            instr & BIT(36),
            instr & BIT(37));
    }
    if (secondary_opc == 6) { 
    fputs("FRSCALE.v2f16", fp);
    va_print_metadata(fp, instr >> 56);
    va_print_clamp(instr, fp);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_float_src(fp, instr >> 0,
            instr & BIT(38),
            instr & BIT(39));
    fputs(", ", fp);
    va_print_float_src(fp, instr >> 8,
            instr & BIT(36),
            instr & BIT(37));
    }
     break;

    
   case 0xa0:
	secondary_opc = (instr >> 16) & MASK(8);
    if (secondary_opc == 0) { 
    fputs("IADD.u32", fp);
    va_print_metadata(fp, instr >> 56);
    if (instr & BIT(30)) fputs(".saturate", fp);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    fputs(", ", fp);
    va_print_src(fp, instr >> 8);
    }
    if (secondary_opc == 1) { 
    fputs("ISUB.u32", fp);
    va_print_metadata(fp, instr >> 56);
    if (instr & BIT(30)) fputs(".saturate", fp);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    fputs(", ", fp);
    va_print_src(fp, instr >> 8);
    }
    if (secondary_opc == 0x0A) { 
    fputs("IMUL.u32", fp);
    va_print_metadata(fp, instr >> 56);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    fputs(", ", fp);
    va_print_src(fp, instr >> 8);
    }
    if (secondary_opc == 0x0B) { 
    fputs("HADD.u32", fp);
    va_print_metadata(fp, instr >> 56);
    if (instr & BIT(30)) fputs(".rhadd", fp);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    fputs(", ", fp);
    va_print_src(fp, instr >> 8);
    }
     break;

    
   case 0xa1:
	secondary_opc = (instr >> 16) & MASK(8);
    if (secondary_opc == 0) { 
    fputs("IADD.v2u16", fp);
    va_print_metadata(fp, instr >> 56);
    if (instr & BIT(30)) fputs(".saturate", fp);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    fputs(", ", fp);
    va_print_src(fp, instr >> 8);
    }
    if (secondary_opc == 1) { 
    fputs("ISUB.v2u16", fp);
    va_print_metadata(fp, instr >> 56);
    if (instr & BIT(30)) fputs(".saturate", fp);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    fputs(", ", fp);
    va_print_src(fp, instr >> 8);
    }
    if (secondary_opc == 0x0A) { 
    fputs("IMUL.v2u16", fp);
    va_print_metadata(fp, instr >> 56);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    fputs(", ", fp);
    va_print_src(fp, instr >> 8);
    }
    if (secondary_opc == 0x0B) { 
    fputs("HADD.v2u16", fp);
    va_print_metadata(fp, instr >> 56);
    if (instr & BIT(30)) fputs(".rhadd", fp);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    fputs(", ", fp);
    va_print_src(fp, instr >> 8);
    }
     break;

    
   case 0xa2:
	secondary_opc = (instr >> 16) & MASK(8);
    if (secondary_opc == 0) { 
    fputs("IADD.v4u8", fp);
    va_print_metadata(fp, instr >> 56);
    if (instr & BIT(30)) fputs(".saturate", fp);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    fputs(", ", fp);
    va_print_src(fp, instr >> 8);
    }
    if (secondary_opc == 1) { 
    fputs("ISUB.v4u8", fp);
    va_print_metadata(fp, instr >> 56);
    if (instr & BIT(30)) fputs(".saturate", fp);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    fputs(", ", fp);
    va_print_src(fp, instr >> 8);
    }
    if (secondary_opc == 0x0A) { 
    fputs("IMUL.v4u8", fp);
    va_print_metadata(fp, instr >> 56);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    fputs(", ", fp);
    va_print_src(fp, instr >> 8);
    }
    if (secondary_opc == 0x0B) { 
    fputs("HADD.v4u8", fp);
    va_print_metadata(fp, instr >> 56);
    if (instr & BIT(30)) fputs(".rhadd", fp);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    fputs(", ", fp);
    va_print_src(fp, instr >> 8);
    }
     break;

    
   case 0x1a0:
	secondary_opc = (instr >> 16) & MASK(8);
    if (secondary_opc == 0) { 
    fputs("IADD.s32", fp);
    va_print_metadata(fp, instr >> 56);
    if (instr & BIT(30)) fputs(".saturate", fp);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    fputs(", ", fp);
    va_print_src(fp, instr >> 8);
    }
    if (secondary_opc == 1) { 
    fputs("ISUB.s32", fp);
    va_print_metadata(fp, instr >> 56);
    if (instr & BIT(30)) fputs(".saturate", fp);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    fputs(", ", fp);
    va_print_src(fp, instr >> 8);
    }
    if (secondary_opc == 0x0A) { 
    fputs("IMUL.s32", fp);
    va_print_metadata(fp, instr >> 56);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    fputs(", ", fp);
    va_print_src(fp, instr >> 8);
    }
    if (secondary_opc == 0x0B) { 
    fputs("HADD.s32", fp);
    va_print_metadata(fp, instr >> 56);
    if (instr & BIT(30)) fputs(".rhadd", fp);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    fputs(", ", fp);
    va_print_src(fp, instr >> 8);
    }
     break;

    
   case 0x1a1:
	secondary_opc = (instr >> 16) & MASK(8);
    if (secondary_opc == 0) { 
    fputs("IADD.v2s16", fp);
    va_print_metadata(fp, instr >> 56);
    if (instr & BIT(30)) fputs(".saturate", fp);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    fputs(", ", fp);
    va_print_src(fp, instr >> 8);
    }
    if (secondary_opc == 1) { 
    fputs("ISUB.v2s16", fp);
    va_print_metadata(fp, instr >> 56);
    if (instr & BIT(30)) fputs(".saturate", fp);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    fputs(", ", fp);
    va_print_src(fp, instr >> 8);
    }
    if (secondary_opc == 0x0A) { 
    fputs("IMUL.v2s16", fp);
    va_print_metadata(fp, instr >> 56);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    fputs(", ", fp);
    va_print_src(fp, instr >> 8);
    }
    if (secondary_opc == 0x0B) { 
    fputs("HADD.v2s16", fp);
    va_print_metadata(fp, instr >> 56);
    if (instr & BIT(30)) fputs(".rhadd", fp);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    fputs(", ", fp);
    va_print_src(fp, instr >> 8);
    }
     break;

    
   case 0x1a2:
	secondary_opc = (instr >> 16) & MASK(8);
    if (secondary_opc == 0) { 
    fputs("IADD.v4s8", fp);
    va_print_metadata(fp, instr >> 56);
    if (instr & BIT(30)) fputs(".saturate", fp);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    fputs(", ", fp);
    va_print_src(fp, instr >> 8);
    }
    if (secondary_opc == 1) { 
    fputs("ISUB.v4s8", fp);
    va_print_metadata(fp, instr >> 56);
    if (instr & BIT(30)) fputs(".saturate", fp);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    fputs(", ", fp);
    va_print_src(fp, instr >> 8);
    }
    if (secondary_opc == 0x0A) { 
    fputs("IMUL.v4s8", fp);
    va_print_metadata(fp, instr >> 56);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    fputs(", ", fp);
    va_print_src(fp, instr >> 8);
    }
    if (secondary_opc == 0x0B) { 
    fputs("HADD.v4s8", fp);
    va_print_metadata(fp, instr >> 56);
    if (instr & BIT(30)) fputs(".rhadd", fp);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    fputs(", ", fp);
    va_print_src(fp, instr >> 8);
    }
     break;

    
   case 0xb2:
    fputs("FMA.f32", fp);
    va_print_metadata(fp, instr >> 56);
    va_print_clamp(instr, fp);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_float_src(fp, instr >> 0,
            instr & BIT(38),
            instr & BIT(39));
    fputs(", ", fp);
    va_print_float_src(fp, instr >> 8,
            instr & BIT(36),
            instr & BIT(37));
    fputs(", ", fp);
    va_print_float_src(fp, instr >> 16,
            instr & BIT(34),
            instr & BIT(35));
     break;

    
   case 0xb3:
    fputs("FMA.v2f16", fp);
    va_print_metadata(fp, instr >> 56);
    va_print_clamp(instr, fp);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_float_src(fp, instr >> 0,
            instr & BIT(38),
            instr & BIT(39));
    fputs(", ", fp);
    va_print_float_src(fp, instr >> 8,
            instr & BIT(36),
            instr & BIT(37));
    fputs(", ", fp);
    va_print_float_src(fp, instr >> 16,
            instr & BIT(34),
            instr & BIT(35));
     break;

    
   case 0xb4:
	secondary_opc = (instr >> 24) & MASK(9);
    if (secondary_opc == 0x100) { 
    fputs("LSHIFT_AND.i32", fp);
    va_print_metadata(fp, instr >> 56);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    fputs(", ", fp);
    va_print_src(fp, instr >> 8);
    fputs(", ", fp);
    va_print_src(fp, instr >> 16);
    if (instr & BIT(35)) fputs(".not", fp);
    }
    if (secondary_opc == 0x000) { 
    fputs("RSHIFT_AND.i32", fp);
    va_print_metadata(fp, instr >> 56);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    fputs(", ", fp);
    va_print_src(fp, instr >> 8);
    fputs(", ", fp);
    va_print_src(fp, instr >> 16);
    if (instr & BIT(35)) fputs(".not", fp);
    }
    if (secondary_opc == 0x101) { 
    fputs("LSHIFT_OR.i32", fp);
    va_print_metadata(fp, instr >> 56);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    fputs(", ", fp);
    va_print_src(fp, instr >> 8);
    fputs(", ", fp);
    va_print_src(fp, instr >> 16);
    if (instr & BIT(35)) fputs(".not", fp);
    }
    if (secondary_opc == 0x001) { 
    fputs("RSHIFT_OR.i32", fp);
    va_print_metadata(fp, instr >> 56);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    fputs(", ", fp);
    va_print_src(fp, instr >> 8);
    fputs(", ", fp);
    va_print_src(fp, instr >> 16);
    if (instr & BIT(35)) fputs(".not", fp);
    }
    if (secondary_opc == 0x102) { 
    fputs("LSHIFT_XOR.i32", fp);
    va_print_metadata(fp, instr >> 56);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    fputs(", ", fp);
    va_print_src(fp, instr >> 8);
    fputs(", ", fp);
    va_print_src(fp, instr >> 16);
    if (instr & BIT(35)) fputs(".not", fp);
    }
    if (secondary_opc == 0x002) { 
    fputs("RSHIFT_XOR.i32", fp);
    va_print_metadata(fp, instr >> 56);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    fputs(", ", fp);
    va_print_src(fp, instr >> 8);
    fputs(", ", fp);
    va_print_src(fp, instr >> 16);
    if (instr & BIT(35)) fputs(".not", fp);
    }
     break;

    
   case 0xb5:
	secondary_opc = (instr >> 24) & MASK(9);
    if (secondary_opc == 0x100) { 
    fputs("LSHIFT_AND.v2i16", fp);
    va_print_metadata(fp, instr >> 56);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    fputs(", ", fp);
    va_print_src(fp, instr >> 8);
    fputs(", ", fp);
    va_print_src(fp, instr >> 16);
    if (instr & BIT(35)) fputs(".not", fp);
    }
    if (secondary_opc == 0x000) { 
    fputs("RSHIFT_AND.v2i16", fp);
    va_print_metadata(fp, instr >> 56);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    fputs(", ", fp);
    va_print_src(fp, instr >> 8);
    fputs(", ", fp);
    va_print_src(fp, instr >> 16);
    if (instr & BIT(35)) fputs(".not", fp);
    }
    if (secondary_opc == 0x101) { 
    fputs("LSHIFT_OR.v2i16", fp);
    va_print_metadata(fp, instr >> 56);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    fputs(", ", fp);
    va_print_src(fp, instr >> 8);
    fputs(", ", fp);
    va_print_src(fp, instr >> 16);
    if (instr & BIT(35)) fputs(".not", fp);
    }
    if (secondary_opc == 0x001) { 
    fputs("RSHIFT_OR.v2i16", fp);
    va_print_metadata(fp, instr >> 56);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    fputs(", ", fp);
    va_print_src(fp, instr >> 8);
    fputs(", ", fp);
    va_print_src(fp, instr >> 16);
    if (instr & BIT(35)) fputs(".not", fp);
    }
    if (secondary_opc == 0x102) { 
    fputs("LSHIFT_XOR.v2i16", fp);
    va_print_metadata(fp, instr >> 56);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    fputs(", ", fp);
    va_print_src(fp, instr >> 8);
    fputs(", ", fp);
    va_print_src(fp, instr >> 16);
    if (instr & BIT(35)) fputs(".not", fp);
    }
    if (secondary_opc == 0x002) { 
    fputs("RSHIFT_XOR.v2i16", fp);
    va_print_metadata(fp, instr >> 56);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    fputs(", ", fp);
    va_print_src(fp, instr >> 8);
    fputs(", ", fp);
    va_print_src(fp, instr >> 16);
    if (instr & BIT(35)) fputs(".not", fp);
    }
     break;

    
   case 0xb6:
	secondary_opc = (instr >> 24) & MASK(9);
    if (secondary_opc == 0x100) { 
    fputs("LSHIFT_AND.v4i8", fp);
    va_print_metadata(fp, instr >> 56);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    fputs(", ", fp);
    va_print_src(fp, instr >> 8);
    fputs(", ", fp);
    va_print_src(fp, instr >> 16);
    if (instr & BIT(35)) fputs(".not", fp);
    }
    if (secondary_opc == 0x000) { 
    fputs("RSHIFT_AND.v4i8", fp);
    va_print_metadata(fp, instr >> 56);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    fputs(", ", fp);
    va_print_src(fp, instr >> 8);
    fputs(", ", fp);
    va_print_src(fp, instr >> 16);
    if (instr & BIT(35)) fputs(".not", fp);
    }
    if (secondary_opc == 0x101) { 
    fputs("LSHIFT_OR.v4i8", fp);
    va_print_metadata(fp, instr >> 56);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    fputs(", ", fp);
    va_print_src(fp, instr >> 8);
    fputs(", ", fp);
    va_print_src(fp, instr >> 16);
    if (instr & BIT(35)) fputs(".not", fp);
    }
    if (secondary_opc == 0x001) { 
    fputs("RSHIFT_OR.v4i8", fp);
    va_print_metadata(fp, instr >> 56);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    fputs(", ", fp);
    va_print_src(fp, instr >> 8);
    fputs(", ", fp);
    va_print_src(fp, instr >> 16);
    if (instr & BIT(35)) fputs(".not", fp);
    }
    if (secondary_opc == 0x102) { 
    fputs("LSHIFT_XOR.v4i8", fp);
    va_print_metadata(fp, instr >> 56);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    fputs(", ", fp);
    va_print_src(fp, instr >> 8);
    fputs(", ", fp);
    va_print_src(fp, instr >> 16);
    if (instr & BIT(35)) fputs(".not", fp);
    }
    if (secondary_opc == 0x002) { 
    fputs("RSHIFT_XOR.v4i8", fp);
    va_print_metadata(fp, instr >> 56);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    fputs(", ", fp);
    va_print_src(fp, instr >> 8);
    fputs(", ", fp);
    va_print_src(fp, instr >> 16);
    if (instr & BIT(35)) fputs(".not", fp);
    }
     break;

    
   case 0xb8:
    fputs("MUX.i32", fp);
    va_print_metadata(fp, instr >> 56);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    fputs(", ", fp);
    va_print_src(fp, instr >> 8);
    fputs(", ", fp);
    va_print_src(fp, instr >> 16);
     break;

    
   case 0xbc:
	secondary_opc = (instr >> 24) & MASK(8);
    if (secondary_opc == 0) { 
    fputs("CUBE_SSEL", fp);
    va_print_metadata(fp, instr >> 56);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_float_src(fp, instr >> 0,
            instr & BIT(38),
            instr & BIT(39));
    fputs(", ", fp);
    va_print_float_src(fp, instr >> 8,
            instr & BIT(36),
            instr & BIT(37));
    fputs(", ", fp);
    va_print_src(fp, instr >> 16);
    }
    if (secondary_opc == 1) { 
    fputs("CUBE_TSEL", fp);
    va_print_metadata(fp, instr >> 56);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_float_src(fp, instr >> 0,
            instr & BIT(38),
            instr & BIT(39));
    fputs(", ", fp);
    va_print_float_src(fp, instr >> 8,
            instr & BIT(36),
            instr & BIT(37));
    fputs(", ", fp);
    va_print_src(fp, instr >> 16);
    }
     break;

    
   case 0xc0:
    fputs("CUBEFACE1", fp);
    va_print_metadata(fp, instr >> 56);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_float_src(fp, instr >> 0,
            instr & BIT(38),
            instr & BIT(39));
    fputs(", ", fp);
    va_print_float_src(fp, instr >> 8,
            instr & BIT(36),
            instr & BIT(37));
    fputs(", ", fp);
    va_print_float_src(fp, instr >> 16,
            instr & BIT(34),
            instr & BIT(35));
     break;

    
   case 0xc1:
    fputs("CUBEFACE2", fp);
    va_print_metadata(fp, instr >> 56);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_float_src(fp, instr >> 0,
            instr & BIT(38),
            instr & BIT(39));
    fputs(", ", fp);
    va_print_float_src(fp, instr >> 8,
            instr & BIT(36),
            instr & BIT(37));
    fputs(", ", fp);
    va_print_float_src(fp, instr >> 16,
            instr & BIT(34),
            instr & BIT(35));
     break;

    
   case 0xf0:
    fputs("ICMP.u32", fp);
    va_print_metadata(fp, instr >> 56);
    va_print_result_type(instr, fp);
    va_print_cmp(instr, fp);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    fputs(", ", fp);
    va_print_src(fp, instr >> 8);
     break;

    
   case 0xf1:
    fputs("ICMP.v2u16", fp);
    va_print_metadata(fp, instr >> 56);
    va_print_result_type(instr, fp);
    va_print_cmp(instr, fp);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    fputs(", ", fp);
    va_print_src(fp, instr >> 8);
     break;

    
   case 0xf2:
    fputs("ICMP.v2u16", fp);
    va_print_metadata(fp, instr >> 56);
    va_print_result_type(instr, fp);
    va_print_cmp(instr, fp);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    fputs(", ", fp);
    va_print_src(fp, instr >> 8);
     break;

    
   case 0xf4:
    fputs("FCMP.f32", fp);
    va_print_metadata(fp, instr >> 56);
    va_print_result_type(instr, fp);
    va_print_cmp(instr, fp);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_float_src(fp, instr >> 0,
            instr & BIT(38),
            instr & BIT(39));
    fputs(", ", fp);
    va_print_float_src(fp, instr >> 8,
            instr & BIT(36),
            instr & BIT(37));
     break;

    
   case 0xf5:
    fputs("FCMP.v2f16", fp);
    va_print_metadata(fp, instr >> 56);
    va_print_result_type(instr, fp);
    va_print_cmp(instr, fp);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_float_src(fp, instr >> 0,
            instr & BIT(38),
            instr & BIT(39));
    fputs(", ", fp);
    va_print_float_src(fp, instr >> 8,
            instr & BIT(36),
            instr & BIT(37));
     break;

    
   case 0xf8:
    fputs("ICMP.s32", fp);
    va_print_metadata(fp, instr >> 56);
    va_print_result_type(instr, fp);
    va_print_cmp(instr, fp);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    fputs(", ", fp);
    va_print_src(fp, instr >> 8);
     break;

    
   case 0xf9:
    fputs("ICMP.v2s16", fp);
    va_print_metadata(fp, instr >> 56);
    va_print_result_type(instr, fp);
    va_print_cmp(instr, fp);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    fputs(", ", fp);
    va_print_src(fp, instr >> 8);
     break;

    
   case 0xfa:
    fputs("ICMP.v2s16", fp);
    va_print_metadata(fp, instr >> 56);
    va_print_result_type(instr, fp);
    va_print_cmp(instr, fp);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    fputs(", ", fp);
    va_print_src(fp, instr >> 8);
     break;

    
   case 0x110:
    fputs("IADD_IMM.i32", fp);
    va_print_metadata(fp, instr >> 56);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    fprintf(fp, ", #0x%X",
            (uint32_t) ((instr >> 8) & MASK(32)));
     break;

    
   case 0x111:
    fputs("IADD_IMM.v2i16", fp);
    va_print_metadata(fp, instr >> 56);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    fprintf(fp, ", #0x%X",
            (uint32_t) ((instr >> 8) & MASK(32)));
     break;

    
   case 0x112:
    fputs("IADD_IMM.v4i8", fp);
    va_print_metadata(fp, instr >> 56);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    fprintf(fp, ", #0x%X",
            (uint32_t) ((instr >> 8) & MASK(32)));
     break;

    
   case 0x114:
    fputs("FADD_IMM.f32", fp);
    va_print_metadata(fp, instr >> 56);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    fprintf(fp, ", #0x%X",
            (uint32_t) ((instr >> 8) & MASK(32)));
     break;

    
   case 0x115:
    fputs("FADD_IMM.v2f16", fp);
    va_print_metadata(fp, instr >> 56);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_float_src(fp, instr >> 0, false, false);
    fprintf(fp, ", #0x%X",
            (uint32_t) ((instr >> 8) & MASK(32)));
     break;

    
   case 0x125:
    fputs("TODO.texfetch", fp);
    va_print_metadata(fp, instr >> 56);
    va_print_slot(instr, fp);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
     break;

    
   case 0x128:
    fputs("TEX", fp);
    va_print_metadata(fp, instr >> 56);
    va_print_slot(instr, fp);
    if (instr & BIT(11)) fputs(".explicit_offset", fp);
    if (instr & BIT(12)) fputs(".shadow", fp);
    va_print_lod_mode(instr, fp);
    va_print_sreg_count(instr, fp);
    if (instr & BIT(39)) fputs(".skip", fp);
    fputs(" ", fp);
    fprintf(fp, ", offset_index:0x%X",
            (uint32_t) ((instr >> 1) & MASK(6)));
     break;

    
   case 0x130:
    fputs("TODO.vartex", fp);
    va_print_metadata(fp, instr >> 56);
    va_print_slot(instr, fp);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
     break;

    
   case 0x160:
    fputs("FMA_RSCALE.f32", fp);
    va_print_metadata(fp, instr >> 56);
    va_print_clamp(instr, fp);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_float_src(fp, instr >> 0,
            instr & BIT(38),
            instr & BIT(39));
    fputs(", ", fp);
    va_print_float_src(fp, instr >> 8,
            instr & BIT(36),
            instr & BIT(37));
    fputs(", ", fp);
    va_print_float_src(fp, instr >> 16,
            instr & BIT(34),
            instr & BIT(35));
    fputs(", ", fp);
    va_print_src(fp, instr >> 24);
     break;

   }
}

