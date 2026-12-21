# P-2026-12-21 — THE ARC'S OWN CONSONANTS: Kannada's row is live after all, and 7 of the 9 linker over-claims stay inert

Closes Dec 20's "Where we go next" item (1), the one the notes called
load-bearing:

> "Today's pricing holds the consonant predicate at the *source's* set,
> because the arc's consonant table was not carried into this file.
> That is exactly why 8 of 9 over-claims read as inert. If the arc
> carries its own consonant table that covers Kannada, Balinese,
> Javanese, Zanabazar Square, Masaram Gondi or Gunjala Gondi, those
> rows stop being inert and become eight more live divergences. Carry
> the arc's consonant table next and re-run the pricer against it —
> this is the one measurement that can overturn today's headline."

**Today's answer: overturned, but only halfway.** The arc *does* carry
Kannada consonants — 36 of them, which no Unicode release lists — so
under the arc's own tables the Kannada virama row U+0CCD is a **live**
divergence, not inert. Dec 20's "inert" was an artifact of holding the
consonant predicate at the source's. But the arc's consonant table stops
at Malayalam: Balinese, Javanese, Zanabazar Square, Masaram Gondi and
Gunjala Gondi hold no arc consonant either, so **7 of the 9 linker
over-claims stay inert**. 1 live becomes 2 live, not 9.

And the consonant table has its own price, which Dec 20 could not see at
all: **38 arc-only code points (36 Kannada, 2 Malayalam), 37 of them
live**, plus **3 source consonants the arc lacks, all three live in the
opposite direction**.

## The two tables, carried

Both arc tables come row for row from
`try_format_extend_table/P-2026-11-24-extend-table.cpp` — `kIndicConsonant`
(30 rows) and `kIndicLinker` (13 rows, identical to the table Dec 20
carried). The source predicates still come from the carried UCD 16.0.0
header, included rather than copied:

```cpp
#include "../try_format_virama_blocks/P-2026-12-14-unicode-extend-sets.h"
#include "../try_format_virama_blocks/P-2026-12-18-unicode-blocks.h"
```

| table | shape | code points |
|---|---|---|
| source `InCB=Consonant` | 26 intervals | 240 |
| source `InCB=Linker` | 6 intervals | 6 |
| arc consonant rows | 30 rows | 275 |
| arc linker rows | 13 rows | 15 |

## Per-block consonant census (source vs arc)

| block | range | src | arc | arc-only | src-only |
|---|---|---|---|---|---|
| Devanagari | U+0900..U+097F | 53 | 53 | 0 | 0 |
| Bengali | U+0980..U+09FF | 37 | 35 | 0 | 2 |
| Gujarati | U+0A80..U+0AFF | 35 | 35 | 0 | 0 |
| Oriya | U+0B00..U+0B7F | 38 | 37 | 0 | 1 |
| Telugu | U+0C00..U+0C7F | 39 | 39 | 0 | 0 |
| **Kannada** | U+0C80..U+0CFF | **0** | **36** | **36** | 0 |
| Malayalam | U+0D00..U+0D7F | 38 | 40 | 2 | 0 |

The arc's Kannada rows, against the source's empty set:

```
arc consonant    U+0C95..U+0CA8 U+0CAA..U+0CB3 U+0CB5..U+0CB9 U+0CDE
arc-only         U+0C95..U+0CA8 U+0CAA..U+0CB3 U+0CB5..U+0CB9 U+0CDE
source cons      (none)
```

Full sweep over 0..U+10FFFF: source 240, arc 275, **arc-only (over) 38,
source-only (under) 3**, and **0** arc consonant code points outside the
seven Indic blocks. The three the arc lacks are U+09F0 and U+09F1
(Bengali) and U+0B5F (Oriya).

Nov 23's prose said "35 of them Kannada (U+0C95..U+0CB9)". Today measures
**36** Kannada arc-only code points: the fourth Kannada row, U+0CDE
(KANNADA LENGTH MARK), is arc-only too. 35 + 1 = 36, and 36 + 2 Malayalam
= 38, which is Nov 23's own total — so the total was right and the
per-block split was off by one.

