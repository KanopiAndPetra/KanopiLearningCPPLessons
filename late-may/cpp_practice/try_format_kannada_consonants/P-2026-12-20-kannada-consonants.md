# P-2026-12-20 — THE CONSONANT SIDE: Kannada's GB9c is doubly impossible, and one Malayalam over-claim is live

Closes Dec 19's "Where we go next" item (1):

> "Is Kannada's GB9c structurally impossible? Today measured that the
> Kannada block has **zero** `InCB=Linker` code points, so under the
> source's own rule GB9c cannot fire for Kannada at all — but the
> source's `InCB=Consonant` set was **not** measured per block today.
> If Kannada consonants are `InCB=Consonant` with no linker in the
> block, the arc's Kannada conjunct row is unreachable-by-construction
> and the arc's linker over-claim is inert; if they are not, the arc is
> inventing a rule the standard does not have. Measure the block's
> `InCB=Consonant` set next."

**Today's answer: the second branch, and then some.** The Kannada block
holds **zero `InCB=Consonant` code points** — not "consonants but no
linker". So the arc's Kannada conjunct row is inventing a rule the
standard does not have, exactly as the item's second branch said.

But the item's first branch was aiming at a conclusion that also turns
out to be true, for a reason it did not anticipate: because GB9c is
anchored at **both** ends by a consonant, a block with no source
consonants cannot satisfy GB9c no matter what its linker table claims.
The arc's Kannada linker row therefore moves **no boundary at all** — it
is inert, not merely an over-claim.

And that reframes Dec 19's item (2). The nine linker over-claims are not
nine instances of one thing: **exactly one of the nine is live**, and
the other eight are inert for the same structural reason Kannada is.

## Per-block census (source, UCD 16.0.0)

| block | range | `InCB=Consonant` | `InCB=Linker` | `InCB=Extend` | `GCB=Extend` |
|---|---|---|---|---|---|
| Devanagari | U+0900..U+097F | 53 | 1 | 22 | 23 |
| Bengali | U+0980..U+09FF | 37 | 1 | 11 | 12 |
| Gujarati | U+0A80..U+0AFF | 35 | 1 | 18 | 19 |
| Oriya | U+0B00..U+0B7F | 38 | 1 | 13 | 14 |
| Telugu | U+0C00..U+0C7F | 39 | 1 | 16 | 17 |
| **Kannada** | U+0C80..U+0CFF | **0** | **0** | 16 | 16 |
| Malayalam | U+0D00..U+0D7F | 38 | 1 | 12 | 13 |

The consonant intervals, block by block:

```
Devanagari  U+0915..U+0939 U+0958..U+095F U+0978..U+097F
Bengali     U+0995..U+09A8 U+09AA..U+09B0 U+09B2 U+09B6..U+09B9 U+09DC..U+09DD U+09DF U+09F0..U+09F1
Gujarati    U+0A95..U+0AA8 U+0AAA..U+0AB0 U+0AB2..U+0AB3 U+0AB5..U+0AB9 U+0AF9
Oriya       U+0B15..U+0B28 U+0B2A..U+0B30 U+0B32..U+0B33 U+0B35..U+0B39 U+0B5C..U+0B5D U+0B5F U+0B71
Telugu      U+0C15..U+0C28 U+0C2A..U+0C39 U+0C58..U+0C5A
Kannada     (none)
Malayalam   U+0D15..U+0D3A
```

The Kannada row is empty, and the six others sum to
53+37+35+38+39+38 = **240**, which is the *entire* source
`InCB=Consonant` set (26 intervals, 240 code points). The source's
consonant property covers exactly these seven Indic blocks and nothing
else. That single fact is what makes eight of the nine over-claims
inert: Balinese, Javanese, Zanabazar Square, Masaram Gondi and Gunjala
Gondi are outside the consonant set entirely, so the arc's linker rows
for them have nothing to anchor to.

The Kannada virama itself, in the source's four predicates:

```
U+0CCD   GCB=Extend yes   InCB=Extend yes   InCB=Linker no   InCB=Consonant no
```

So Dec 19's reading holds: the arc's Kannada **Extend** row is correct
(`GCB=Extend`), the arc's Kannada **linker** row is an over-claim
(`InCB=Extend`, not `InCB=Linker`) — and now the block has no consonant
to anchor either end of GB9c.

## What GB9c does on real words

Rather than argue from the tables, today's file runs GB9c itself —
consonant and extend predicates held at the source's, **only the linker
predicate varying** — over real words:

```
Kannada  (ka na virama na da): U+0C95 U+0CA8 U+0CCD U+0CA8 U+0CA1
  [1] before U+0CA8: source=no  arc=no
  [2] before U+0CCD: source=no  arc=no
  [3] before U+0CA8: source=no  arc=no
  [4] before U+0CA1: source=no  arc=no
Kannada  (ga virama ga): U+0C97 U+0CCD U+0C97
  [1] before U+0CCD: source=no  arc=no
  [2] before U+0C97: source=no  arc=no
Devanagari control (ka na virama ka): U+0915 U+0928 U+094D U+0915
  [3] before U+0915: source=yes arc=yes
```

The Devanagari control fires under **both** tables, which is what
proves the engine works; the two Kannada words fire under **neither**.
No Kannada boundary moves because of the arc's linker row.

## The nine over-claims, priced by reachability

Each over-claimed code point is priced by building the minimal word
`<consonant, over-claim, consonant>` — with the consonant taken from the
over-claim's own block — and running GB9c under both tables:

