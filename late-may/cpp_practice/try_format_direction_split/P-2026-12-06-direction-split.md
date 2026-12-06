# P-2026-12-06 — try_format_direction_split

## THE two DIRECTIONS of the arc's own data, separated: the gap and the over-claim, in cells and columns.

## 1. THE QUESTION

Dec 05's notes closed with four open items. Item 45 is today's:

> **The gap direction was measured, but never attributed.** Dec 04
> measured the *over-claim* direction's worth, cell by cell. Today's
> whole-model measurement shows the *gap* direction is worth more than
> five times as much — 8,269 cells against 623. Worth: running the
> whole model with only the gap direction live and only the over-claim
> direction live, so the two are separated in cells and columns rather
> than lumped into one number.

Why this is a real gap and not a formality:

Dec 05 measured the arc's own model **as a whole**, and the whole
model carried *both* directions at once: 8,269 wrong cells, one
number, two different defects inside it. Dec 04's 623 was the
over-claim direction *alone*, but measured a table at a time, with a
different sweep. So the arc had two numbers about two directions and
no way to say how much of the whole model's damage was which.

Today the whole model is run **once per direction**, so the two are
separated in cells and columns rather than lumped.

## 2. THE METHOD

Two models, differing in exactly one thing — *which direction of each
table's error is left live*:

| Model | Rules | EGC tables | Width table |
|---|---|---|---|
| **MODEL A** | today's 35 bits, all on | the arc's own | libc++ 21's |
| **MODEL A-GAP** | same + the gap bit | **arc ∩ libc++** | libc++ 21's |
| **MODEL A-OVER** | same + the over bit | **arc ∪ libc++** | libc++ 21's |
| **MODEL B** | Dec 05's MODEL B | the arc's own | the arc's own |
| **MODEL B-GAP** | MODEL B + the gap bits | **arc ∩ libc++** | **arc ∩ libc++** |
| **MODEL B-OVER** | MODEL B + the over bits | **arc ∪ libc++** | **arc ∪ libc++** |

The intersection and the union are the whole trick, and they are not
approximations — they are *exact* by set theory. Read them as changes
to the arc's own table:

- **arc ∩ libc++ = the arc's own table MINUS its over-claims.** The
  over-claimed code points are the ones the arc claims and libc++ 21
  does not, so they are in `arc` and not in `libc++` — the
  intersection drops them, and the over-claim direction is fixed. The
  *gap* direction is untouched: the code points libc++ 21 has and the
  arc misses were never in the arc's table to begin with, so they
  cannot be dropped. **The gap direction stays live.** That is
  MODEL A-GAP.
- **arc ∪ libc++ = the arc's own table PLUS everything libc++ 21
  has.** The gap code points are now in the table, so the gap
  direction is fixed; the arc's over-claimed code points are still in
  it, so the over-claim direction stays live. **That is
  MODEL A-OVER.**

So the two hybrids are not "the rule with a bit off" — they are **new
tables**, built from the arc's own table and libc++ 21's, and the
sweep runs against them exactly as it runs against any other model.

**Why the sweep is exhaustive.** A cell's column count is a function
of the memberships and the widths of the code points *in* it. Where
every table the rule consults gives the arc's own and libc++ 21's the
**same** answer, no model can differ. So the census of tables is also
the census of cells, and the sweep only has to visit cells that
contain a disagreement.

The sweep still visits **every scalar value in the plane**
(1,114,112, minus the 2,048 surrogates) in **all six contexts** —
6,672,384 cells.

The oracle is libc++ 21 itself, measured through `std::format`'s
padding (`stdlib_measured_width`), exactly as Nov 30 established it.

## 3. THE CENSUS — Dec 04's numbers, from a section that does not use Dec 04's code

```
      table                            arc    libc++      over       gap   arc&lib   arc|lib
      GB9a  SpacingMark                 29       378         5       354        24       383
      GB9b  Prepend                     27        28         0         1        27        28
      GB11  ExtendedPictographic      2687      3537       528      1378      2159      4065
      GB9   Extend                     573      2198        49      1674       524      2247
      GB9c  InCB=Linker                 15         6         9         0         6        15
      GB9c  InCB=Consonant             275        240        38         3       237        278
      width (2 columns)             174749    182942       150      8343    174599    183092
```

- **629 over-claims** and **3,410 gaps** in the six EGC tables — Dec
  04's numbers, unmoved.