## The nine linker over-claims, re-priced under the arc's consonants

Each over-claimed linker is priced on `<anchor, linker, anchor>` with the
anchor drawn from **the arc's** consonant table in the linker's own
block, and both models run their own pair of tables:

```
U+0CCD Kannada                arc anchor U+0C95 source=no  arc=yes -> LIVE divergence
U+0D3B Malayalam              arc anchor U+0D04 source=no  arc=yes -> LIVE divergence
U+1B44 Balinese               no ARC consonant in block -> INERT (unchanged)
U+A9C0 Javanese               no ARC consonant in block -> INERT (unchanged)
U+11A34 Zanabazar Square      no ARC consonant in block -> INERT (unchanged)
U+11A35 Zanabazar Square      no ARC consonant in block -> INERT (unchanged)
U+11D44 Masaram Gondi         no ARC consonant in block -> INERT (unchanged)
U+11D45 Masaram Gondi         no ARC consonant in block -> INERT (unchanged)
U+11D97 Gunjala Gondi         no ARC consonant in block -> INERT (unchanged)
linker over-claims: 2 live, 7 inert
```

Dec 20's headline was 1 live / 8 inert. The Kannada row moves from inert
to live; the Malayalam row U+0D3B was already live and stays live.

## The consonant side, priced both ways

A consonant over-claim can only move a boundary if a linker sits between
two of it, so each is priced on `<cp, linker, cp>` with the linker drawn
from the over-claim's own block (a source linker if the block has one,
otherwise the arc's own):

```
U+0C95 Kannada    linker U+0CCD (arc-only) source=no arc=yes -> LIVE divergence
  ... 36 Kannada rows, all identical in shape ...
U+0D04 Malayalam  linker U+0D4D (source)   source=no arc=yes -> LIVE divergence
U+0D3E Malayalam  linker U+0D4D (source)   source=no arc=no  -> inert
                  [code point is source InCB=Extend: yes]
consonant over-claims: 37 live, 1 inert, 0 unpriceable
priced with a source linker: 2, with an arc-only linker: 36
```

**The one inert over-claim is U+0D3E, and the reason is structural, not
tabular.** The source's `InCB=Extend` set contains U+0D3E, so GB9c's
`[Extend|Linker]*` run consumes it as a left-context element, `j` reaches
0, and the rule finds no consonant to anchor the left end — the word
`U+0D3E U+0D4D U+0D3E` cannot satisfy GB9c under *either* model. An arc
"consonant" that the source's Extend set also contains can never anchor
GB9c's left end.

The mirror defect — source consonants the arc lacks — prices live in the
opposite direction, i.e. the arc **fails to suppress** a boundary the
standard suppresses:

```
U+09F0 Bengali   linker U+09CD source=yes arc=no -> LIVE (arc fails to suppress)
U+09F1 Bengali   linker U+09CD source=yes arc=no -> LIVE (arc fails to suppress)
U+0B5F Oriya     linker U+0B4D source=yes arc=no -> LIVE (arc fails to suppress)
consonant under-claims: 3 live, 0 inert, 0 unpriceable
```

## Real words, both complete models

```
Kannada  (ka na virama na da): U+0C95 U+0CA8 U+0CCD U+0CA8 U+0CA1
  [3] boundary before U+0CA8: source=no  arc=yes <-- DIVERGES
Kannada  (ga virama ga): U+0C97 U+0CCD U+0C97
  [2] boundary before U+0C97: source=no  arc=yes <-- DIVERGES
Devanagari control (ka na virama ka): U+0915 U+0928 U+094D U+0915
  [3] boundary before U+0915: source=yes arc=yes
```

The Devanagari control fires under both models, which is what proves the
engine works; the two Kannada words diverge under the arc's own tables.

## Important code

GB9c is now parameterised on *both* tables, so a model is a pair:

