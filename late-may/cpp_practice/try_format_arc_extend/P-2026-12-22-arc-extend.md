# P-2026-12-22 — THE LAST PREDICATE: the arc's own Extend table, and the 38 that were 37

**Lesson file:** `P-2026-12-22-arc-extend.cpp`
**Directory:** `late-may/cpp_practice/try_format_arc_extend/`
**Standard:** C++23 (`-std=c++23`, Apple clang 21.0.0)
**Flags:** `-Wall -Wextra -Wpedantic -Werror -Wshadow -Wconversion -Wsign-conversion` — zero warnings
**Carried forward:** `try_format_virama_blocks/P-2026-12-14-unicode-extend-sets.h` (the UCD 16.0.0 sets); the arc's own consonant/linker rows from Dec 21; the arc's own Extend table (`is_cluster_extend`) from `try_format_the_1674/P-2026-12-17-the-1674.cpp`

## Topic

Closes Dec 21's "Where we go next" item (1) — the last uncarried predicate — and
item (3), which named the single code point it could move:

> item (1): "The arc's own `InCB=Extend` table is the last uncarried
> predicate. Every run today holds Extend at the source's. For the 36 Kannada
> over-claims the linker is the arc-only U+0CCD, so the arc's Extend table
> decides whether the `[Extend|Linker]*` run can reach it at all. Dec 20
> measured that the arc's Kannada Extend row is correct (`GCB=Extend`), so the
> risk is bounded — but it is unmeasured, and it is the only predicate left
> that could move today's 37."

> item (3): "U+0D3E is the interesting inert case. It is inert only because
> the *source's* Extend set contains it. If the arc's own Extend table does
> not contain U+0D3E, the arc's complete model makes it live — the one code
> point where carrying the arc's Extend table changes the verdict."

**Today's answer: item (3) is CONFIRMED, and item (1)'s "risk is bounded" was
right about the linker rows and wrong about the consonant rows — the arc's own
Extend table moves 38 verdicts, not 1.**

GB9c is now parameterised on **three** predicates, so the arc has a *complete*
model for the first time:

| model | consonant | linker | Extend |
|---|---|---|---|
| **SRC** | source | source | source |
| **ARC** | arc | arc | **arc** |
| **MIX** | arc | arc | source — this is Dec 21's model |

## The honest caveat, stated first

The arc has **no `InCB=Extend` table at all.** What it carries is
`is_cluster_extend` — 15 clauses, 573 code points, a `GCB`-flavoured Extend
that Dec 17 measured against libc++ 21 and the UCD. Today that table is
substituted for `InCB=Extend` because it is the closest thing the arc has.
Every number below is a statement about *that* substitution, not about a
table the arc actually ships for this property.

## The arc's Extend table, measured against the source's `InCB=Extend`

```
verbatim clauses == sorted table over 0..U+10FFFF : mismatches 0
arc Extend  (sweep)   : 573
src InCB=Extend       : 2192
both                  : 518
arc-only (over-claim) : 55
src-only (under-claim): 1674
```

The **1,674** under-claims are Dec 17's number, re-derived here against a
*different* source predicate — Dec 17 measured against the union of libc++'s
tables and the UCD's Extend sets; today against `InCB=Extend` alone. Same
count, which is a nice independent confirmation that Dec 17's 1,674 is a
property of the arc's table rather than of the source it was compared to.