- SpacingMark 5 over / 354 gap, EP 528 over / 1,378 gap, Extend 49
  over / 1,674 gap, Linker 9 over / 0 gap, Consonant 38 over / 3 gap.
- Width: 150 over + 8,343 gap = **8,493** — Nov 27's number, unmoved.

The last two columns are the sizes of the two new tables: the
**intersection** (arc ∩ libc++) and the **union** (arc ∪ libc++).

## 4. THE SWEEP — the whole model, once per direction

```
      model                       cells wrong columns wrong  cells moved
      the LIVE rule                         0            0           --
      MODEL A (arc's EGC)                8269         8313           --
      MODEL A-GAP (gap live)             8116         8160           --
      MODEL A-OVER (over live)            205          205           --
      MODEL B (all arc's own)           59157        59189           --
      MODEL B-GAP (gap live)            58104        58136           --
      MODEL B-OVER (over live)           1105         1105           --

    6672384 cells examined, 59201 of them consulted, 59201 oracle consultations.
```

**MODEL A and MODEL B are Dec 05's numbers, unmoved** — 8,269 and
59,157 wrong cells. Today's measurement does not move the whole model;
it splits it.

**The GAP direction is worth 8,116 wrong cells and 8,160 columns.
The OVER-CLAIM direction is worth 205 cells and 205 columns.** That
is **39×** — and it is the first time the two have been separated by
measurement rather than by argument.

In MODEL B the same split holds: 58,104 cells of gap against 1,105
of over-claim, and the width table alone is 50,000 of the gap.

## 5. THE SEPARATION — why the two do not add up to the whole

```
      MODEL A's wrong cells          gap only    over only         both       either
      cells                              8064          197            8            0
      columns                            8108          197            8            0

      MODEL B's wrong cells          gap only    over only         both       either
      cells                             58052         1097            8            0
      columns                           58084         1097            8            0
```

The four ways of being wrong add up to MODEL A's 8,269 exactly — so
the split is complete, and nothing is lost.

Two findings the lumped number could not show:

1. **8 cells are wrong in BOTH directions.** Fixing either direction
   alone does not repair them; they need both. These are the first
   cells in the arc that are wrong in more than one direction at
   once.

2. **44 cells are wrong under the GAP-ONLY model and RIGHT under
   MODEL A.** The over-claim was *hiding* them — the arc's extra
   code points were making the cell accidentally correct. The gap
   hides nothing in the other direction (0 cells). So the two
   directions are not independent, and a direction can be masked by
   the other one.

## 6. THE ATTRIBUTION — which table each direction's worth belongs to

```
      table                            A: gap      A: over  A: presence       B: gap      B: over  B: presence
      GB9a  SpacingMark                  1416            0         1416         1416            0         1416
      GB9b  Prepend                         4            0            4            4            0            4
      GB11  ExtendedPictographic            0            0            0            0            0          294
      GB9   Extend                       6696          196         6848         6702          196         6854
      GB9c  InCB=Linker                     0            9            9            0            9            9
      GB9c  InCB=Consonant                 0            0            4            0            0            4
      width (2 columns)                     0            0            0        50000          900        50900
```

Three findings:

1. **The Extend table is both directions at once** — 6,696 cells of
   gap and 196 cells of over-claim. Its gap (1,674 code points) is
   far bigger than its over-claim (49), and the gap is what costs.

2. **The EP table is worth NOTHING in either direction** — 0 cells of
   gap and 0 of over-claim, out of 528 over-claims and 1,378 gaps.
   The branch that reads that table never fires on them. Dec 04's
   masking finding, confirmed from the other side.

3. **The width table's two directions are 50,000 against 900.** The
   gap direction is 98% of it. The width table's over-claim is worth
   900 cells that Dec 05's lumped measurement could not separate.

### The PRESENCE columns are Dec 05's attribution, recomputed

The "presence" columns are Dec 05's method: a table is a cause of a
cell when the cell **contains** a disagreement in it, in either
direction. They reproduce Dec 05's numbers exactly — Extend 6,848,
SpacingMark 1,416, Linker 9, Prepend 4, Consonant 4, EP 0, width
50,900, and 12 cells with more than one cause — from a new section
that does not use Dec 05's code.

And they show why today's split is not just a re-run of Dec 05: the
presence and the direction columns **do not add up to the same
number** (6,848 against 6,696 + 196 = 6,892 for Extend), because a
direction can be masked. Dec 05's attribution could not see that; the
direction split can.

