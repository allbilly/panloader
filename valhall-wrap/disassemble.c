
#include "disassemble.h"

void
va_disasm_instr(FILE *fp, uint64_t instr)
{
   unsigned primary_opc = (instr >> 48) & MASK(9);

   switch (primary_opc) {
    
   case 0x0:
    fputs("NOP", fp);
    va_print_metadata(fp, instr >> 56);
    fputs(" ", fp);
     /* TODO decode */
     break;

    
   case 0x1f:
    fputs("BRANCH", fp);
    va_print_metadata(fp, instr >> 56);
    fputs(" ", fp);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    fprintf(fp, ", offset:0x%X",
            (uint32_t) ((instr >> 8) & MASK(27)));
     /* TODO decode */
     break;

    
   case 0x20:
    fputs("DISCARD", fp);
    va_print_metadata(fp, instr >> 56);
    va_print_cmp(instr, fp);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    va_print_absneg(instr, fp, 0);
    fputs(", ", fp);
    va_print_src(fp, instr >> 8);
    va_print_absneg(instr, fp, 1);
     /* TODO decode */
     break;

    
   case 0x2f:
    fputs("TODO.postfrag", fp);
    va_print_metadata(fp, instr >> 56);
    fputs(" ", fp);
     /* TODO decode */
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
     /* TODO decode */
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
     /* TODO decode */
     break;

    
   case 0x54:
    fputs("CSEL.f32", fp);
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
     /* TODO decode */
     break;

    
   case 0x55:
    fputs("CSEL.v2f16", fp);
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
     /* TODO decode */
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
     /* TODO decode */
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
     /* TODO decode */
     break;

    
   case 0x5c:
    fputs("LD_VAR_IMM_F32", fp);
    va_print_metadata(fp, instr >> 56);
    va_print_vecsize(instr, fp);
    va_print_regfmt(instr, fp);
    va_print_slot(instr, fp);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    fputs(", ", fp);
    va_print_src(fp, instr >> 8);
     /* TODO decode */
     break;

    
   case 0x5d:
    fputs("LD_VAR_IMM_F16", fp);
    va_print_metadata(fp, instr >> 56);
    va_print_vecsize(instr, fp);
    va_print_regfmt(instr, fp);
    va_print_slot(instr, fp);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    fputs(", ", fp);
    va_print_src(fp, instr >> 8);
     /* TODO decode */
     break;

    
   case 0x66:
    fputs("LD_ATTR_IMM", fp);
    va_print_metadata(fp, instr >> 56);
    va_print_vecsize(instr, fp);
    va_print_regfmt(instr, fp);
    va_print_slot(instr, fp);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    fputs(", ", fp);
    va_print_src(fp, instr >> 8);
     /* TODO decode */
     break;

    
   case 0x67:
    fputs("LD_ATTR", fp);
    va_print_metadata(fp, instr >> 56);
    va_print_vecsize(instr, fp);
    va_print_regfmt(instr, fp);
    va_print_slot(instr, fp);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    fputs(", ", fp);
    va_print_src(fp, instr >> 8);
    fputs(", ", fp);
    va_print_src(fp, instr >> 16);
     /* TODO decode */
     break;

    
   case 0x5e:
    fputs("TODO.lea_attr", fp);
    va_print_metadata(fp, instr >> 56);
    va_print_slot(instr, fp);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
     /* TODO decode */
     break;

    
   case 0x60:
    fputs("TODO.load", fp);
    va_print_metadata(fp, instr >> 56);
    va_print_slot(instr, fp);
    fputs(" ", fp);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
     /* TODO decode */
     break;

    
   case 0x61:
    fputs("TODO.store", fp);
    va_print_metadata(fp, instr >> 56);
    va_print_slot(instr, fp);
    fputs(" ", fp);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
     /* TODO decode */
     break;

    
   case 0x7c:
    fputs("BLEND", fp);
    va_print_metadata(fp, instr >> 56);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
     /* TODO decode */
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
     /* TODO decode */
     break;

    
   case 0x7e:
    fputs("ZS_EMIT", fp);
    va_print_metadata(fp, instr >> 56);
    va_print_z(instr, fp);
    va_print_stencil(instr, fp);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    fputs(", ", fp);
    va_print_src(fp, instr >> 8);
    fputs(", ", fp);
    va_print_src(fp, instr >> 16);
     /* TODO decode */
     break;

    
   case 0x90:
     /* TODO disambiguate */
    
   case 0x91:
     /* TODO disambiguate */
    
   case 0x99:
     /* TODO disambiguate */
    
   case 0x9c:
     /* TODO disambiguate */
    
   case 0xa4:
     /* TODO disambiguate */
    
   case 0xa5:
     /* TODO disambiguate */
    
   case 0xa0:
     /* TODO disambiguate */
    
   case 0xa1:
     /* TODO disambiguate */
    
   case 0xa2:
     /* TODO disambiguate */
    
   case 0x1a0:
     /* TODO disambiguate */
    
   case 0x1a1:
     /* TODO disambiguate */
    
   case 0x1a2:
     /* TODO disambiguate */
    
   case 0xb2:
    fputs("FMA.f32", fp);
    va_print_metadata(fp, instr >> 56);
    va_print_clamp(instr, fp);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    va_print_absneg(instr, fp, 0);
    fputs(", ", fp);
    va_print_src(fp, instr >> 8);
    va_print_absneg(instr, fp, 1);
    fputs(", ", fp);
    va_print_src(fp, instr >> 16);
    va_print_absneg(instr, fp, 2);
     /* TODO decode */
     break;

    
   case 0xb3:
    fputs("FMA.v2f16", fp);
    va_print_metadata(fp, instr >> 56);
    va_print_clamp(instr, fp);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    va_print_absneg(instr, fp, 0);
    fputs(", ", fp);
    va_print_src(fp, instr >> 8);
    va_print_absneg(instr, fp, 1);
    fputs(", ", fp);
    va_print_src(fp, instr >> 16);
    va_print_absneg(instr, fp, 2);
     /* TODO decode */
     break;

    
   case 0xb4:
     /* TODO disambiguate */
    
   case 0xb5:
     /* TODO disambiguate */
    
   case 0xb6:
     /* TODO disambiguate */
    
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
     /* TODO decode */
     break;

    
   case 0xbc:
     /* TODO disambiguate */
    
   case 0xc0:
    fputs("CUBEFACE1", fp);
    va_print_metadata(fp, instr >> 56);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    va_print_absneg(instr, fp, 0);
    fputs(", ", fp);
    va_print_src(fp, instr >> 8);
    va_print_absneg(instr, fp, 1);
    fputs(", ", fp);
    va_print_src(fp, instr >> 16);
    va_print_absneg(instr, fp, 2);
     /* TODO decode */
     break;

    
   case 0xc1:
    fputs("CUBEFACE2", fp);
    va_print_metadata(fp, instr >> 56);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    va_print_absneg(instr, fp, 0);
    fputs(", ", fp);
    va_print_src(fp, instr >> 8);
    va_print_absneg(instr, fp, 1);
    fputs(", ", fp);
    va_print_src(fp, instr >> 16);
    va_print_absneg(instr, fp, 2);
     /* TODO decode */
     break;

    
   case 0xf0:
    fputs("ICMP.u32", fp);
    va_print_metadata(fp, instr >> 56);
    va_print_cmp(instr, fp);
    va_print_result_type(instr, fp);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    fputs(", ", fp);
    va_print_src(fp, instr >> 8);
     /* TODO decode */
     break;

    
   case 0xf1:
    fputs("ICMP.v2u16", fp);
    va_print_metadata(fp, instr >> 56);
    va_print_cmp(instr, fp);
    va_print_result_type(instr, fp);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    fputs(", ", fp);
    va_print_src(fp, instr >> 8);
     /* TODO decode */
     break;

    
   case 0xf2:
    fputs("ICMP.v2u16", fp);
    va_print_metadata(fp, instr >> 56);
    va_print_cmp(instr, fp);
    va_print_result_type(instr, fp);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    fputs(", ", fp);
    va_print_src(fp, instr >> 8);
     /* TODO decode */
     break;

    
   case 0xf4:
    fputs("FCMP.f32", fp);
    va_print_metadata(fp, instr >> 56);
    va_print_cmp(instr, fp);
    va_print_result_type(instr, fp);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    va_print_absneg(instr, fp, 0);
    fputs(", ", fp);
    va_print_src(fp, instr >> 8);
    va_print_absneg(instr, fp, 1);
     /* TODO decode */
     break;

    
   case 0xf5:
    fputs("FCMP.v2f16", fp);
    va_print_metadata(fp, instr >> 56);
    va_print_cmp(instr, fp);
    va_print_result_type(instr, fp);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    va_print_absneg(instr, fp, 0);
    fputs(", ", fp);
    va_print_src(fp, instr >> 8);
    va_print_absneg(instr, fp, 1);
     /* TODO decode */
     break;

    
   case 0xf8:
    fputs("ICMP.s32", fp);
    va_print_metadata(fp, instr >> 56);
    va_print_cmp(instr, fp);
    va_print_result_type(instr, fp);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    fputs(", ", fp);
    va_print_src(fp, instr >> 8);
     /* TODO decode */
     break;

    
   case 0xf9:
    fputs("ICMP.v2s16", fp);
    va_print_metadata(fp, instr >> 56);
    va_print_cmp(instr, fp);
    va_print_result_type(instr, fp);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    fputs(", ", fp);
    va_print_src(fp, instr >> 8);
     /* TODO decode */
     break;

    
   case 0xfa:
    fputs("ICMP.v2s16", fp);
    va_print_metadata(fp, instr >> 56);
    va_print_cmp(instr, fp);
    va_print_result_type(instr, fp);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    fputs(", ", fp);
    va_print_src(fp, instr >> 8);
     /* TODO decode */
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
     /* TODO decode */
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
     /* TODO decode */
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
     /* TODO decode */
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
     /* TODO decode */
     break;

    
   case 0x115:
    fputs("FADD_IMM.v2f16", fp);
    va_print_metadata(fp, instr >> 56);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    fprintf(fp, ", #0x%X",
            (uint32_t) ((instr >> 8) & MASK(32)));
     /* TODO decode */
     break;

    
   case 0x125:
    fputs("TODO.texfetch", fp);
    va_print_metadata(fp, instr >> 56);
    va_print_slot(instr, fp);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
     /* TODO decode */
     break;

    
   case 0x128:
    fputs("TODO.tex", fp);
    va_print_metadata(fp, instr >> 56);
    va_print_slot(instr, fp);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
     /* TODO decode */
     break;

    
   case 0x130:
    fputs("TODO.vartex", fp);
    va_print_metadata(fp, instr >> 56);
    va_print_slot(instr, fp);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
     /* TODO decode */
     break;

    
   case 0x160:
    fputs("FMA_RSCALE.f32", fp);
    va_print_metadata(fp, instr >> 56);
    va_print_clamp(instr, fp);
    fputs(" ", fp);
    va_print_dest(fp, (instr >> 40), true);
    fputs(", ", fp);
    va_print_src(fp, instr >> 0);
    va_print_absneg(instr, fp, 0);
    fputs(", ", fp);
    va_print_src(fp, instr >> 8);
    va_print_absneg(instr, fp, 1);
    fputs(", ", fp);
    va_print_src(fp, instr >> 16);
    va_print_absneg(instr, fp, 2);
    fputs(", ", fp);
    va_print_src(fp, instr >> 24);
     /* TODO decode */
     break;

   }
}

