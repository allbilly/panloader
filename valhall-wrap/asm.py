import sys
from valhall import instructions

test = "IADD.u32.sat r3, `r2, r1"

def encode_source(op, discard=False):
    if op[0] == '`':
        if op[1] != 'r':
            print(f"Expected register after discard {op}")
            sys.exit(1)
     
        return encode_source(op[1:], discard = True)

    if op[0] == 'r':
        try:
            number = int(op[1:])
        except ValueError:
            print(f"Expected number after register {op}")
            sys.exit(1)

        if number > 63 or number < 0:
            print(f"Range error on register {op}")
            sys.exit(1)

        # Encode register, number, discard
        return number | (0x40 if discard else 0)
    else:
        assert(0) #TODO: more operands

def encode_dest(op):
    if op[0] != 'r':
        print(f"Expected register destination {op}")
        sys.exit(1)

    parts = op.split(".")
    reg = parts[0]

    # TODO: write masks
    assert(len(parts) == 1)
    wrmask = 0x3

    try:
        number = int(reg[1:])
    except ValueError:
        print(f"Expected number after register {op}")
        sys.exit(1)

    if number > 63 or number < 0:
        print(f"Range error on register {op}")
        sys.exit(1)

    # Encode register, writemask
    return number | (wrmask << 6)

def parse_asm(line):
    encoded = [0] * 8

    # Figure out mnemonic
    head = line.split(" ")[0]
    opts = [ins for ins in instructions if head.startswith(ins.name)]

    if len(opts) == 0:
        print(f"No known mnemonic for {head}")
        sys.exit(1)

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
        print(f"Expected . after instruction in {head}")
        sys.exit(1)

    mods = head[len(ins.name) + 1:].split(".")

    tail = line[(len(head) + 1):]
    operands = [x.strip() for x in tail.split(",")]
    if len(operands) != len(ins.srcs) + len(ins.dests):
        print(f"Wrong number of operands in {line}")
        sys.exit(1)

    # Encode each operand
    for op, dest in zip(operands, ins.dests):
        encoded[5] = encode_dest(op)

    for i, (op, src) in enumerate(zip(operands[len(ins.dests):], ins.srcs)):
        parts = op.split('.')
        encoded[i] = encode_source(parts[0])
        assert(len(parts) == 1) #TODO: modifiers

    # Encode the operation itself
    encoded[6] |= ins.opcode & 0xFF
    encoded[7] |= (ins.opcode >> 8)
    assert(ins.opcode2 == 0) # TODO: secondary

    # Encode modifiers
    for mod in mods:
        if mod == 'sat':
            imod = [x for x in ins.modifiers if x.name == 'saturate']
            if len(imod) == 0:
                print(f"Modifier {mod} used but {ins.name} doesn't support it")
                sys.exit(1)
            
            assert(len(imod) == 1)
            imod = imod[0]

            encoded[imod.start // 8] |= (1 << (imod.start % 8))
        else:
            print(f"TODO: mod {mod}")
            sys.exit(1)


    print(ins.name, mods, operands)
    return encoded

print([hex(a) for a in parse_asm(test)])
