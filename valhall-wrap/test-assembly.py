from asm import parse_asm, ParseError
import sys
import struct
import subprocess

def parse_hex_8(s):
    b = [int(x, base=16) for x in s.split(' ')]
    return sum([x << (8 * i) for i, x in enumerate(b)])

# These should not throw exceptions
def positive_test(machine, assembly):
    try:
        expected = parse_hex_8(machine)
        val = parse_asm(assembly)
        if val != expected:
            return f"Expected {hex(expected)} but got {hex(val)}"
    except ParseError as exc:
        return f"Unexpected exception: {exc}"

# These should throw exceptions
def negative_test(assembly):
    try:
        parse_asm(assembly)
        return "Expected exception"
    except Exception:
        return None

def disassembler_test(machine, case):
    packed = struct.pack('<Q', parse_hex_8(machine))
    proc = subprocess.run(['./disassembler', '-'], input = packed, capture_output = True)
    actual = proc.stdout.strip().decode()
    expected = case.strip()

    if actual != expected:
        return f"Expected {expected} but got {actual}"

PASS = []
FAIL = []

def record_case(case, error):
    if error is None:
        PASS.append(case)
    else:
        FAIL.append((case, error))

# First, positive tests
with open("assembler-cases.txt", "r") as f:
    cases = f.read().split('\n')
    cases = [x for x in cases if len(x) > 0 and x[0] != '#']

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
    for (fail, err) in FAIL:
        print("")
        print(fail)
        print(err)
    sys.exit(1)
