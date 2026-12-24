# P-2026-12-24 — THE EIGHTH CODE POINT: Dec 14's "exactly one" was a filtered claim, and the header comment dropped the filter

**Lesson file:** `P-2026-12-24-the-eighth.cpp`
**Directory:** `late-may/cpp_practice/try_format_the_eighth/`
**Standard:** C++23 (`-std=c++23`, Apple clang 21.0.0)
**Flags:** `-Wall -Wextra -Wpedantic -Werror -Wshadow -Wconversion -Wsign-conversion` — zero warnings
**Carried forward:** `try_format_virama_blocks/P-2026-12-14-unicode-extend-sets.h` (the UCD 16.0.0 sets; all six carried copies measured byte-identical today); Dec 14's four assertions (`conjunct-zwnj.cpp:404-412`); Dec 23's raw symmetric-difference reading (`two-573s.cpp`)

## Topic

Dec 23 measured the two Extend tables' symmetric difference at **8 code
points, non-nested**, and called the generated header's comment wrong:

> "The two sets differ, and the difference is exactly one code point: U+200C."

But Dec 14's own program asserted that same "exactly one" and **passed**.
Two lessons, two numbers, no error in either. Today prices the gap.

**Today's answer: the comment is not wrong about its computation — it is
under-specified. The "one code point" is a FILTERED difference, and the
sentence that carries it dropped the filter.**

## The filter, found at the source

`P-2026-12-14-generate-sets.py:110`:

```python
d = gcb_extend - incb_extend - incb_linker
```

The generator's assertion (`:33`, `:129`) is `EXPECT_D = [0x200C]`, and its
own stdout (`:117`) names the filter correctly:

```
D (GCB=Extend minus InCB=Extend u InCB=Linker): 1
```

The emitted comment (`:173`, landing at header line 28) is where it is lost:

```
//   -- InCB=Extend, NOT the Grapheme_Cluster_Break property that is
//   also called "Extend".  The two sets differ, and the difference
//   is exactly one code point: U+200C.
```

Three artifacts, three different statements:

| Artifact | Line | Filtered? | Correct? |
|---|---|---|---|
| Generator computation `d = …` | `:110` | yes | yes |
| Generator stdout | `:117` | yes (named) | yes |
| Generator emitted comment | `:173` | no (dropped) | under-specified |
| Carried header comment | `:28` | no (dropped) | under-specified |
| Dec 14's C++ sweep | `conjunct-zwnj.cpp:385` | yes | yes |

Dec 14's C++ was doing the same thing the generator does:

```cpp
if (!is_incb_extend(cp) && !is_incb_linker(cp))
    only_in_gcb.push_back(cp);
```

Dec 14 also asserted the *other* direction — `is_incb_extend(kZwj)` and
`!is_gcb_extend(kZwj)`, "the one code point the other way round" — so the
program knew about U+200D. The header comment does not mention it at all.

## Both readings, priced in one sweep

```
swept 1114112 code points
GCB=Extend 2198  InCB=Extend 2192  both 2191

GCB=Extend but NOT InCB=Extend : 7
    U+094D  (InCB=Linker)
    U+09CD  (InCB=Linker)
    U+0ACD  (InCB=Linker)
    U+0B4D  (InCB=Linker)
    U+0C4D  (InCB=Linker)
    U+0D4D  (InCB=Linker)
    U+200C  (not a linker)
InCB=Extend but NOT GCB=Extend : 1
    U+200D
symmetric difference           : 8

d = GCB=Extend \ InCB=Extend \ InCB=Linker : 1
    U+200C
```

`7 − 6 = 1`. The entire distance between Dec 14's "exactly one" and Dec 23's
"8" is the six linkers, and the filter is the only thing separating them:

```
of the 7 raw GCB-only code points, InCB=Linker : 6
and none of those is in the filtered set        : 6
```

Two structural facts make the filter work, and both were measured rather
than assumed: **all six linkers are `GCB=Extend`** and **no linker is
`InCB=Extend`** — the two InCB values are mutually exclusive by
construction, so a linker is *always* in `GCB=Extend \ InCB=Extend`.

A number the arc had not quoted: the intersection is **2,191**, and the
sizes reconcile through it — `2198 − 2191 = 7`, `2192 − 2191 = 1`, and
`2198 − 2192 = 6 = 7 − 1`.

## Important code

The sweep is one pass over the whole code space, asking all three questions
at once so the raw and filtered readings cannot drift apart:

```cpp
if (g && i) ++s.both;
if (g && !i) s.g_only.push_back(cp);          // Dec 23's raw reading
if (i && !g) s.i_only.push_back(cp);
if (g && !i && !l) s.d.push_back(cp);         // Dec 14's filtered reading
```

Membership is a `constexpr` binary search over the carried range tables —
sorted + disjoint is asserted before any lookup, so the search is sound:

```cpp
template <std::size_t N>
[[nodiscard]] constexpr bool in_table(const CodePointRange (&t)[N],
                                      char32_t cp) noexcept {
    std::size_t lo = 0;
    std::size_t hi = N;
    while (lo < hi) {
        const std::size_t mid = lo + (hi - lo) / 2;
        if (cp < t[mid].lo)      hi = mid;
        else if (cp > t[mid].hi) lo = mid + 1;
        else                     return true;
    }
    return false;
}
```

