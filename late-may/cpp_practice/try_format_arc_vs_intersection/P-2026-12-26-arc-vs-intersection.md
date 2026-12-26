# P-2026-12-26 — THE ARC'S 573 AGAINST THE INTERSECTION: priced row-wise in both directions

**Lesson file:** `P-2026-12-26-arc-vs-intersection.cpp`
**Directory:** `late-may/cpp_practice/try_format_arc_vs_intersection/`
**Standard:** C++23 (`-std=c++23`, Apple clang 21.0.0)
**Flags:** `-Wall -Wextra -Wpedantic -Werror -Wshadow -Wconversion -Wsign-conversion` — zero warnings
**Carried forward:** `try_format_virama_blocks/P-2026-12-14-unicode-extend-sets.h` (the same copy Dec 24 and Dec 25 read: `kGcbExtend` 376 rows / 2,198, `kIncbExtend` 371 rows / 2,192, `kIncbLinker` 6)
**Copied, not included:** `try_format_arc_extend/P-2026-12-22-arc-extend.cpp`'s `kArcExtendRows` — 15 rows, 573 code points. It is copied verbatim because the Dec 22 program owns its own `main()`; the copy is asserted at 15 rows / 573 code points / sorted + disjoint, so a future edit to the Dec 22 table will not silently change today's numbers.

## Topic

Dec 25 closed with "Where we go next" item (2):

> "Is it also row-wise a subset of the arc's own 573-row table? That has never been priced, and today's row-classification machinery is the tool for it."

The question as written cannot answer yes, and the reason is a wording slip worth naming rather than working around: **the arc's table is 573 code points in 15 rows**, not 573 rows. 2,191 code points cannot be a subset of 573. So today prices the relation row-wise in **both** directions — the arc's 15 rows against the intersection, and the intersection's 370 rows against the arc table — which is what the machinery can actually answer.

## Building it

The intersection is **rebuilt**, not carried, so the two lessons cannot drift. The same two-pointer walk over `kGcbExtend` and `kIncbExtend`, canonicalised by merging touching fragments, must reproduce Dec 25's table before any arc row is priced against it:

```
raw rows 370  merged rows 370  merge events 0  code points 2191
```

All four facts are asserted (`inter.size() == 370`, `count == 2191`, `merge_events == 0`, sorted + disjoint). The rebuild is identical to Dec 25's.

Then every arc row is priced point-wise against the built table — width, how many of its code points survive, and whether the row is *exactly* an intersection row:

```cpp
const std::size_t width = static_cast<std::size_t>(row.hi - row.lo + 1u);
std::size_t inside = 0;
for (char32_t cp = row.lo; cp <= row.hi; ++cp) {
    if (in_vec(inter, cp)) ++inside;
}
const Cls cls = classify(inside, width);          // whole / partial / disjoint
const bool exact = has_whole_row_vec(inter, row);  // is it literally an intersection row?
```

The reverse direction runs the same classification over the intersection's 370 rows against `kArcExtendRows`, and a sweep of all 1,114,112 code points checks that the point-wise reading (`g && i`, and `arc && intersection`) agrees with the row-wise one.

## The arc's 15 rows against the intersection

```
  U+0300..U+036F  width  112  inside  112  whole     exact intersection row: yes
  U+094D..U+094D  width    1  inside    0  disjoint  exact intersection row: no
  U+09CD..U+09CD  width    1  inside    0  disjoint  exact intersection row: no
  U+0ACD..U+0ACD  width    1  inside    0  disjoint  exact intersection row: no
  U+0B4D..U+0B4D  width    1  inside    0  disjoint  exact intersection row: no
  U+0C4D..U+0C4D  width    1  inside    0  disjoint  exact intersection row: no
  U+0CCD..U+0CCD  width    1  inside    1  whole     exact intersection row: no
  U+0D4D..U+0D4D  width    1  inside    0  disjoint  exact intersection row: no
  U+1AB0..U+1AFF  width   80  inside   31  partial   exact intersection row: no
  U+1DC0..U+1DFF  width   64  inside   64  whole     exact intersection row: yes
  U+20D0..U+20F0  width   33  inside   33  whole     exact intersection row: yes
  U+FE00..U+FE0F  width   16  inside   16  whole     exact intersection row: yes
  U+FE20..U+FE2F  width   16  inside   16  whole     exact intersection row: yes
  U+1F3FB..U+1F3FF  width    5  inside    5  whole     exact intersection row: yes
  U+E0100..U+E01EF  width  240  inside  240  whole     exact intersection row: yes
arc rows: whole 8  partial 1  disjoint 6  (of 15)
arc code points: inside 518  outside 55  (of 573)
arc rows that ARE intersection rows: 7
```

**Answer to item (2): no, and it cannot be.** But the priced relation is more interesting than the no:

- **The arc table is *almost* row-wise a subset of the intersection**: 8 of 15 rows survive whole, 1 is cut, 6 do not survive at all.
- **7 of the arc's 15 rows are literally intersection rows.** The eighth whole row — Kannada `U+0CCD` — survives but is *not* its own row: it is the last code point of intersection row `U+0CCA..U+0CCD`.
- **The one cut row is `U+1AB0..U+1AFF`**: the arc claims 80 code points, the intersection keeps 31 (`U+1AB0..U+1ACE`).
- **The 6 disjoint rows are the six viramas** that are `InCB=Linker` — `094D 09CD 0ACD 0B4D 0C4D 0D4D`. They are `GCB=Extend` but not `InCB=Extend`, so the intersection drops them entire.