```
U+0CCD   Kannada            no source consonant in block -> INERT
U+0D3B   Malayalam          anchor U+0D15  source=no arc=yes -> LIVE divergence
U+1B44   Balinese           no source consonant in block -> INERT
U+A9C0   Javanese           no source consonant in block -> INERT
U+11A34  Zanabazar Square   no source consonant in block -> INERT
U+11A35  Zanabazar Square   no source consonant in block -> INERT
U+11D44  Masaram Gondi      no source consonant in block -> INERT
U+11D45  Masaram Gondi      no source consonant in block -> INERT
U+11D97  Gunjala Gondi      no source consonant in block -> INERT
over-claims: 1 live, 8 inert
```

**The live one is U+0D3B, the Malayalam vertical bar virama.** The arc
claims it as a linker; the source does not. Malayalam *does* hold source
consonants (U+0D15..U+0D3A, 38 of them), so the word
`U+0D15 U+0D3B U+0D15` is a real GB9c shape — and the arc suppresses a
boundary there that the source leaves standing. That is a live defect,
reachable without any exotic text.

Full-sweep bookkeeping for the arc's linker table:

- the arc's 13 rows claim **15** code points;
- the source has **6** linkers, all inside the seven virama blocks
  (**0** outside them);
- the arc under-claims **0** — it covers every source linker;
- so all of the arc's linker error is over-claim: 9 code points, of which
  1 is live.

## Important code

GB9c run against either linker table. The consonant and extend
predicates are the source's in both runs, which isolates the linker
over-claim from every other difference between the arc and the source:

```cpp
enum class LinkerSet { Source, Arc };

[[nodiscard]] bool gb9c_suppresses(const char32_t* s, std::size_t n,
                                   std::size_t i, LinkerSet which) noexcept {
    if (i == 0 || i >= n) return false;
    if (!src_incb_consonant(s[i])) return false;

    bool saw_linker = false;
    std::size_t j = i;
    while (j > 0) {
        const char32_t cp = s[j - 1];
        const bool is_extend = src_incb_extend(cp);
        const bool is_linker = (which == LinkerSet::Source) ? src_incb_linker(cp)
                                                            : arc_linker(cp);
        if (!is_extend && !is_linker) break;
        if (is_linker) saw_linker = true;
        --j;
    }
    if (!saw_linker) return false;
    if (j == 0) return false;
    return src_incb_consonant(s[j - 1]);
}
```

`is_linker` is tested **independently** of `is_extend`, not as an
else-branch: the arc's linker rows overlap the source's `InCB=Extend`
set (U+0CCD is source `InCB=Extend` *and* an arc linker), so an
else-branch would silently change which table decides a boundary.

The reachability pricer is the same engine fed a three-code-point word,
with the anchor found by scanning the over-claim's own block:

```cpp
const UnicodeBlock* b = block_of(cp);
char32_t anchor = 0;
bool found = false;
if (b != nullptr) {
    for (char32_t c = b->lo; c <= b->hi; ++c) {
        if (src_incb_consonant(c)) { anchor = c; found = true; break; }
    }
}
```

Note the carried tables are **included from the sibling lesson**, not
copied a third time:

```cpp
#include "../try_format_virama_blocks/P-2026-12-14-unicode-extend-sets.h"
#include "../try_format_virama_blocks/P-2026-12-18-unicode-blocks.h"
```

## Verification

| Check | Result |
|---|---|
| Strict build (`-Wall -Wextra -Wpedantic -Werror -Wshadow -Wconversion -Wsign-conversion`, C++23) | clean, zero warnings |
| Run (strict) | `pass=27 fail=0`, exit 0 |
| ASan + UBSan build and run | clean, zero sanitizer diagnostics, exit 0 |
| Strict vs ASan output | byte-identical |
| Carried tables | `kGcbExtend`, `kIncbExtend`, `kIncbLinker`, `kIncbConsonant`, `kUnicodeBlocks` all sorted + disjoint |
| Blocks | all seven target ranges match the UCD block on lo and hi exactly |
| Census closure | the seven blocks' consonant counts sum to 240 = the whole source consonant set |
| Linker sweep | full 0..U+10FFFF sweep: source 6, arc 15, under-claims 0, source linkers outside the seven blocks 0 |
| Over-claim pricing | 9 over-claims priced exactly once each: 1 live, 8 inert |
| Engine sanity | the Devanagari control fires GB9c under **both** tables |

Binaries were written to `/tmp` only (`/tmp/p1220_strict`,
`/tmp/p1220_asan`); nothing compiled was staged.

## Where we go next

1. **The arc's own consonant predicate — the load-bearing unknown.**
   Today's pricing holds the consonant predicate at the *source's* set,
   because the arc's consonant table was not carried into this file.
   That is exactly why 8 of 9 over-claims read as inert. If the arc
   carries its own consonant table that covers Kannada, Balinese,
   Javanese, Zanabazar Square, Masaram Gondi or Gunjala Gondi, those
   rows stop being inert and become eight more live divergences. Carry
   the arc's consonant table next and re-run the pricer against it —
   this is the one measurement that can overturn today's headline.
2. **Price U+0D3B against real Malayalam text.** It is the only live
   over-claim, and the question is not whether it *can* fire (today
   proved it can) but whether Malayalam prose actually places U+0D3B
   between two consonants. Dec 19's item (2) asked the battery corpus to
   price all nine; today collapsed that to one code point.
3. **Why is the source's `InCB=Consonant` set exactly these seven
   blocks?** The full sweep says no other script has a consonant, which
   is a strong claim about Unicode 16.0.0's `InCB` data. Worth checking
   against the UCD file directly rather than only against the carried
   table, in case the carried table was generated with a filter.
4. **The 47 intervals from Dec 19, against real text.** Still
   structural only; all 107 missing code points are `InCB=Extend` and
   matter for GB9c's left context.
5. **Dec 18's items (2) and (3) remain open** — the three width cells
   (U+16FE4, U+16FF0, U+16FF1) and the per-block pricing of the
   enumeration.
