# P-2026-12-25 — THE INTERSECTION: the largest set in the family, built as a range table and priced row-wise

**Lesson file:** `P-2026-12-25-the-intersection.cpp`
**Directory:** `late-may/cpp_practice/try_format_the_intersection/`
**Standard:** C++23 (`-std=c++23`, Apple clang 21.0.0)
**Flags:** `-Wall -Wextra -Wpedantic -Werror -Wshadow -Wconversion -Wsign-conversion` — zero warnings
**Carried forward:** `try_format_virama_blocks/P-2026-12-14-unicode-extend-sets.h` (UCD 16.0.0 sets — the same copy Dec 24 read; its under-specified comment is still there and this program asserts so)

## Topic

Dec 24 closed by naming a number the arc had never examined on its own:

> `GCB=Extend ∩ InCB=Extend` = **2,191** — "the largest number in this
> family and it is unexamined."

That is today's subject. Not as a count — as a **range table**, built by
intersecting two sorted, disjoint range tables, then canonicalised and
cross-checked against a brute-force sweep of the whole code space. A count
can only be quoted; a table can be carried.

**Today's answer: the intersection is not merely 2,191 code points — it is
*row-wise* a subset of `InCB=Extend`, missing exactly one of that table's 371
rows, and it costs the `GCB=Extend` side six whole rows plus a one-code-point
trim to a seventh.**

## Building it

The two-pointer walk advances whichever row ends first, because a row that
ends before the other table's current row can never meet any later row of
that table (sorted + disjoint):

```cpp
const char32_t lo = std::max(a[i].lo, b[j].lo);
const char32_t hi = std::min(a[i].hi, b[j].hi);
if (lo <= hi) out.push_back(CodePointRange{lo, hi});
if (a[i].hi < b[j].hi) ++i; else ++j;
```

Then `merge_adjacent` canonicalises: two fragments that touch
(`r.lo == prev.hi + 1`) are one contiguous run and must be one row.

**The merge step was written defensively and measured to be a no-op — 0 merge
events.** The raw two-pointer output was already canonical. The program still
asserts both facts, so if a future UCD revision makes the walk emit touching
fragments, the lesson notices.

```
raw rows    : 370
merged rows : 370
merge events: 0
code points : 2191
```

## The row-wise result (new today)

Every intersection row was classified against both source tables: is it a
whole row of `GCB=Extend`? a whole row of `InCB=Extend`? neither?

```
rows 370  singletons 127  non-singleton 243
widest row U+E0100..U+E01EF  width 240
first row U+0300..U+036F   last row U+E0100..U+E01EF
whole row of BOTH tables      : 369
whole row of GCB=Extend only  : 0
whole row of InCB=Extend only : 1
fragment of both (cut by both): 0
```

Read that against the carried row counts: `kIncbExtend` has **371** rows and
`kGcbExtend` has **376**.

- **Every one of the 370 intersection rows is a whole `InCB=Extend` row**
  (369 whole-in-both + 1 whole-in-InCB-only, 0 fragments). So the intersection
  is `InCB=Extend` minus exactly one *row* — and that row is U+200D's, which
  Dec 24 already measured as the single `InCB=Extend \ GCB=Extend` code point.
  Today adds that removing it removes a whole row and splits nothing.
- **No row is a fragment of both tables.** The two tables' boundaries do not
  interleave inside the intersection at all.
- **`GCB=Extend` pays for it in rows, not just points:** 369 of its 376 rows
  survive whole, 1 survives trimmed, 6 do not survive at all.

## The one trimmed row, and why the linkers are not uniform

```
== the one intersection row that is NOT a whole GCB=Extend row ==
    U+0C4A..U+0C4C  width 3  (whole InCB=Extend row: true)
      sits inside GCB row U+0C4A..U+0C4D (width 4); that row keeps 3/4 code points

== GCB=Extend rows, priced against the intersection ==
    disjoint GCB row U+094D..U+094D  width 1
    disjoint GCB row U+09CD..U+09CD  width 1
    disjoint GCB row U+0ACD..U+0ACD  width 1
    disjoint GCB row U+0B4D..U+0B4D  width 1
    disjoint GCB row U+0D4D..U+0D4D  width 1
    disjoint GCB row U+200C..U+200C  width 1
fully inside 369  partial 1  disjoint 6  code points lost 7
```

Five of the six `InCB=Linker` code points are **their own width-1
`GCB=Extend` row**, so losing them deletes a whole row. The sixth, **U+0C4D,
is not**: in `GCB=Extend` it is the last code point of the row
`U+0C4A..U+0C4D`, which is why that row is the single *partial* one and why
the intersection row `U+0C4A..U+0C4C` is the one row in the whole table that
is not a whole `GCB=Extend` row.

