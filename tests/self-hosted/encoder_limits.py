"""Checks the arm64 encoder's immediates at their limits against the
assembler: tests/self-hosted/encoder_limits.quest encodes each instruction
form that takes an immediate, a shift, a bit number, an offset, or a distance
at the edges of its range, between them, and one step past each edge, and
prints each case's word beside the printer's assembly for it. clang -c
assembles the cases within range, each label (or local function) defined that
many bytes from its branch, and the encoder's words must be the object's
__text. The cases past a limit must raise unencodable, except those in
UNCHECKED, fields the encoder does not check yet, which must still not raise
(so that the list goes when the encoder checks them).
tests/self-hosted/encoder.py checks the immediates real programs make; this
checks the rest. run_tests.py --self-hosted runs it (docs/testing.md).

    python tests/self-hosted/encoder_limits.py DRIVER
"""

from __future__ import annotations

import os
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

from encoder import MachO

ROOT_DIR = Path(__file__).resolve().parent.parent.parent
PROGRAM = ROOT_DIR / "tests" / "self-hosted" / "encoder_limits.quest"

# The cases past a limit that the encoder encodes rather than refuses, by
# their assembly: fields c3546f01 left unchecked, which the backend is not
# meant to fill with such values, but which then spill into their neighbors
# or encode another instruction (an index's shift is taken as whether to
# shift at all)
UNCHECKED = {
    # movz and movk: a halfword and a shift of 0, 16, 32, or 48
    "movz x0, #65536, lsl #0", "movz x0, #~1, lsl #0", "movz x0, #1, lsl #64", "movz x0, #1, lsl #8",
    "movk x0, #65536, lsl #48", "movk x0, #1, lsl #64",
    # add's shift, 0 or 12
    "add x0, x1, #1, lsl #24", "add x0, x1, #1, lsl #1",
    # A logical immediate of all zeros or all ones, which is none
    "and x0, x1, #0x0", "and x0, x1, #0xffffffffffffffff", "orr x0, x1, #0x0", "orr x0, x1, #0xffffffffffffffff",
    "eor x0, x1, #0x0", "eor x0, x1, #0xffffffffffffffff",
    # ccmp's nzcv, 0 to 15
    "ccmp x0, #0, #16, eq", "ccmp x0, #0, #-1, eq", "ccmp x0, x1, #16, eq", "ccmp x0, x1, #-1, eq",
    # An index register's shift, 0 or the log of the width
    "ldr x0, [x1, x2, lsl #4]", "ldr x0, [x1, x2, lsl #1]", "ldr d31, [x1, x2, lsl #4]", "ldr d31, [x1, x2, lsl #1]",
    "ldrsw x0, [x1, x2, lsl #3]", "ldrsw x0, [x1, x2, lsl #1]", "ldrsb x0, [x1, x2, lsl #1]",
    "ldrb w30, [x1, x2, lsl #1]", "str x0, [x1, x2, lsl #4]", "str x0, [x1, x2, lsl #1]", "str d0, [x1, x2, lsl #4]",
    "str d0, [x1, x2, lsl #1]", "str xzr, [x1, x2, lsl #4]", "str xzr, [x1, x2, lsl #1]", "str w0, [x1, x2, lsl #3]",
    "str w0, [x1, x2, lsl #1]", "str s1, [x1, x2, lsl #3]", "str s1, [x1, x2, lsl #1]", "strb w0, [x1, x2, lsl #1]",
    # brk's 16 bits
    "brk #65536", "brk #-1",
    # tbz's and tbnz's bit, 0 to 63 (64 sets a bit past the word's 32), by
    # their label as L
    "tbz x0, #64, L", "tbz x0, #-1, L", "tbnz x0, #64, L",
}


def cases(driver: str, build: Path) -> tuple[list[tuple[bool, str, int, str, str]], str]:
    """The program's cases: whether each is within its limits, its label
    (or "-"), the label's distance in bytes, the encoder's word in hexadecimal
    or why it is unencodable, and its assembly; or why there are none."""
    ran = subprocess.run([driver, "--build-dir", str(build), str(PROGRAM)], capture_output=True, text=True,
                         env={**os.environ, "QUEST_HOME": str(ROOT_DIR)}, cwd=ROOT_DIR, timeout=600)
    if ran.returncode != 0:
        return [], f"{PROGRAM.name} failed:\n{(ran.stdout + ran.stderr)[-4000:]}"
    found = []
    for line in ran.stdout.splitlines():
        within, label, distance, result, assembly = line.split("\t", 4)
        # Quest writes a negative Int with ~
        found.append((within == "in", label, int(distance.replace("~", "-")), result, assembly.strip()))
    return found, ""


def check(driver: str) -> tuple[int, list[str]]:
    with tempfile.TemporaryDirectory() as d:
        root = Path(d)
        found, failed = cases(driver, root / "build")
        if failed:
            return 0, [failed]
        problems: list[str] = []
        assembled = []
        for within, label, distance, result, assembly in found:
            refused = result.startswith("unencodable")
            # (named apart from its label, which is numbered by its place)
            unchecked = assembly.replace(label, "L") if label != "-" else assembly
            unchecked = unchecked in UNCHECKED
            if within and refused:
                problems.append(f"{assembly}: {result}, though within its limits")
            elif within:
                assembled.append((label, distance, int(result, 16), assembly))
            elif unchecked and refused:
                problems.append(f"{assembly}: {result}, so it is no longer UNCHECKED")
            elif not refused and not unchecked:
                problems.append(f"{assembly}: encoded as {result}, though past its limits")
        # Each label is set relative to the instruction after it, which
        # .set places where the next instruction goes
        lines = ["\t.text", "\t.p2align 2"]
        for label, distance, _, assembly in assembled:
            if label != "-":
                lines.append(f"\t.set {label}, . + {distance}")
            lines.append(f"\t{assembly}")
        source = root / "limits.s"
        source.write_text("\n".join(lines) + "\n", encoding="utf-8")
        obj = root / "limits.o"
        built = subprocess.run(["clang", "-c", "-arch", "arm64", str(source), "-o", str(obj)], capture_output=True,
                               text=True)
        if built.returncode != 0:
            return len(found), problems + [f"clang -c failed:\n{built.stderr[-4000:]}"]
        _, text, relocs = MachO(obj).sections.get(("__TEXT", "__text"), (0, b"", []))
        if len(text) != 4 * len(assembled):
            problems.append(f"{len(assembled)} cases assembled into {len(text)} bytes")
        relocated = {address for address, _, _ in relocs}
        for k, (_, _, word, assembly) in enumerate(assembled[:len(text) // 4]):
            actual = struct.unpack_from("<I", text, 4 * k)[0]
            if 4 * k in relocated:
                problems.append(f"{assembly}: the assembler left a relocation")
            elif actual != word:
                problems.append(f"{assembly}: encoded as {word:08x}, the assembler's {actual:08x}")
        return len(found), problems


if __name__ == "__main__":
    if len(sys.argv) != 2:
        print(__doc__)
        sys.exit(2)
    count, found = check(str(Path(sys.argv[1]).resolve()))
    for problem in found[:200]:
        print(problem)
    print(f"encoder_limits: {count} cases, {len(found)} problems")
    sys.exit(1 if found or count == 0 else 0)