One caution about the presence method, which today's numbers make
visible: presence counts *any* wrong cell that **contains** a
disagreement in the table, so it is sensitive to how many cells the
model gets wrong for other reasons. In MODEL B, where 59,157 cells are
wrong rather than 8,269, the EP table's presence rises from 0 cells to
294 — with the EP table's own direction columns still at zero in both
models. Presence is a generous attribution; the direction columns are
the exact one.

## 7. WHAT DID NOT CHANGE

No rule, no table and no answer moved. Every measurement Dec 05 made
is re-measured here by the same code, carried forward, and all 673
assertions pass — including Dec 05's 8,269 and 59,157, Dec 04's 629
over-claims and 3,410 gaps, and Dec 05's 6,848-cell Extend attribution.

## 8. OBSERVED OUTPUT

```
=== Section 33 -- the two DIRECTIONS, separated: the gap and the over-claim ===

  33.1  THE MODELS -- the whole model, once per direction.
    MODEL A       the arc's own EGC tables, libc++ 21's width table.
    MODEL A-GAP   the same, OVER-CLAIMS fixed: only the GAP is live.
    MODEL A-OVER  the same, GAPS fixed: only the OVER-CLAIM is live.
    MODEL B       every table the arc's own, the restricted width table too.
    MODEL B-GAP   the same, OVER-CLAIMS fixed: only the GAP is live.
    MODEL B-OVER  the same, GAPS fixed: only the OVER-CLAIM is live.
      live        mask = 0x0000000700023fff
      MODEL A     mask = 0x0000000300003fff
      MODEL A-GAP mask = 0x0000000b00003fff
      MODEL A-OVR mask = 0x0000001300003fff
      MODEL B     mask = 0x0000000300001fff

  33.2  THE CENSUS -- the two directions, per table.

      table                            arc    libc++      over       gap   arc&lib   arc|lib
      GB9a  SpacingMark                 29       378         5       354        24       383
      GB9b  Prepend                     27        28         0         1        27        28
      GB11  ExtendedPictographic      2687      3537       528      1378      2159      4065
      GB9   Extend                     573      2198        49      1674       524      2247
      GB9c  InCB=Linker                 15         6         9         0         6        15
      GB9c  InCB=Consonant             275        240        38         3       237        278
      width (2 columns)             174749    182942       150      8343    174599    183092

    the six EGC tables OVER-CLAIM 629 code points that libc++ 21 does
    not, and MISS 3410 that libc++ 21 has -- Dec 04's numbers, from
    a new section.  The WIDTH table over-claims 150 and misses 8343.

  33.3  THE SWEEP -- the whole plane, six contexts, six models.
    12466 of 1112064 scalar values carry a disagreement in some table the
    rule consults -- the only ones whose cells can move at all.

      model                       cells wrong columns wrong  cells moved
      the LIVE rule                         0            0           --
      MODEL A (arc's EGC)                8269         8313           --
      MODEL A-GAP (gap live)             8116         8160           --
      MODEL A-OVER (over live)            205          205           --
      MODEL B (all arc's own)           59157        59189           --
      MODEL B-GAP (gap live)            58104        58136           --
      MODEL B-OVER (over live)           1105         1105           --

    6672384 cells examined, 59201 of them consulted, 59201 oracle consultations.

  33.4  THE SEPARATION -- of the cells each model gets wrong,
    which direction the wrongness belongs to.

      MODEL A's wrong cells          gap only    over only         both       either
      cells                              8064          197            8            0
      columns                            8108          197            8            0

      MODEL B's wrong cells          gap only    over only         both       either
      cells                             58052         1097            8            0
      columns                           58084         1097            8            0

  33.5  THE ATTRIBUTION -- which table each direction's worth
    belongs to.

      table                            A: gap      A: over  A: presence       B: gap      B: over  B: presence
      GB9a  SpacingMark                  1416            0         1416         1416            0         1416
      GB9b  Prepend                         4            0            4            4            0            4
      GB11  ExtendedPictographic            0            0            0            0            0          294
      GB9   Extend                       6696          196         6848         6702          196         6854
      GB9c  InCB=Linker                     0            9            9            0            9            9
      GB9c  InCB=Consonant                 0            0            4            0            0            4
      width (2 columns)                     0            0            0        50000          900        50900

    the PRESENCE columns are Dec 05's attribution method, recomputed:
    a table is a cause of a cell when the cell CONTAINS a disagreement in it,
    in either direction.  Today's columns are the same thing split by direction, and
    they do not add up to the same number -- because a direction can be MASKED.
    12 cells of MODEL A carry MORE THAN ONE cause, and 324 of MODEL B.

    the MASKING: 44 cells are wrong under the GAP-ONLY model and
    RIGHT under MODEL A -- the over-claim was hiding them -- and 0 are wrong
    under the OVER-ONLY model and right under MODEL A: the gap was hiding
    those.  In MODEL B: 44 and 0.

  33.6  THE ANSWER -- Dec 05's item (45).
    "The gap direction was measured, but never attributed."
    ANSWER: it has now been, and the two directions are worth
    8116 cells and 8160 columns (the GAP) against 205 cells and
    205 columns (the OVER-CLAIM) in MODEL A -- over 6672384 cells
    of the plane's six-context sweep, with libc++ 21 itself as
    the oracle.  And the two directions do not add up to the
    whole model's 8269: 8 cells are wrong in BOTH, and 44
    cells that are wrong under the GAP-ONLY model are RIGHT
    under MODEL A, because the over-claim was hiding them.

=== summary ===
  pass=673  fail=0
```

