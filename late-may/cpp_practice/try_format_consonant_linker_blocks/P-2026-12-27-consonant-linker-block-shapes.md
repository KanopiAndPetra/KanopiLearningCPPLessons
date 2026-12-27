# P-2026-12-27 — THE ARC'S OTHER TWO TABLES ARE NOT BLOCK-SHAPED AT ALL

## Topic

Dec 26 closed with "Where we go next" item (2):

> "New: the arc's 6 exact-block rows carry 528 of its 573 code points, and the arc's table has never been checked for whether its *other* tables are block-shaped too. The consonant and linker tables were carried by Dec 21–22; the same shape classification applied to them is unpriced."

Today runs Dec 26's classifier (`exact block` / `block prefix` / `block suffix` / `interior`) over the arc's **30-row consonant table** and **13-row linker table**, both carried row for row from Dec 21's `P-2026-12-21-arc-consonants.cpp`, and prices what widening each table to its blocks would newly claim.

## The answer

**The arc's block-shape is a property of the Extend table alone. Neither of the other two tables is block-shaped.**

```
table                rows  code points  exact  prefix  suffix  interior
arc Extend             15           573      6       1       0         8
arc consonant          30           275      0       0       1        29
arc linker             13            15      0       0       0        13
```

- The consonant table has **zero** exact-block rows and zero block-prefix rows. 29 of its 30 rows sit strictly inside their block. Its one non-interior row is a block *suffix* by coincidence — `U+0978..U+097F` (Devanagari extended consonants) happens to end where the Devanagari block ends, and it starts 120 code points into the block.
- The linker table is **13 interior rows out of 13**. The arc's linkers are single viramas scattered across 12 different blocks; not one of them touches a block edge.
- So Dec 26's finding does not generalise. What Dec 26 priced as "the arc's rows are exactly blocks" holds for 6 of the arc's Extend rows and for none of the arc's consonant or linker rows.

## The control: Dec 26's numbers re-derived

Dec 26's program owns its own `main()`, so its rows were copied rather than included. This program re-runs the same classifier over the same 15 rows as a control, so a disagreement would be a disagreement about the classifier rather than about the tables:

```
Dec 26 published: 6 exact-block rows carrying 528 of 573 code points.
Re-derived today: 6 exact-block rows carrying 528 of 573 code points.
```

Also re-derived from Dec 26's notes: 1 block prefix (`U+20D0..U+20F0`, widen +15), 8 interior rows, per-row widen sum +1667 with 347 carried — same figures Dec 26 published. The classifier is the same.

## What widening would cost — and why the per-row sum lies

Dec 26's rows mostly sat in distinct blocks, so its per-row widen sum was already a union. That is not true of the consonant table: 30 rows share **7** blocks. Charging each row its whole block counts the same block up to six times.

```
arc consonant  per-row widen sum  +2693 (carried 489)
               union-aware widen  +621 over 7 blocks (carried 116, arc-other 8)

arc linker     per-row widen sum  +1487 (carried 467)
               union-aware widen  +1361 over 12 blocks (carried 418, arc-other 275)
```

Independent check of the union figures, by hand rather than by the sweep:

- Consonant: 7 blocks × 128 code points = 896; the arc's consonant table claims 275 of them; `896 − 275 = 621`. ✓
- Linker: `7×128 + 128 (Balinese) + 96 (Javanese) + 80 (Zanabazar) + 96 (Masaram Gondi) + 80 (Gunjala Gondi) = 1376`; the arc's 13 linker rows claim 15; `1376 − 15 = 1361`. ✓

## The collision the union pricing exposes

Widening is not free in a second way: a widened table can collide with the arc's **own** other table.

- Widening the **linker** table to its blocks would newly claim **275** code points that the arc's own consonant table already claims — that is *every* one of the arc's 275 consonants, because the linker table's 12 blocks include all 7 blocks the consonant table lives in. A linker table widened to blocks would make every arc consonant also an arc linker, which is precisely the distinction GB9c's `Consonant [Extend|Linker]*` left context needs to keep.
- Widening the **consonant** table to its blocks would newly claim only **8** arc linker code points — the seven viramas `U+094D U+09CD U+0ACD U+0B4D U+0C4D U+0CCD U+0D4D` plus `U+0D3B`. The other 5 arc linker rows (Balinese, Javanese, Zanabazar Square, Masaram Gondi, Gunjala Gondi) live in blocks the consonant table never touches.