The linker set is six code points and the arc has always treated them as one
shape. In `GCB=Extend` they are two shapes.

`6 disjoint rows (6 code points) + 1 partial row (1 code point) = 7` — the
`GCB=Extend \ InCB=Extend` count Dec 24 measured, now accounted for row by
row. The program asserts it:

```cpp
expect(g_lost_points == 7, "the GCB=Extend rows lose exactly the 7 GCB-only code points");
```

## The sweep, and the identities

One pass over all 1,114,112 code points asks `g`, `i`, and membership in the
built table, so the table and the point-wise reading cannot drift apart:

```
swept 1114112 code points
both 2191  g-only 7  i-only 1  neither 1111913
both in BMP 1107  in supplementary planes 1084
```

`table_mismatch == 0` at every code point — the range table is exactly
`(g && i)`, not a near-miss.

The identities the arc never wrote down, all through the intersection:

```
2198 - 2191 = 7      (GCB-only)
2192 - 2191 = 1      (InCB-only)
2198 + 2192 - 2191 = 2199   (union)
union - intersection = 8    (symmetric difference)
```

The union, **2,199**, is itself a number the arc had not quoted. And the
symmetric difference falls out of the union minus the intersection rather
than needing its own sweep.

## The eight, checked against the intersection

Dec 24's eight symmetric-difference code points are, by construction, exactly
the code points of the union that the intersection does not contain. Measured
rather than assumed:

```
    linker U+094D  in intersection: false
    linker U+09CD  in intersection: false
    linker U+0ACD  in intersection: false
    linker U+0B4D  in intersection: false
    linker U+0C4D  in intersection: false
    linker U+0D4D  in intersection: false
    U+200C ZWNJ  in intersection: false
    U+200D ZWJ   in intersection: false
```

## Verification

| Check | Result |
|---|---|
| Strict build (`-Wall -Wextra -Wpedantic -Werror -Wshadow -Wconversion -Wsign-conversion`, C++23) | clean, zero warnings |
| Run (strict) | `pass=34 fail=0`, exit 0 |
| ASan + UBSan build and run | clean, zero sanitizer diagnostics, exit 0 |
| Strict vs ASan output | byte-identical |
| Carried tables | `kGcbExtend` 376 rows / 2,198; `kIncbExtend` 371 rows / 2,192; `kIncbLinker` 6; `kIncbConsonant` 26 rows / 240 — all sorted + disjoint |
| Intersection table | 370 rows / 2,191; raw already canonical (0 merge events); merged canonical |
| Sweep | 1,114,112 code points; `table_mismatch = 0` |
| Raw readings (Dec 24 replayed) | G\I = 7, I\G = 1, symmetric difference 8 |
| Identities | 2198−2191 = 7; 2192−2191 = 1; union 2199; union − intersection = 8 |
| Row classification | 369 whole-both, 0 GCB-only, 1 InCB-only, 0 fragment — covers all 370 rows |
| GCB rows priced | 369 fully inside, 1 partial, 6 disjoint, 7 code points lost |
| BMP / supplementary split | 1,107 / 1,084 |
| Artifacts on disk | carried header found; under-specified sentence still at header line 28 |

Binaries were written to `/tmp` only (`/tmp/p1225_strict`, `/tmp/p1225_asan`,
plus their captured output); nothing compiled was staged.

## Where we go next

1. **Dec 24's item (1) is still an unapplied one-commit job.** This program
   asserts the under-specified sentence is *still present* at header line 28,
   so applying Dec 24's drop-in text will flip that assertion to a failure —
   deliberately, as the tripwire the arc asked for.
2. **New: the intersection is row-wise a subset of `InCB=Extend` (370 of 371
   rows).** Is it also row-wise a subset of the arc's own 573-row table? That
   has never been priced, and today's row-classification machinery is the tool
   for it.
3. **New: the six linkers are two shapes in `GCB=Extend`** — five width-1 rows
   and one tail code point of `U+0C4A..U+0C4D`. Anything that reasons about
   "a linker's GCB row" as a uniform thing is reasoning about five sixths of
   the set.
4. **New: the BMP/supplementary split is measured (1,107 / 1,084) but
   unexamined.** Which planes carry the 1,084? The widest row
   `U+E0100..U+E01EF` (240) sits in Plane 14 and accounts for a fifth of it.
5. **Still open from Dec 24:** item (3) — whether the arc's own *linker* table
   contains the six standard linkers; items (4) and (5) — real Kannada prose,
   the U+0D3E shape flip, the three Bengali/Oriya under-claims against real
   text; and Dec 22's item (1) — the 55 arc-only Extend over-claims, still
   unpriced as grapheme-cluster claims.
