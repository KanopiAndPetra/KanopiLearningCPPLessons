#!/usr/bin/env python3
"""Generate P-2026-12-14-unicode-extend-sets.h from the UCD.

The version is pinned, because the oracle is a SPECIFIC stdlib: libc++ 21.
Its tables were generated from Unicode 16.0.0, and the lesson's sweep is
only meaningful if the tables it reasons with are the same ones the oracle
uses.  The script therefore asserts the table sizes against libc++ 21's own
counts, and refuses to write a header that does not match:

    GCB=Extend    2198
    InCB=Extend   2192
    InCB=Linker      6
    D                  1   (U+200C ZERO WIDTH NON-JOINER)

Regenerate with:
    python3 P-2026-12-14-generate-sets.py

Sources:
    https://www.unicode.org/Public/16.0.0/ucd/auxiliary/GraphemeBreakProperty.txt
    https://www.unicode.org/Public/16.0.0/ucd/DerivedCoreProperties.txt
"""
import os
import urllib.request

VERSION = "16.0.0"
UCD = f"https://www.unicode.org/Public/{VERSION}/ucd"
OUT_DIR = os.path.dirname(os.path.abspath(__file__))

# What libc++ 21's own tables contain, as measured by reading them.
EXPECT_GCB_EXTEND = 2198
EXPECT_INCB_EXTEND = 2192
EXPECT_INCB_LINKER = 6
EXPECT_D = [0x200C]


def fetch(rel):
    url = f"{UCD}/{rel}"
    with urllib.request.urlopen(url, timeout=60) as r:
        data = r.read().decode("utf-8")
    print(f"fetched {rel} ({len(data)} bytes)")
    return data


def ranges_whole_file(text, field, value):
    """Every code point whose field `field` equals `value`."""
    out = set()
    for line in text.split("\n"):
        line = line.split("#")[0].strip()
        if not line:
            continue
        parts = [p.strip() for p in line.split(";")]
        if len(parts) <= field or parts[field] != value:
            continue
        rng = parts[0]
        a, b = (rng.split("..") if ".." in rng else (rng, rng))
        out.update(range(int(a, 16), int(b, 16) + 1))
    return out


def section(text, header):
    """The lines of one '# <header>' section of DerivedCoreProperties.txt."""
    out, on = [], False
    for line in text.split("\n"):
        s = line.strip()
        if s.startswith("#"):
            if on:
                break
            if header in s:
                on = True
            continue
        if on:
            out.append(line)
    return out


def cp_set(lines, field, value):
    out = set()
    for line in lines:
        line = line.split("#")[0].strip()
        if not line:
            continue
        parts = [p.strip() for p in line.split(";")]
        if len(parts) <= field or parts[field] != value:
            continue
        rng = parts[0]
        a, b = (rng.split("..") if ".." in rng else (rng, rng))
        out.update(range(int(a, 16), int(b, 16) + 1))
    return out


def to_ranges(cps):
    """A sorted set of code points -> a list of inclusive (lo, hi) ranges."""
    out = []
    for cp in sorted(cps):
        if out and cp == out[-1][1] + 1:
            out[-1][1] = cp
        else:
            out.append([cp, cp])
    return [(a, b) for a, b in out]


gcb_text = fetch("auxiliary/GraphemeBreakProperty.txt")
dcp_text = fetch("DerivedCoreProperties.txt")

gcb_extend = ranges_whole_file(gcb_text, 1, "Extend")
incb_extend = cp_set(section(dcp_text, "Indic_Conjunct_Break=Extend"), 2, "Extend")
incb_linker = cp_set(section(dcp_text, "Indic_Conjunct_Break=Linker"), 2, "Linker")
incb_cons = cp_set(section(dcp_text, "Indic_Conjunct_Break=Consonant"), 2, "Consonant")

d = gcb_extend - incb_extend - incb_linker

print()
print("  GCB=Extend   : %d" % len(gcb_extend))
print("  InCB=Extend  : %d" % len(incb_extend))
print("  InCB=Linker  : %d" % len(incb_linker))
print("  InCB=Consonant: %d" % len(incb_cons))
print("  D (GCB=Extend minus InCB=Extend u InCB=Linker): %d" % len(d))
for cp in sorted(d):
    print("      U+%04X" % cp)