The artifacts are read off disk, not quoted from memory — the program finds
the sentence in the header and in the generator, and finds the filter in the
generator's own computation, so a future edit to either file is visible:

```cpp
const Found in_header = find_fragment(header, "is exactly one code point");
const Found gen_filter =
    find_fragment(generator, "gcb_extend - incb_extend - incb_linker");
```

## The corrected comment (proposed, not applied)

```
//   -- InCB=Extend, NOT the Grapheme_Cluster_Break property that is
//   also called "Extend".  The two sets are NOT nested, and their
//   symmetric difference is 8 code points:
//     GCB=Extend \ InCB=Extend = 7 -- the six InCB=Linker code
//       points (U+094D U+09CD U+0ACD U+0B4D U+0C4D U+0D4D) plus
//       U+200C ZERO WIDTH NON-JOINER;
//     InCB=Extend \ GCB=Extend = 1 -- U+200D ZERO WIDTH JOINER,
//       whose Grapheme_Cluster_Break is ZWJ, not Extend.
//   Excluding InCB=Linker, the difference is exactly one code
//   point: U+200C.
```

Every number in it is asserted against the sweep in Section 5 — 8, 7, 1, the
six named linkers, and the filtered residue U+200C. The program prints this
text, so the proposal is reproducible from the same tables that produced the
measurement.

## Decision on Dec 23's item (1): do NOT regenerate

Dec 23 asked whether to fix the generator or record the correction. Today
decides: **record it here, leave the generated header alone.**

Reasons, all measured today:

1. The header is carried in **six** directories and all six copies are
   byte-identical (the program read all six and compared). Any fix must move
   all six in one commit or the arc's "byte-identical" claims break.
2. The generator is carried in **five** directories; the comment string is
   emitted at `:173` of each.
3. Regeneration fetches the UCD over the network and rewrites the tables, so
   it is not a comment-only diff — it re-derives data three later lessons
   carried as source.
4. The tables themselves are sound: sorted, disjoint, and equal to the
   counts the generator asserts (2,198 / 2,192 / 6). Only the prose is
   under-specified.

So the correction lives here, with the drop-in text above. Applying it is a
one-commit job for a lesson that wants it: patch `:173` in all five
generators, re-emit all six headers, and re-run this program — which will
then fail `expect(in_header.present, …)` and pass a new check that the
sentence is gone.

## Verification

| Check | Result |
|---|---|
| Strict build (`-Wall -Wextra -Wpedantic -Werror -Wshadow -Wconversion -Wsign-conversion`, C++23) | clean, zero warnings |
| Run (strict) | `pass=37 fail=0`, exit 0 |
| ASan + UBSan build and run | clean, zero sanitizer diagnostics, exit 0 |
| Strict vs ASan output | byte-identical |
| Carried tables | `kGcbExtend` 376 rows / 2,198; `kIncbExtend` 371 rows / 2,192; `kIncbLinker` 6; `kIncbConsonant` 26 rows / 240 — all sorted + disjoint |
| Sweep | 1,114,112 code points, both readings asked in one pass |
| Raw reading (Dec 23) | G\I = 7, I\G = 1, symmetric difference 8, not nested |
| Filtered reading (Dec 14) | 1 — U+200C, Dec 14's four assertions replayed and passing |
| The gap | 7 − 6 linkers = 1; all 6 linkers in G\I, none in the filtered set |
| Linker structure | all 6 are `GCB=Extend`; none is `InCB=Extend` |
| Intersection | 2,191; 2198 − 2191 = 7, 2192 − 2191 = 1, 2198 − 2192 = 6 = 7 − 1 |
| Artifacts on disk | header sentence at `:28`; generator sentence at `:173`; filter at `:110`; stdout names it at `:117` |
| Header copies | 6 read, 6 byte-identical |
| Proposal | every asserted number checked against the sweep |

Binaries were written to `/tmp` only (`/tmp/p1224_strict`, `/tmp/p1224_asan`);
nothing compiled was staged.

## Where we go next

1. **The comment fix is now a one-commit job, not an open question.** The
   replacement text is above and machine-checked. Whoever applies it must
   patch all five generators and re-emit all six headers in a single commit,
   then re-run this program — it is written to notice.
2. **The arc has never quoted the intersection (2,191).** Dec 17, Dec 22 and
   Dec 23 all priced *both / arc-only / source-only* triples against the
   arc's 573-row table, never `GCB=Extend ∩ InCB=Extend` on its own. It is
   the largest number in this family and it is unexamined.
3. **Dec 23's item (2) is still open** — whether the arc's own *linker* table
   also contains the six standard linkers. Today confirms the two tables'
   linker structure from the UCD side only; the arc's hand-written linker
   rows were priced on Dec 20/21 and not re-measured.
4. **Dec 23's items (3), (4) and (5) remain open** — real Kannada prose, the
   U+0D3E shape flip, and the three Bengali/Oriya under-claims against real
   text.
5. **Dec 22's item (1) remains open** — the 55 arc-only Extend over-claims
   are still unpriced as *grapheme-cluster* claims. Today adds nothing to it
   except the intersection number in item (2) above.
