import sys
from valhall import instructions

#test = "IADD.u32.sat r3, `r2, r1"
test = "IMUL.u32 r3, `r2, r1"

def die(str):
    print(str)
    sys.exit(1)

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
    if len(operands) != len(ins.srcs) + len(ins.dests):
        die(f"Wrong number of operands in {line}")

    # Encode each operand
    for op, dest in zip(operands, ins.dests):
        encoded |= encode_dest(op) << 40

    for i, (op, src) in enumerate(zip(operands[len(ins.dests):], ins.srcs)):
        parts = op.split('.')
        encoded |= encode_source(parts[0]) << (i * 8)
        assert(len(parts) == 1) #TODO: modifiers

    # Encode the operation itself
    encoded |= (ins.opcode << 48)

    (secondary_shift, _) = ins.secondary_info()
    encoded |= ins.opcode2 << secondary_shift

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
        else:
            die(f"TODO: mod {mod}")

    return encoded

print(hex(parse_asm(test)))
