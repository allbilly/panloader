import textwrap
import xml.etree.ElementTree as ET
from valhall import MODIFIERS

tree = ET.parse('ISA.xml')
root = tree.getroot()

SRCMODIFIERS = ["not", "lane", "lanes", "widen", "swizzle"]

def syntax_for_src(i, el, only_one = False):
    base = "src" if only_one else f"src{i}"

    if "absneg" in el.attrib:
        base = base + "{.abs}{.neg}"

    for srcmod in SRCMODIFIERS:
        if srcmod in el.attrib:
            base = base + "{." + srcmod + "}"

    return base

def make_syntax_sr(el):
    read = el.attrib.get('read', None) == "true"
    write = el.attrib.get('write', None) == "true"
    assert(read or write)

    return "@" + ("r" if read else "") + ("w" if write else "")

def make_syntax(ins):
    mods = ["{." + el.attrib['name'] + "}" for el in ins.findall('mod') if "implied" not in el.attrib]

    for mod in MODIFIERS:
        if len(ins.findall(mod)) > 0:
            mods.append("{." + mod + "}")

    nr_dests = int(ins.attrib['dests']) if 'dests' in ins.attrib else 0
    nr_dests = max(nr_dests, len(ins.findall("dest")))
    dests = [f"dest{i}" for i in range(nr_dests)]
    if nr_dests == 1:
        dests = ["dest"]

    all_srcs = ins.findall('src')
    srcs = [syntax_for_src(i, s, len(all_srcs) == 1) for i, s in enumerate(ins.findall('src'))]
    if len(srcs) == 0:
        nr_srcs = int(ins.attrib['srcs']) if 'srcs' in ins.attrib else 0
        if nr_srcs > 1:
            srcs = [f"src{i}" for i in range(nr_srcs)]
        elif nr_srcs == 1:
            srcs = ["src"]

    imms = [f"#{el.attrib['name']}" for el in ins.findall('imm')]

    sr = [make_syntax_sr(el) for el in ins.findall('sr')]

    return "".join(mods) + " " + (", ".join(sr + dests + srcs + imms))

def print_description(el):
    descs = el.findall('desc')
    assert(len(descs) <= 1)
    for desc in descs:
        print(textwrap.dedent(desc.text).strip())
        print("")

def print_markdown_for_instr(el):
    print(f"### {el.attrib['name']}")
    print("")
    print(f"{el.attrib['title']}.")
    print("")
    print_description(el)

    if el.tag == 'ins':
        syn = make_syntax(el)
        print("`" + el.attrib['name'] + syn + "`")
        print("")
        print(f"Opcode {el.attrib['opcode']}")

        if "opcode2" in el.attrib:
            print("")
            print(f"Secondary opcode {el.attrib['opcode2']}")
    else:
        assert(el.tag == 'group')
        syn = make_syntax(el)
        for ins in el.findall('ins'):
            print("`" + ins.attrib['name'] + syn + " `\\")

        shared_primary = "opcode" in el.attrib
        if shared_primary:
            print("")
            print(f"Primary opcode {el.attrib['opcode']}")

        print("")
        if shared_primary:
            print("Mnemonic | Secondary opcode")
        else:
            print("Mnemonic | Opcode")
        print("--------|-------")
        for ins in el.findall('ins'):
            name = ins.attrib['name']
            opcode = ins.attrib['opcode2' if shared_primary else 'opcode']
            opcode = hex(int(opcode, base=0))
            print(f"{name} | {opcode}")

    print("")

    if len(el.findall('dest')) > 0:
        for i, dst in enumerate(el.findall('dest')):
            if dst.text is not None and len(dst.text) > 0:
                print(f"Destination {i}: {dst.text} \\")
        print("")

    if len(el.findall('src')) > 0:
        for i, src in enumerate(el.findall('src')):
            if src.text is not None and len(src.text) > 0:
                print(f"Source {i}: {src.text} \\")
        print("")

    if len(el.findall('mod')) > 0:
        for imm in el.findall('mod'):
            start = int(imm.attrib['start'])
            size = int(imm.attrib['size'])
            end = start + size - 1
            print(f"Modifier `{imm.attrib['name']}` at [{start}, {end}] \\")
        print("")

    if len(el.findall('imm')) > 0:
        for imm in el.findall('imm'):
            start = int(imm.attrib['start'])
            size = int(imm.attrib['size'])
            end = start + size - 1
            print(f"Immediate `{imm.attrib['name']}` at [{start}, {end}] \\")
        print("")

def print_lut(el):
    print("### Table of immediates in the Valhall ISA")
    print("")
    print("Index | Value | Description")
    print("------|-------|------------")
    for i, constant in enumerate(el.findall('constant')):
        print(f"{i} | `{constant.text}` | {constant.attrib['desc']}")
    print("")

def print_enum(el):
    print(f"### {el.attrib['name']}")
    print("")
    print_description(el)

    defaults = [x for x in el.findall('value') if x.attrib.get('default', '') == 'true']
    if len(defaults) > 0:
        assert(len(defaults) == 1)
        print(f"The default value is `{defaults[0].text}`.")
        print("")

    descriptions = any(['desc' in x.attrib for x in el])

    if descriptions:
        print("Index | Value | Description")
        print("------|-------|------------")
    else:
        print("Index | Value")
        print("------|------")

    i = 0
    for child in el:
        assert(child.tag in ["desc", "value", "reserved"])
        if child.tag == "desc":
            continue
        elif child.tag == "reserved":
            print(f"{i} | _Reserved_" + (" | " if descriptions else ""))
        elif child.tag == "value":
            if descriptions:
                print(f"{i} | `{child.text}` | {child.attrib.get('desc', '')}")
            else:
                print(f"{i} | `{child.text}`")

        i = i + 1

    print("")

for child in root:
    if child.tag == "enum":
        print_enum(child)
    elif child.tag == "lut":
        print_lut(child)
    elif child.tag in ["ins", "group"]:
        print_markdown_for_instr(child)

    print("\\pagebreak")
    print("")