Built against libc++ 220106.

## 9. HOW IT WAS VERIFIED

- **Strict compile, zero warnings:**
  `clang++ -std=c++23 -fexperimental-library -Wall -Wextra -Wpedantic -Werror -Wshadow -Wconversion -Wsign-conversion`
- **Run:** `pass=673  fail=0`, exit 0.
- **Sanitizers:** rebuilt with `-fsanitize=address -fsanitize=undefined
  -fno-omit-frame-pointer`; clean run, zero AddressSanitizer reports
  and zero UBSan runtime errors, same `pass=673 fail=0`.
- **Cross-check 1 (the census):** the census of tables must reproduce
  Dec 04's 629 over-claims and 3,410 gaps exactly, and Nov 27's width
  8,493 — measured here by a section that does not use Dec 04's code.
- **Cross-check 2 (the whole model):** MODEL A and MODEL B must
  reproduce Dec 05's 8,269 / 8,313 and 59,157 / 59,189 — unmoved.
- **Cross-check 3 (the attribution):** the PRESENCE columns must
  reproduce Dec 05's per-table attribution — Extend 6,848, SpacingMark
  1,416, Linker 9, Prepend 4, Consonant 4, EP 0, width 50,900, and 12
  cells with more than one cause — computed by today's code from
  today's sweep.
- **Cross-check 4 (the sum):** the four ways of being wrong must add
  up to MODEL A's 8,269 wrong cells and 8,313 wrong columns exactly,
  and to MODEL B's 59,157 and 59,189 — the split is complete, nothing
  lost, nothing double-counted.
- **Cross-check 5 (the new tables):** for every table, the
  intersection's size must be `arc − over` and the union's size must
  be `arc + gap` — the two new tables are exactly what they claim to
  be, by set identity rather than by assertion of a number.

## 10. WHERE WE GO NEXT

49. **The two directions are not independent, and now there is a number
    for it.** 8 cells are wrong in BOTH directions, and 44 cells are
    wrong under the GAP-ONLY model and RIGHT under MODEL A — the
    over-claim was hiding them. Worth: naming the 44 and the 8, and
    asking what a defect that *hides* another defect is worth, since
    the arc has only ever measured defects that show.

50. **The width table's over-claim direction is worth 900 cells, and
    the arc has never heard of it.** Dec 05's whole-model measurement
    could not separate the width table's 150 over-claims from its
    8,343 gaps, and Nov 27 measured the restricted width table only
    as a whole. Worth: asking whether the width table's over-claim
    direction has the same battery-vs-whole blind spot its gap
    direction has — i.e. re-measuring the width table's two
    directions against the six-context sweep the way today's lesson
    measured the EGC tables.

51. **The EP table is worth zero cells in BOTH directions** — 0 of
    528 over-claims and 0 of 1,378 gaps. Dec 04 found the over-claims
    masked and asked what they were worth; today's split says the
    *gaps* are masked too, and that the branch which reads the table
    never fires on either set. Worth: closing the EP table's gap the
    way Dec 02 closed Hangul's five and Dec 03 closed SpacingMark's
    354 — because a table that is wrong in 1,906 code points and
    worth nothing is a table nobody can see.

52. **And the one that has been open since Nov 30, still open:**
    the oracle has never been pointed at real text. Every cell
    measured in the arc is synthetic. The arc's own data is now known
    to be worth 8,116 cells in the gap direction alone — worth:
    asking whether those cells would have mattered to anyone, now
    that the directions are separated and the worst one is named.