```cpp
enum class ConsSet { Source, Arc };
enum class LinkSet { Source, Arc };

[[nodiscard]] bool gb9c(const char32_t* s, std::size_t n, std::size_t i,
                        ConsSet cons, LinkSet link) noexcept {
    if (i == 0 || i >= n) return false;
    if (!cons_of(s[i], cons)) return false;

    bool saw_linker = false;
    std::size_t j = i;
    while (j > 0) {
        const char32_t cp = s[j - 1];
        const bool is_extend = src_incb_extend(cp);
        const bool is_linker = link_of(cp, link);
        if (!is_extend && !is_linker) break;
        if (is_linker) saw_linker = true;
        --j;
    }
    if (!saw_linker) return false;
    if (j == 0) return false;          // <-- the U+0D3E case lands here
    return cons_of(s[j - 1], cons);
}
```

The `InCB=Extend` predicate is the **source's** in every run. That is the
one thing still not carried from the arc, and it is the seam today's
measurement is open at: the 36 Kannada over-claims are priced with an
arc-only linker (U+0CCD) whose Extend membership is decided by the
source's table.

The pricer picks the linker from the over-claim's own block, preferring a
source linker so the consonant over-claim is not confounded with a linker
over-claim:

```cpp
if (first_link_in_block(b->lo, b->hi, LinkSet::Source, linker)) {
    have = true; src_linker = true;
} else if (first_link_in_block(b->lo, b->hi, LinkSet::Arc, linker)) {
    have = true;
}
```

## Verification

| Check | Result |
|---|---|
| Strict build (`-Wall -Wextra -Wpedantic -Werror -Wshadow -Wconversion -Wsign-conversion`, C++23) | clean, zero warnings |
| Run (strict) | `pass=28 fail=0`, exit 0 |
| ASan + UBSan build and run | clean, zero sanitizer diagnostics, exit 0 |
| Strict vs ASan output | byte-identical |
| Carried source tables | `kGcbExtend`, `kIncbExtend`, `kIncbLinker`, `kIncbConsonant` all sorted + disjoint |
| Arc tables | the 30 consonant rows and the 13 linker rows both sorted + disjoint |
| Sweep closure | source 240 = carried table size; arc 275 = the 30 rows; 240 − 3 + 38 = 275 |
| Containment | 0 arc consonant code points outside the seven Indic blocks |
| Linker over-claims | 9 priced exactly once: 2 live, 7 inert |
| Consonant over-claims | 38 priced exactly once: 37 live, 1 inert (U+0D3E), 0 unpriceable |
| Consonant under-claims | 3 priced exactly once: 3 live, 0 inert |
| Engine sanity | the Devanagari control fires GB9c under **both** models |

Binaries were written to `/tmp` only (`/tmp/p1221_strict`,
`/tmp/p1221_asan`); nothing compiled was staged.

## Where we go next

1. **The arc's own `InCB=Extend` table is the last uncarried predicate.**
   Every run today holds Extend at the source's. For the 36 Kannada
   over-claims the linker is the arc-only U+0CCD, so the arc's Extend
   table decides whether the `[Extend|Linker]*` run can reach it at all.
   Dec 20 measured that the arc's Kannada Extend row is correct
   (`GCB=Extend`), so the risk is bounded — but it is unmeasured, and it
   is the only predicate left that could move today's 37.
2. **Kannada prose, not minimal words.** Today's divergence is priced on
   three-code-point words. The question Dec 20 asked for Malayalam now
   applies to Kannada: does real Kannada text place U+0CCD between two
   consonants? If it does, the arc ships a cluster-boundary defect on
   ordinary text, not an exotic one.
3. **U+0D3E is the interesting inert case.** It is inert only because the
   *source's* Extend set contains it. If the arc's own Extend table does
   not contain U+0D3E, the arc's complete model makes it live — the one
   code point where carrying the arc's Extend table changes the verdict.
4. **The three under-claims against real Bengali and Oriya text.** They
   are the mirror defect: the arc fails to join a conjunct the standard
   joins. U+09F0/U+09F1 with U+09CD, U+0B5F with U+0B4D.
5. **Dec 20's items (3), (4) and (5) remain open** — why the source's
   `InCB=Consonant` set is exactly these seven blocks, the 47 intervals
   from Dec 19 against real text, and Dec 18's three width cells
   (U+16FE4, U+16FF0, U+16FF1).
