from asm import parse_asm
import sys
import struct
import subprocess

def parse_hex_8(s):
    b = [int(x, base=16) for x in s.split(' ')]
    return sum([x << (8 * i) for i, x in enumerate(b)])

# These should not throw exceptions
def positive_test(machine, assembly):
    try:
        val = parse_asm(assembly)
        return val == parse_hex_8(machine)
    except Exception:
        return False

    return False

# These should throw exceptions
def negative_test(assembly):
    try:
        parse_asm(assembly)
        return False
    except Exception:
        return True

def disassembler_test(machine, case):
    packed = struct.pack('<Q', parse_hex_8(machine))
    proc = subprocess.run(['./disassembler', '-'], input = packed, capture_output = True)
    return proc.stdout.strip().decode() == case.strip()

PASS = []
FAIL = []

def record_case(case, success):
    if success:
        PASS.append(case)
    else:
        FAIL.append(case)

# First, positive tests
with open("assembler-cases.txt", "r") as f:
    cases = f.read().split('\n')
    cases = [x for x in cases if len(x) > 0]

    for case in cases:
        (machine, assembly) = case.split('    ')
        record_case(case, positive_test(machine, assembly))
        record_case(case, disassembler_test(machine, case))

with open("negative-cases.txt", "r") as f:
    cases = f.read().split('\n')
    cases = [x for x in cases if len(x) > 0]

    for case in cases:
        record_case(case, negative_test(case))
 
print("Passed {}/{} tests.".format(len(PASS), len(PASS) + len(FAIL)))

if len(FAIL) > 0:
    print("Failures:")
    for fail in FAIL:
        print(fail)
    sys.exit(1)