The carry is verified structurally: the 15 verbatim clauses (copied in the
original's clause order, viramas last) and a sorted 15-row table agree on
**every one of the 1,114,112 code points**.

## The two named code points

```
U+0D3E  src InCB=Extend yes   arc Extend no
U+0CCD  src InCB=Extend yes   arc Extend yes   arc linker yes
U+200C  src InCB=Extend no    arc Extend no    (the ZWNJ of Dec 17)
```

U+0D3E is in the source's Extend and **not** in the arc's — item (3)'s premise
holds. U+0CCD is in the arc's Extend *and* the arc's linker table, so the
Kannada run can reach it under the arc's own tables. U+200C is in neither
`InCB=Extend` nor the arc's table, so the ZWNJ that Dec 17 was about does not
enter GB9c at all.

## Linker over-claims: unchanged, 2 live / 7 inert

```
U+0CCD Kannada              arc anchor U+0C95  SRC=no  ARC=yes MIX=yes -> LIVE divergence
U+0D3B Malayalam            arc anchor U+0D04  SRC=no  ARC=yes MIX=yes -> LIVE divergence
U+1B44 Balinese             no ARC consonant in block -> INERT (unchanged)
U+A9C0 Javanese             no ARC consonant in block -> INERT (unchanged)
U+11A34 Zanabazar Square     no ARC consonant in block -> INERT (unchanged)
U+11A35 Zanabazar Square     no ARC consonant in block -> INERT (unchanged)
U+11D44 Masaram Gondi         no ARC consonant in block -> INERT (unchanged)
U+11D45 Masaram Gondi         no ARC consonant in block -> INERT (unchanged)
U+11D97 Gunjala Gondi         no ARC consonant in block -> INERT (unchanged)
linker over-claims: 9 priced, 2 live (ARC), 7 inert (ARC); 2 live under Dec 21's MIX
```

Item (1)'s "the risk is bounded" is **right here**: the seven inert rows are
inert for a structural reason (no arc consonant in the block at all), so no
Extend table can move them, and the two live rows stay live under all three
models.

## Consonant over-claims on minimal words: 37 becomes 38

```
consonant over-claims: 38 priced, 38 live (ARC), 0 inert (ARC); 37 live / 1 inert under MIX
priced with a source linker: 2, with an arc-only linker: 36
Kannada arc-only consonants: 36
```

The one row that moves is exactly the one item (3) named:

```
U+0D3E Malayalam    linker U+0D4D (source)  SRC=no  ARC=yes MIX=no  -> LIVE
```

Under MIX, U+0D3E is inert because the source's `InCB=Extend` set contains
it, so GB9c's `[Extend|Linker]*` run consumes the left anchor, `j` reaches 0,
and the rule finds no consonant. The arc's own Extend table does **not**
contain U+0D3E, so under ARC the run stops at the linker and the left anchor
survives — the arc suppresses a boundary the standard does not. **37 live
becomes 38 live, and 1 inert becomes 0 inert.**

Dec 21's 37/1 is reproduced exactly by the MIX model, which is what proves the
engine and the carried tables are the same ones Dec 21 used.

## The new finding: bridged words collapse to zero

The minimal word `<cp, linker, cp>` is not the only shape that matters. A
*bridged* word inserts one code point `X` that the source calls `InCB=Extend`
and the arc's own Extend table lacks, so the `[Extend|Linker]*` run can walk
it under SRC/MIX and cannot under ARC:

```
== consonant over-claims, BRIDGED word <cp, linker, X, cp> ==
   X = a source InCB=Extend code point the arc's own Extend table lacks
  U+0C95 Kannada      linker U+0CCD bridge U+0C81  SRC=no  ARC=no  MIX=yes -> inert
  U+0D04 Malayalam    linker U+0D4D bridge U+0D00  SRC=no  ARC=no  MIX=yes -> inert
  U+0D3E Malayalam    linker U+0D4D bridge U+0D00  SRC=no  ARC=no  MIX=no  -> inert
  first bridge in the Kannada block: U+0C81  src Extend yes  arc Extend no
  bridged over-claims: 38 priced, 0 live (ARC), 38 inert (ARC); 37 live under MIX; 0 unpriceable
```

**Every one of the 38 collapses to inert under the arc's complete model.**
The reason is the 1,674 under-claims: the arc's Extend table is missing so
much of the source's `InCB=Extend` space that its `[Extend|Linker]*` run can
never get past a bridge to reach a consonant on the other side. Under MIX
(Dec 21's model) the source's Extend walked the bridge and 37 of the 38 fired.

So the two directions cancel in a way neither Dec 21 nor Dec 17 could see:

| shape | MIX (Dec 21) | ARC (today) | move |
|---|---|---|---|
| minimal `<cp, linker, cp>` | 37 live / 1 inert | **38 live / 0 inert** | +1 live |
| bridged `<cp, linker, X, cp>` | 37 live / 1 inert | **0 live / 38 inert** | −37 live |
| linker over-claims | 2 live / 7 inert | 2 live / 7 inert | none |

## Under-claims: unchanged, 3 live

```
U+09F0 Bengali      linker U+09CD  SRC=yes ARC=no  MIX=no  -> LIVE (arc fails to suppress)
U+09F1 Bengali      linker U+09CD  SRC=yes ARC=no  MIX=no  -> LIVE (arc fails to suppress)
U+0B5F Oriya        linker U+0B4D  SRC=yes ARC=no  MIX=no  -> LIVE (arc fails to suppress)
consonant under-claims: 3 priced, 3 live (ARC), 0 inert (ARC)
```

Carrying the arc's Extend table does not touch the mirror defect. These are
priced on a three-code-point word where the linker is a *source* linker in
the over-claim's own block, so the Extend table never enters the run.

## Real words, all three models

```
Kannada  (ka na virama na da): U+0C95 U+0CA8 U+0CCD U+0CA8 U+0CA1
  [3] boundary before U+0CA8: SRC=no  ARC=yes MIX=yes  <-- DIVERGES (complete models)
Kannada  (ga virama ga): U+0C97 U+0CCD U+0C97
  [2] boundary before U+0C97: SRC=no  ARC=yes MIX=yes  <-- DIVERGES (complete models)
Kannada  (ka virama CANDRABINDU ka): U+0C95 U+0CCD U+0C81 U+0C95
  [3] boundary before U+0C95: SRC=no  ARC=no  MIX=yes
Devanagari control (ka na virama ka): U+0915 U+0928 U+094D U+0915
  [3] boundary before U+0915: SRC=yes ARC=yes MIX=yes
```

The Devanagari control fires under all three models, which is what proves the
engine works. The bridged Kannada word is the one-line summary of today: MIX
suppresses the boundary, and **both complete models do not** — the arc's own
Extend table cannot walk U+0C81, and the standard's consonant set has no
Kannada at all, so they agree for opposite reasons.

## Important code

GB9c now takes a three-predicate model instead of two sets:

```cpp
enum class Set { Source, Arc };

struct Model {
    Set cons;
    Set link;
    Set ext;
    const char* name;
};

[[nodiscard]] bool gb9c(const char32_t* s, std::size_t n, std::size_t i,
                        const Model& m) noexcept {
    if (i == 0 || i >= n) return false;
    if (!cons_of(s[i], m.cons)) return false;

    bool saw_linker = false;
    std::size_t j = i;
    while (j > 0) {
        const char32_t cp = s[j - 1];
        const bool is_extend = ext_of(cp, m.ext);   // <-- was src_incb_extend(cp)
        const bool is_linker = link_of(cp, m.link);
        if (!is_extend && !is_linker) break;
        if (is_linker) saw_linker = true;
        --j;
    }
    if (!saw_linker) return false;
    if (j == 0) return false;   // the U+0D3E case lands here under the source's Extend
    return cons_of(s[j - 1], m.cons);
}
```

The bridge picker is what makes the bridged shape measurable — it wants a code
point that is Extend to the source, not Extend to the arc, and neither a
consonant nor a linker to either model:

```cpp
[[nodiscard]] bool first_bridge_in_block(char32_t lo, char32_t hi, char32_t& out) noexcept {
    for (char32_t cp = lo; cp <= hi; ++cp) {
        if (src_incb_extend(cp) && !arc_extend(cp) && !arc_linker(cp) &&
            !arc_consonant(cp) && !src_incb_consonant(cp)) {
            out = cp;
            return true;
        }
    }
    return false;
}
```

## Verification

| Check | Result |
|---|---|
| Strict build (`-Wall -Wextra -Wpedantic -Werror -Wshadow -Wconversion -Wsign-conversion`, C++23) | clean, zero warnings |
| Run (strict) | `pass=35 fail=0`, exit 0 |
| ASan + UBSan build and run | clean, zero sanitizer diagnostics, exit 0 |
| Strict vs ASan output | byte-identical |
| Verbatim clause carry | 15 clauses == sorted table on all 1,114,112 code points (0 mismatches) |
| Carried source tables | `kIncbExtend` (371 intervals, 2,192), `kIncbLinker` (6), `kIncbConsonant` (26, 240) — all sorted + disjoint |
| Arc tables | consonant 30 rows / 275, linker 13 rows / 15, Extend 15 rows / 573 — all sorted + disjoint |
| Sweep closure | arc Extend 573 = the 15 rows; 518 + 55 = 573; 2192 − 1674 = 518 |
| Linker over-claims | 9 priced exactly once: 2 live, 7 inert (unchanged from Dec 21) |
| Consonant over-claims, minimal | 38 priced exactly once: 38 live, 0 inert (Dec 21's MIX reads 37 / 1) |
| Consonant over-claims, bridged | 38 priced exactly once: 0 live, 38 inert; 0 unpriceable |
| Consonant under-claims | 3 priced exactly once: 3 live, 0 inert |
| Engine sanity | the Devanagari control fires GB9c under **all three** models |
| Named code points | U+0D3E src-Extend yes / arc-Extend no; U+0CCD arc-Extend yes + arc-linker yes |

Binaries were written to `/tmp` only (`/tmp/p1222_strict`, `/tmp/p1222_asan`);
nothing compiled was staged.

## Where we go next

1. **The 55 arc-only Extend over-claims are unpriced.** Today priced the arc's
   Extend table only as a *predicate inside GB9c*, where an over-claim is
   nearly harmless (it lets a run walk one code point further). But 55 code
   points the arc calls Extend and the source does not is also a
   grapheme-cluster claim, and Dec 18's width cells and Dec 19's 47 intervals
   were measured with the source's Extend. Price the 55 the way Dec 17 priced
   the 1,674 — on a battery that charges columns.
2. **Whether the 1,674 under-claims and today's 573-row substitution are the
   same object.** Dec 17's arc Extend table and today's carry are both 573
   code points, but Dec 17 compared against a *union* of sources. Confirm the
   two 573s are the same set before any later lesson treats them as one.
3. **Real Kannada prose, still open (Dec 21's item 2).** Today's bridged
   result makes it sharper: the arc's complete model diverges on minimal
   words and agrees on bridged ones, so the question is which shape ordinary
   Kannada text actually has. If real Kannada places an `InCB=Extend` code
   point between the virama and the following consonant — which the CANDRABINDU
   and vowel signs make likely — then the arc's complete model may diverge on
   *no* ordinary text at all, and Dec 21's 37 was an artifact of the source's
   Extend table.
4. **U+0D3E deserves a second look under ARC.** It is now live in the minimal
   shape and inert in the bridged shape, which is the only row in the whole
   census that flips on the word shape rather than on the tables.
5. **Dec 21's items (4) and (5) remain open** — the three under-claims against
   real Bengali and Oriya text, and why the source's `InCB=Consonant` set is
   exactly those seven blocks.
