import textwrap
import xml.etree.ElementTree as ET
tree = ET.parse('ISA.xml')
root = tree.getroot()

# All instructions in the ISA
instructions = []

class Modifier:
    def __init__(self, name, start, size):
        self.name = name
        self.start = start
        self.size = size

def Flag(name, start):
    return Modifier(name, start, 1)

MODIFIERS = {
    "regfmt": Modifier("regfmt", 24, 3),
    "vecsize": Modifier("vecsize", 28, 2),

    "slot": Modifier("slot", 30, 2),
    "roundmode": Modifier("roundmode", 30, 2),
    "saturate": Flag("saturate", 30),
    "result_type": Modifier("result_type", 30, 2),

    "cmp": Modifier("cmp", 32, 3),
    "clamp": Modifier("clamp", 32, 3),
}

# Model a single instruction
class Source:
    def __init__(self, is_float = False, swizzle = False, absneg = False, notted = False):
        self.is_float = is_float or absneg
        self.absneg = absneg
        self.notted = notted
        self.swizzle = swizzle

class Dest:
    def __init__(self):
        pass

class Immediate:
    def __init__(self, name, start, size):
        self.name = name
        self.start = start
        self.size = size

class Instruction:
    def __init__(self, name, opcode, opcode2, srcs = [], dests = [], immediates = [], modifiers = []):
        self.name = name
        self.srcs = srcs
        self.dests = dests
        self.opcode = opcode
        self.opcode2 = opcode2
        self.immediates = immediates
        self.modifiers = modifiers

    def __str__(self):
        return self.name

# Build a single source from XML
def build_source(el):
    return Source(absneg = el.get('absneg', False),
            is_float = el.get('float', False),
            swizzle = el.get('swizzle', False),
            notted = el.get('not', False))

def build_imm(el):
    return Immediate(el.attrib['name'], int(el.attrib['start']), int(el.attrib['size']))

# Build a single instruction from XML and group based overrides
def build_instr(el, overrides = {}):
    # Get overridables
    name = overrides.get('name') or el.attrib.get('name')
    opcode = overrides.get('opcode') or el.attrib.get('opcode')
    opcode2 = overrides.get('opcode2') or el.attrib.get('opcode2')

    # Get explicit sources/dests
    sources = [build_source(src) for src in el.findall('src')]
    dests = [Dest() for dest in el.findall('dest')]

    # Get implicit ones
    sources = sources + ([Source()] * int(el.attrib.get('srcs', 0)))
    dests = dests + ([Dest()] * int(el.attrib.get('dests', 0)))

    # Get immediates
    imms = [build_imm(imm) for imm in el.findall('imm')]

    # Get standard modifiers
    modifiers = []
    for mod in MODIFIERS:
        if len(el.findall(mod)) > 0:
            modifiers.append(MODIFIERS[mod])

    # Get specific modifiers
    for mod in el.findall('mod'):
        modifiers.append(Modifier(mod.attrib['name'], int(mod.attrib['start']), int(mod.attrib['size'])))

    instr = Instruction(name, opcode, opcode2, srcs = sources, dests = dests, immediates = imms, modifiers = modifiers)

    instructions.append(instr)

# Build all the instructions in a group by duplicating the group itself with
# overrides for each distinct instruction
def build_group(el):
    for ins in el.findall('ins'):
        build_instr(el, overrides = {
            'name': ins.attrib['name'],
            'opcode': ins.attrib.get('opcode'),
            'opcode2': ins.attrib.get('opcode2'),
        })

# Parse out the instructions
for child in root:
    if child.tag == 'group':
        build_group(child)
    else:
        assert(child.tag == 'ins')
        build_instr(child)

# Parses out the size part of an opocde name
def typesize(opcode):
    if opcode[-3:] == '128':
        return 128
    if opcode[-2:] == '48':
        return 48
    elif opcode[-1] == '8':
        return 8
    else:
        try:
            return int(opcode[-2:])
        except:
            return 32

#-----------------------------------------------------------------------------------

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
