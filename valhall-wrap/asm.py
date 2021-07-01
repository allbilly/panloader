import sys
from valhall import instructions

def die(s):
    print(s)
    sys.exit(1)

def die_if(cond, s):
    if cond:
        die(s)

def encode_source(op, discard=False):
    if op[0] == '`':
        if op[1] != 'r':
            die(f"Expected register after discard {op}")
     
        return encode_source(op[1:], discard = True)

    if op[0] == 'r':
        try:
            number = int(op[1:])
        except ValueError:
            die(f"Expected number after register {op}")

        if number > 63 or number < 0:
            die(f"Range error on register {op}")

        # Encode register, number, discard
        return number | (0x40 if discard else 0)
    elif op[0] == 'u':
        try:
            number = int(op[1:])
        except ValueError:
            die(f"Expected number after uniform {op}")

        if number > 63 or number < 0:
            die(f"Range error on register {op}")

        # Encode number, uniform
        return number | 0x80
    elif op[0] == 'i':
        return int(op[3:]) | 0xC0
    else:
        assert(0) #TODO: more operands

def encode_dest(op):
    if op[0] != 'r':
        die(f"Expected register destination {op}")

    parts = op.split(".")
    reg = parts[0]

    # TODO: write masks
    assert(len(parts) == 1)
    wrmask = 0x3

    try:
        number = int(reg[1:])
    except ValueError:
        die(f"Expected number after register {op}")

    if number > 63 or number < 0:
        die(f"Range error on register {op}")

    # Encode register, writemask
    return number | (wrmask << 6)

def parse_asm(line):
    encoded = 0

    # Figure out mnemonic
    head = line.split(" ")[0]
    opts = [ins for ins in instructions if head.startswith(ins.name)]

    if len(opts) == 0:
        die(f"No known mnemonic for {head}")

    if len(opts) > 1:
        print(f"Ambiguous mnemonic for {head}")
        print(f"Options:")
        for ins in opts:
            print(f"  {ins}")
        sys.exit(1)

    assert(len(opts) == 1)
    ins = opts[0]

    # Split off modifiers
    if len(head) > len(ins.name) and head[len(ins.name)] != '.':
        die(f"Expected . after instruction in {head}")

    mods = head[len(ins.name) + 1:].split(".")

    tail = line[(len(head) + 1):]
    operands = [x.strip() for x in tail.split(",")]
    if len(operands) != len(ins.srcs) + len(ins.dests) + len(ins.immediates):
        die(f"Wrong number of operands in {line}")

    # Encode each operand
    for op, dest in zip(operands, ins.dests):
        encoded |= encode_dest(op) << 40

    for i, (op, src) in enumerate(zip(operands[len(ins.dests):], ins.srcs)):
        parts = op.split('.')
        encoded |= encode_source(parts[0]) << (i * 8)

        for mod in parts[1:]:
            # Check the modifier is legal
            if mod[0] == "w":
                pass
            elif mod in ["abs", "neg"]:
                die_if(not src.absneg, f"{ins.name} does not support {mod} on src {i}")
            elif mod == "not":
                die_if(not src.notted, f"{ins.name} does not support not on src {i}")
            elif mod in ["h00", "h01", "h10", "h11", "h0", "h1"]:
                die_if(not src.swizzle, f"{ins.name} does not support swizzles on src {i}")
            else:
                die(f"Unknown modifier {mod}")

            # Encode the modifier
            if mod == "abs":
                encoded |= (1 << ins.bit_abs(i))
            elif mod == "neg":
                encoded |= (1 << ins.bit_neg(i))
            elif mod == "not":
                encoded |= (1 << 35)
            elif mod[0] == "w":
                encoded |= int(mod[1:]) << 26
            elif mod[0] == "h":
                die("TODO") # TODO

        for i, (op, imm) in enumerate(zip(operands[len(ins.dests) + len(ins.srcs):], ins.immediates)):
            if op[0] == '#':
                die_if(imm.name != 'constant', "Wrong syntax for immediate")
                parts = [imm.name, op[1:]]
            else:
                parts = op.split(':')
                die_if(len(parts) != 2, f"Wrong syntax for immediate, wrong number of colons in {op}")
                die_if(parts[0] != imm.name, f"Wrong immediate, expected {imm.name}, got {parts[0]}")

            try:
                val = int(parts[1], base = 0)
            except ValueError:
                die(f"Could not parse value of {op}")
            die_if(imm.signed, "TODO: sign extension") # TODO
            die_if(val >= (1 << imm.size), f"Value {val} overflows range of immediate {imm.name}")
            encoded |= (val << imm.start)

    # Encode the operation itself
    encoded |= (ins.opcode << 48)
    encoded |= (ins.opcode2 << ins.secondary_shift)

    # Encode modifiers
    for mod in mods:
        if len(mod) == 0:
            continue

        if mod == 'sat':
            imod = [x for x in ins.modifiers if x.name == 'saturate']
            if len(imod) == 0:
                die(f"Modifier {mod} used but {ins.name} doesn't support it")
            
            assert(len(imod) == 1)
            imod = imod[0]

            encoded |= (1 << imod.start)
        elif mod =='unk1':
            encoded |= (1 << 57)
        else:
            die(f"TODO: mod {mod}")

    return encoded

# ---
import struct
with open("input.txt", "r") as f:
    INSTRS = [parse_asm(ln) for ln in f.read().strip().split('\n')]

SHADD = 0x01ABC00020273C80
STORE = 0x7861420218000040
INSTRS = INSTRS + [SHADD, STORE] # Write out r2 to u0:u1 + (r60 * 4)

packed = b''.join([struct.pack('<Q', x) for x in INSTRS])
with open("dump.bin", "wb") as f:
    f.write(packed)