## The intersection's rows against the arc table

```
  U+0300..U+036F  width  112  in arc  112  whole     exact arc row: yes
  U+0CCA..U+0CCD  width    4  in arc    1  partial   exact arc row: no
  U+1AB0..U+1ACE  width   31  in arc   31  whole     exact arc row: no
  U+1DC0..U+1DFF  width   64  in arc   64  whole     exact arc row: yes
  U+20D0..U+20F0  width   33  in arc   33  whole     exact arc row: yes
  U+FE00..U+FE0F  width   16  in arc   16  whole     exact arc row: yes
  U+FE20..U+FE2F  width   16  in arc   16  whole     exact arc row: yes
  U+1F3FB..U+1F3FF  width    5  in arc    5  whole     exact arc row: yes
  U+E0100..U+E01EF  width  240  in arc  240  whole     exact arc row: yes
intersection rows: whole 8  partial 1  disjoint 361  (of 370)
intersection rows that ARE arc rows: 7
intersection code points inside the arc table: 518
```

Only **9 of the intersection's 370 rows touch the arc table at all** — 8 whole, 1 partial (`U+0CCA..U+0CCD`, which holds Kannada `U+0CCD` and nothing else from the arc). The arc's Extend table is a 15-row slice covering 518 of the intersection's 2,191 code points.

Note the symmetry, asserted rather than assumed: `inter_in_arc == arc_inside == 518`, from two different traversals.

## The 55 over-claims, finally priced

Dec 22 recorded a 518/55 over-claim split for the arc's table and Dec 25's item (5) said the 55 were "still unpriced as grapheme-cluster claims." Today prices them, using the sweep to sort every arc code point that the intersection rejects by which source table, if any, claims it:

```
arc outside, priced by source: GCB-only 6  InCB-only 0  neither 49
```

**The 55 are two objects, not one:**

- **6 are real `GCB=Extend` claims** — the six viramas above, `InCB=Linker` and therefore outside `InCB=Extend`.
- **49 are in neither source table**, and they are not scattered: they are exactly the tail `U+1ACF..U+1AFF` of the arc's combining-ext-A row (`80 − 31 = 49`), the part of `U+1AB0..U+1AFF` that the intersection's `U+1AB0..U+1ACE` does not cover.

That is the whole of Dec 22's item (1) priced: 6 + 49 = 55, and the program asserts every outside arc code point is counted exactly once.

## Verification

| Check | Result |
|---|---|
| Strict build (`-Wall -Wextra -Wpedantic -Werror -Wshadow -Wconversion -Wsign-conversion`, C++23) | clean, zero warnings |
| Run (strict) | `pass=23 fail=0`, exit 0 |
| ASan + UBSan build and run | clean, zero sanitizer diagnostics, exit 0 |
| Strict vs ASan output | byte-identical |
| Carried tables | `kGcbExtend` 376 rows / 2,198; `kIncbExtend` 371 rows / 2,192; `kIncbLinker` 6 — all sorted + disjoint |
| Arc table (copied from Dec 22) | 15 rows / 573 code points, sorted + disjoint |
| Intersection rebuilt | 370 rows / 2,191; 0 merge events; sorted + disjoint — identical to Dec 25 |
| Arc rows vs intersection | 8 whole, 1 partial, 6 disjoint (of 15); 7 are exactly intersection rows |
| Intersection rows vs arc | 8 whole, 1 partial, 361 disjoint (of 370); 7 are exactly arc rows |
| Code points | arc inside 518, outside 55 (of 573); `inter_in_arc == arc_inside == 518` |
| Sweep | 1,114,112 code points; `table_mismatch = 0`; arc-inside agrees with the row-wise count |
| 55 outside, priced | GCB-only 6, InCB-only 0, neither 49; 6 + 49 = 55 |

Binaries were written to `/tmp` only (`/tmp/p1226_strict`, `/tmp/p1226_asan`, plus their captured output); nothing compiled was staged.

## Where we go next

1. **Dec 24's item (1) is still an unapplied one-commit job.** Nothing in today's program touches the header's under-specified sentence, so Dec 25's tripwire assertion is untouched and still armed.
2. **New: the 49 "neither" over-claims are one contiguous tail, `U+1ACF..U+1AFF`.** The arc's row starts at `U+1AB0` and the intersection's row stops at `U+1ACE`. Is there a property boundary at `U+1ACF` in UCD 16.0.0, or is the arc's row simply wider than the source? Never priced.
3. **New: Kannada `U+0CCD` is the arc's only surviving virama, and it is a tail code point** of intersection row `U+0CCA..U+0CCD` (width 4) — the same shape Dec 25 found for Telugu `U+0C4D` inside `U+0C4A..U+0C4D`. Anything that reasons about "a linker's row" as a width-1 object is reasoning about five sixths of the linker set here too.
4. **New: the arc's Extend table touches only 9 of the intersection's 370 rows.** The other 361 rows — 1,673 code points — are invisible to the arc's model. Whether the arc's consonant and linker tables reach any of them is unpriced.
5. **Still open from Dec 24:** item (3) — whether the arc's own *linker* table contains the six standard linkers; items (4) and (5) — real Kannada prose, the `U+0D3E` shape flip, the three Bengali/Oriya under-claims against real text.