So the two tables are asymmetric under widening: the linker table is the one that would swallow the other.

## Code worth keeping

`price_table` is generic over the row type and prices a whole table in one pass. The union is computed by collecting the distinct block indices, sorting and de-duplicating them, then sweeping each block **once**:

```cpp
std::sort(block_ids.begin(), block_ids.end());
block_ids.erase(std::unique(block_ids.begin(), block_ids.end()), block_ids.end());
for (const std::size_t bi : block_ids) {
    const UnicodeBlock& blk = kUnicodeBlocks[bi];
    for (char32_t cp = blk.lo; cp <= blk.hi; ++cp) {
        if (in_table(rows, cp)) continue;
        ++p.widen_new;
        if (any_carried(cp)) ++p.widen_new_carried;
        if (in_other(cp))    ++p.widen_new_other;
    }
}
```

The per-row sum is kept alongside it (`widen_row_sum`) so the double counting is visible in the output rather than argued in prose. The `in_other` parameter is a lambda — the "other" table differs per call, so the pricer takes it as a callable rather than hard-coding one.

Rows that straddle a block boundary or fall outside every block are counted separately (`n_straddle`, `n_noblock`) instead of being silently mis-classified as interior. All three arc tables scored 0 on both.

## Verification

- Strict build: `clang++ -std=c++23 -O1 -g -Wall -Wextra -Wpedantic -Werror -Wshadow -Wconversion -Wsign-conversion` — compiled clean, exit 0, zero warnings.
- Run: exit 0, **17 passed, 0 failed**. The 17 assertions pin the carried tables (376/2198 GCB=Extend, 371/2192 InCB=Extend, 6 linker rows), the block table's sortedness, and the three arc tables' row counts and code-point counts (15/573, 30, 13).
- ASan+UBSan build of the same source: compiled clean, ran clean, **0** sanitizer diagnostics, and its captured output is byte-identical to the strict build's (`diff -q` → IDENTICAL).
- Binaries and captured output went to `/tmp` only (`/tmp/p1227_strict`, `/tmp/p1227_asan`, `/tmp/p1227_strict.out`, `/tmp/p1227_asan.out`); nothing compiled was staged.

## Where we go next

1. **Dec 24's item (1) is still an unapplied one-commit job.** Nothing in today's program touches the header's under-specified sentence, so Dec 25's tripwire assertion is untouched and still armed.
2. **New: the arc's linker table is 13 interior rows in 12 blocks, so a per-block widening rule applied to it costs 1361 new claims — 418 of them against the carried source tables and 275 of them against the arc's own consonants.** That is the first measurement that prices the linker table's shape rather than its contents. Whether the arc's linker table could be block-*reduced* instead (the 12 blocks minus the consonants, i.e. the script-specific remainder) is unpriced.
3. **Still open from Dec 26:** item (3) — `U+20D0..U+20F0` under-claims its block by 15 code points, and the carried headers carry property sets rather than an assigned-code-point set, so this program cannot say whether those 15 are assigned. Today's program deliberately does not try; it would need a different carried table.
4. **Still open from Dec 26:** item (4) — whether a per-block rule (widen only blocks whose rows are exact or prefix) is worth having. Today adds a datum to it: under that rule the consonant table would widen nothing (0 exact, 0 prefix) and the linker table would widen nothing, so the rule is a no-op on two of the arc's three tables and does all of its work on the Extend table.
5. **Still open from Dec 26:** item (5) — Kannada `U+0CCD` as a tail code point of intersection row `U+0CCA..U+0CCD`; whether the arc's consonant and linker tables reach any of the 361 intersection rows the arc's Extend table misses; and Dec 24's items (4) and (5) — real Kannada prose, the `U+0D3E` shape flip, the three Bengali/Oriya under-claims against real text.
