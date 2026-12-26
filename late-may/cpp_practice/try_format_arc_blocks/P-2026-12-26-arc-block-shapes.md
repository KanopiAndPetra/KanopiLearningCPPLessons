# P-2026-12-26 — THE ARC'S EXTEND ROWS ARE BLOCK-SHAPED: the 49-code-point tail priced

**Lesson file:** `P-2026-12-26-arc-block-shapes.cpp`
**Directory:** `late-may/cpp_practice/try_format_arc_blocks/`
**Standard:** C++23 (`-std=c++23`, Apple clang 21.0.0)
**Flags:** `-Wall -Wextra -Wpedantic -Werror -Wshadow -Wconversion -Wsign-conversion` — zero warnings
**Carried forward:** `try_format_virama_blocks/P-2026-12-14-unicode-extend-sets.h` (same copy Dec 24–26 read: `kGcbExtend` 376 rows / 2,198; `kIncbExtend` 371 rows / 2,192; `kIncbLinker` 6; plus `kIncbConsonant`, which earlier lessons did not assert) and `try_format_virama_blocks/P-2026-12-18-unicode-blocks.h` (the UCD 16.0.0 block table — 338 blocks / 299,056 code points — carried since Dec 18 but never pointed at the arc's Extend rows).
**Copied, not included:** `try_format_arc_extend/P-2026-12-22-arc-extend.cpp`'s `kArcExtendRows` — 15 rows, 573 code points — asserted at 15 / 573 / sorted + disjoint, so a later edit to Dec 22 cannot silently move today's numbers.

## Topic

Dec 26's earlier run closed with "Where we go next" item (2):

> "The 49 'neither' over-claims are one contiguous tail, `U+1ACF..U+1AFF`. The arc's row starts at `U+1AB0` and the intersection's row stops at `U+1ACE`. Is there a property boundary at `U+1ACF` in UCD 16.0.0, or is the arc's row simply wider than the source? Never priced."

The answer needs a table the arc has carried since Dec 18 and never used this way: **the block table**. The arc's row is not wider than the source in some ad-hoc way — it is *exactly a block*.

## The answer to item (2)

```
arc row        U+1AB0..U+1AFF
GCB=Extend row U+1AB0..U+1ACE
InCB=Extend row U+1AB0..U+1ACE
intersection   U+1AB0..U+1ACE
tail U+1ACF..U+1AFF  width 49
containing block U+1AB0..U+1AFF  "Combining Diacritical Marks Extended"
carried rows starting at U+1ACF: 0
tail code points claimed by any carried table: 0
```

- **There is no property boundary at `U+1ACF`.** No row of `kGcbExtend`, `kIncbExtend`, `kIncbLinker` or `kIncbConsonant` *starts* at `U+1ACF`. The only boundary anywhere near is the **end** of the source row at `U+1ACE`.
- **The arc's row is the whole block.** `Combining Diacritical Marks Extended` is `U+1AB0..U+1AFF` in UCD 16.0.0 — the same 80 code points the arc claims. The source rows stop at `U+1ACE` because the assigned Extend characters stop there; the block runs 49 code points further.
- **The 49 are claimed by nothing the arc carries.** Not `GCB=Extend`, not `InCB=Extend`, not `InCB=Linker`, not `InCB=Consonant`. The sweep agrees: 49 arc code points are claimed by no carried table, and they span exactly `U+1ACF..U+1AFF`.

So the arc's over-claim on this row is not a mis-transcription of a source row; it is a **block-shaped row where the source is a property-shaped row**.

*(Honesty note on the oracle: the machine's `python3` carries `unicodedata` 13.0.0, three releases behind the 16.0.0 tables the header was generated from, so it was NOT used to decide anything here. Every number below comes from the carried UCD-16.0.0 headers.)*

## Every arc row against its block

The interesting part is that the tail is not an exception — it is one instance of the arc's shape. Each of the 15 rows is classified against its containing block:

```
  U+0300..U+036F  width  112  exact block   block U+0300..U+036F  "Combining Diacritical Marks"  widen +0 (carried 0)
  U+094D..U+094D  width    1  interior      block U+0900..U+097F  "Devanagari"  widen +127 (carried 75)
  U+09CD..U+09CD  width    1  interior      block U+0980..U+09FF  "Bengali"  widen +127 (carried 48)
  U+0ACD..U+0ACD  width    1  interior      block U+0A80..U+0AFF  "Gujarati"  widen +127 (carried 53)
  U+0B4D..U+0B4D  width    1  interior      block U+0B00..U+0B7F  "Oriya"  widen +127 (carried 51)
  U+0C4D..U+0C4D  width    1  interior      block U+0C00..U+0C7F  "Telugu"  widen +127 (carried 55)
  U+0CCD..U+0CCD  width    1  interior      block U+0C80..U+0CFF  "Kannada"  widen +127 (carried 15)
  U+0D4D..U+0D4D  width    1  interior      block U+0D00..U+0D7F  "Malayalam"  widen +127 (carried 50)
  U+1AB0..U+1AFF  width   80  exact block   block U+1AB0..U+1AFF  "Combining Diacritical Marks Extended"  widen +0 (carried 0)
  U+1DC0..U+1DFF  width   64  exact block   block U+1DC0..U+1DFF  "Combining Diacritical Marks Supplement"  widen +0 (carried 0)
  U+20D0..U+20F0  width   33  block prefix  block U+20D0..U+20FF  "Combining Diacritical Marks for Symbols"  widen +15 (carried 0)
  U+FE00..U+FE0F  width   16  exact block   block U+FE00..U+FE0F  "Variation Selectors"  widen +0 (carried 0)
  U+FE20..U+FE2F  width   16  exact block   block U+FE20..U+FE2F  "Combining Half Marks"  widen +0 (carried 0)
  U+1F3FB..U+1F3FF  width    5  interior      block U+1F300..U+1F5FF  "Miscellaneous Symbols and Pictographs"  widen +763 (carried 0)
  U+E0100..U+E01EF  width  240  exact block   block U+E0100..U+E01EF  "Variation Selectors Supplement"  widen +0 (carried 0)
rows: exact 6  prefix 1  suffix 0  interior 8  (of 15)
code points: exact 528  prefix 33  suffix 0  interior 12  (of 573)
distinct blocks touched by the arc: 15
```

Three things fall out of this that no earlier lesson has stated:

1. **6 of the arc's 15 rows are whole UCD blocks, and they carry 528 of its 573 code points** — 92% of the arc's Extend table is block-shaped, not property-shaped. The 8 interior rows are the seven viramas plus the emoji modifiers, and between them they carry only 12 code points.
2. **`U+20D0..U+20F0` is the arc's only block *prefix***, and it is short of its block by 15 code points (`U+20F1..U+20FF`) that **no carried table claims** — the same shape as the `U+1ACF..U+1AFF` tail, on a smaller scale. The arc's two partial rows are partial in opposite directions: `U+1AB0..U+1AFF` over-claims its block's tail, `U+20D0..U+20F0` under-claims its block's tail.
3. **The arc's 15 rows sit in 15 distinct blocks**, so widening can be priced row by row with no overlap to reconcile.

## What widening to whole blocks would cost

Dec 18's header was built to ask exactly this ("a block may be widened to only if EVERY code point in it is an Extend"), and it had never been priced against the arc's actual table:

```
widened table 2240 code points  (arc today 573)
newly claimed 1667  of which carried by a source table 347
newly claimed that a source table already claims, by row shape: exact 0  prefix 0  suffix 0  interior 347
```

**Widening the block-shaped rows is free of over-claim; widening the interior rows is not.** The 347 carried over-claims come entirely from the seven script-block virama rows (75 + 48 + 53 + 51 + 55 + 15 + 50 = 347), which is the expected shape of the mistake: widening `U+094D` to the Devanagari block claims every Extend and every Consonant in Devanagari. The emoji-modifier row is the one interior row that widens cleanly (+763, carried 0).

This is also where the first draft of this program was wrong and the run corrected it. The draft asserted `widened_new_carried == 0`; the run returned 347 and failed. The assertion was replaced with what the tables actually say — split by row shape — and the failure is recorded in a comment in the source rather than deleted.

## Verification

| Check | Result |
|---|---|
| Strict build (`-Wall -Wextra -Wpedantic -Werror -Wshadow -Wconversion -Wsign-conversion`, C++23) | clean, zero warnings |
| Run (strict) | `pass=44 fail=0`, exit 0 |
| ASan + UBSan build and run | clean, zero sanitizer diagnostics, exit 0 |
| Strict vs ASan output | byte-identical (`diff` reported no differences) |
| Carried tables | `kGcbExtend` 376 rows / 2,198; `kIncbExtend` 371 rows / 2,192; `kIncbLinker` 6; `kIncbConsonant` sorted + disjoint, `U+0915` in it, `U+094D` not — all sorted + disjoint |
| Block table | 338 blocks / 299,056 code points, sorted + disjoint |
| Arc table (copied from Dec 22) | 15 rows / 573 code points, sorted + disjoint |
| Intersection rebuilt | 370 rows / 2,191; 0 merge events; sorted + disjoint — identical to Dec 25 and Dec 26 |
| Row shapes | exact 6 / prefix 1 / suffix 0 / interior 8 (of 15); code points 528 / 33 / 0 / 12 (of 573) |
| Widening | 2,240 widened vs 573 today; 1,667 newly claimed; 347 already carried — all 347 from interior rows |
| Tail | `U+1ACF..U+1AFF`, width 49; 0 carried rows start at `U+1ACF`; 0 of the 49 claimed by any carried table; containing block is exactly `U+1AB0..U+1AFF` |
| Sweep | 1,114,112 code points; `table_mismatch = 0`; arc 573; all 573 inside a block; 49 claimed by no table, spanning exactly `U+1ACF..U+1AFF` |

Binaries and captured output were written to `/tmp` only (`/tmp/p1226b_strict`, `/tmp/p1226b_asan`, `/tmp/p1226b_strict.out`, `/tmp/p1226b_asan.out`); nothing compiled was staged.

## Where we go next

1. **Dec 24's item (1) is still an unapplied one-commit job.** Nothing in today's program touches the header's under-specified sentence, so Dec 25's tripwire assertion is untouched and still armed.
2. **New: the arc's 6 exact-block rows carry 528 of its 573 code points, and the arc's table has never been checked for whether its *other* tables are block-shaped too.** The consonant and linker tables were carried by Dec 21–22; the same shape classification applied to them is unpriced.
3. **New: `U+20D0..U+20F0` under-claims its block by 15 code points that no carried table claims** — the mirror of the `U+1ACF..U+1AFF` over-claim. Whether those 15 are assigned in UCD 16.0.0 (and simply not Extend) or unassigned is unpriced, and the carried headers cannot answer it: they carry property sets, not an assigned-code-point set.
4. **New: widening the seven virama rows to their blocks costs 347 carried over-claims, all from interior rows.** The Kannada row is the cheapest (15) and Devanagari the dearest (75). Whether a *per-block* rule — widen only blocks whose rows are exact or prefix — would be worth having is a design question the arc has not asked.
5. **Still open from Dec 26:** item (3) — Kannada `U+0CCD` as a tail code point of intersection row `U+0CCA..U+0CCD`; item (4) — whether the arc's consonant and linker tables reach any of the 361 intersection rows the arc's Extend table misses; and Dec 24's items (4) and (5) — real Kannada prose, the `U+0D3E` shape flip, the three Bengali/Oriya under-claims against real text.
