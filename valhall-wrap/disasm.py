from valhall import import instructions, typesize
from mako.template import Template

template = """
#include "disassemble.h"

void
va_disasm_instr(FILE *fp, uint64_t instr)
{
   unsigned primary_opc = (instr >> 48) & MASK(9);
   unsigned secondary_opc = 0;

   switch (primary_opc) {
% for bucket in OPCODES:
    <%
        ops = OPCODES[bucket]
        ambiguous = (len(ops) > 1)
        secondary_shift = max(len(ops[0].srcs) * 8, 16)
        secondary_bits = 9 if "left" in [x.name for x in ops[0].modifiers] else 8
    %>
% if len(ops) > 0:
   case ${hex(int(bucket, base=0))}:
% if ambiguous:
	secondary_opc = (instr >> ${secondary_shift}) & MASK(${secondary_bits});
% endif
% for op in ops:
% if ambiguous:

        if (secondary_opc == ${op.opcode2}) { 
% endif
            fputs("${op.name}", fp);
            va_print_metadata(fp, instr >> 56);
% for mod in op.modifiers:
% if mod.name != "left":
% if mod.size == 1:
            if (instr & BIT(${mod.start})) fputs(".${mod.name}", fp);
% else:
            va_print_${mod.name}(instr, fp);
% endif
% endif
% endfor
            fputs(" ", fp);
% if len(op.dests) > 0:
            va_print_dest(fp, (instr >> 40), true);
% endif
% for i, src in enumerate(op.srcs):
            fputs(", ", fp);
% if src.absneg:
            va_print_float_src(fp, instr >> ${8 * i},
                    instr & BIT(${32 + 2 + ((2 - i) * 2)}),
                    instr & BIT(${32 + 3 + ((2 - i) * 2)}));
% elif src.is_float:
            va_print_float_src(fp, instr >> ${8 * i}, false, false);
% else:
            va_print_src(fp, instr >> ${8 * i});
% endif
% if src.swizzle:
            va_print_swizzle(fp, VA_OP_SIZE_${typesize(op.name)}, (instr >> ${24 + ((2 - i) * 2)}) & 3);
% endif
% if src.notted:
            if (instr & BIT(35)) fputs(".not", fp);
% endif
% endfor
% for imm in op.immediates:
            fprintf(fp, ", ${"#" if imm.name == "constant" else imm.name + ":"}0x%X",
                    (uint32_t) ((instr >> ${imm.start}) & MASK(${imm.size})));
% endfor
% if ambiguous:
        }
% endif
% endfor
     break;

% endif
% endfor
   }
}
"""

# Bucket by opcode for hierarchical disassembly
OPCODE_BUCKETS = {}
for ins in instructions:
    opc = ins.opcode
    OPCODE_BUCKETS[opc] = OPCODE_BUCKETS.get(opc, []) + [ins]

# Check that each bucket may be disambiguated
for op in OPCODE_BUCKETS:
    bucket = OPCODE_BUCKETS[op]

    # Nothing to disambiguate
    if len(bucket) < 2:
        continue

    SECONDARY = {}
    for ins in bucket:
        # Number of sources determines opcode2 placement, must be consistent
        assert(len(ins.srcs) == len(bucket[0].srcs))

        # Must not repeat, else we're ambiguous
        assert(ins.opcode2 not in SECONDARY)
        SECONDARY[ins.opcode2] = ins

print(Template(template).render(OPCODES = OPCODE_BUCKETS, typesize = typesize))