# The checks that make the header trustworthy: it must agree with the
# tables the oracle itself uses.
assert len(gcb_extend) == EXPECT_GCB_EXTEND, (
    "GCB=Extend is %d, libc++ 21 has %d" % (len(gcb_extend), EXPECT_GCB_EXTEND))
assert len(incb_extend) == EXPECT_INCB_EXTEND, (
    "InCB=Extend is %d, libc++ 21 has %d" % (len(incb_extend), EXPECT_INCB_EXTEND))
assert len(incb_linker) == EXPECT_INCB_LINKER, (
    "InCB=Linker is %d, libc++ 21 has %d" % (len(incb_linker), EXPECT_INCB_LINKER))
assert sorted(d) == EXPECT_D, (
    "D is %s, libc++ 21 has %s" % (
        ["U+%04X" % c for c in sorted(d)],
        ["U+%04X" % c for c in EXPECT_D]))
print("  all four checks against libc++ 21's own tables: OK")


def emit(name, cps):
    lines = ["inline constexpr CodePointRange %s[] = {" % name]
    for lo, hi in to_ranges(cps):
        lines.append("    {0x%04Xu, 0x%04Xu}," % (lo, hi))
    lines.append("};")
    lines.append("")
    return "\n".join(lines)


hdr = [
    "// P-2026-12-14-unicode-extend-sets.h -- GENERATED, do not edit by hand.",
    "//",
    "// Regenerate with:",
    "//   python3 P-2026-12-14-generate-sets.py",
    "//",
    "// Source: the Unicode Character Database, %s:" % VERSION,
    "//   auxiliary/GraphemeBreakProperty.txt   (GCB=Extend)",
    "//   DerivedCoreProperties.txt             (InCB=Extend/Linker/Consonant)",
    "//",
    "// WHY ONE VERSION, AND WHY THIS ONE",
    "// ------------------------------------",
    "//   The oracle is a SPECIFIC standard library -- libc++ 21 -- and its",
    "//   own tables were generated from Unicode %s.  The lesson's sweep is" % VERSION,
    "//   only meaningful if the tables it reasons with are the SAME tables",
    "//   the oracle uses; otherwise the sweep measures the version gap",
    "//   instead of the rule.  The generator asserts all four counts",
    "//   against libc++ 21's own tables, so this header cannot drift.",
    "//",
    "// WHY TWO TABLES",
    "// --------------",
    "//   UAX #29's GB9c left context is",
    "//",
    "//     \\p{InCB=Consonant} [ \\p{InCB=Extend} \\p{InCB=Linker} ]*",
    "//     \\p{InCB=Linker} [ \\p{InCB=Extend} \\p{InCB=Linker} ]*",
    "//",
    "//   -- InCB=Extend, NOT the Grapheme_Cluster_Break property that is",
    "//   also called \"Extend\".  The two sets are NOT nested, and their",
    "//   symmetric difference is 8 code points:",
    "//     GCB=Extend \\ InCB=Extend = 7 -- the six InCB=Linker code",
    "//       points (U+094D U+09CD U+0ACD U+0B4D U+0C4D U+0D4D) plus",
    "//       U+200C ZERO WIDTH NON-JOINER;",
    "//     InCB=Extend \\ GCB=Extend = 1 -- U+200D ZERO WIDTH JOINER,",
    "//       whose Grapheme_Cluster_Break is ZWJ, not Extend.",
    "//   Excluding InCB=Linker, the difference is exactly one code",
    "//   point: U+200C.",
    "//",
    "#pragma once",
    "",
    "#include <cstdint>",
    "",
    "struct CodePointRange {",
    "    char32_t lo;",
    "    char32_t hi;",
    "};",
    "",
    emit("kGcbExtend", gcb_extend),
    emit("kIncbExtend", incb_extend),
    emit("kIncbLinker", incb_linker),
    emit("kIncbConsonant", incb_cons),
]

path = os.path.join(OUT_DIR, "P-2026-12-14-unicode-extend-sets.h")
open(path, "w", encoding="utf-8").write("\n".join(hdr))
print("wrote %s (%d bytes)" % (path, os.path.getsize(path)))
