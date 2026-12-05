# P-2026-12-05 — try_format_whole_model

## THE arc's own model, measured AS A WHOLE: every table the arc's own, all six contexts, the whole plane.

## 1. THE QUESTION

Dec 04's notes closed with four open items. Item 43 is today's:

> **The arc's own model has never been measured as a whole.** Every
> measurement in the arc has been "the live rule, or the live rule with
> one bit off". The arc's own model — every table the arc's own — is the
> state the arc's own data would produce, and today is the first
> measurement of it. Worth: measuring the arc's own model against
> libc++ 21 in all six contexts, over the whole plane, and asking what
> the arc's own data was worth as a whole.

Why this is a real gap and not a formality:

Every measurement in the arc has been a **measurement of a change**. The
arc's method is always the same: take the live rule, switch one bit off,
run the whole plane, and wherever the two rules disagree, ask libc++ 21
which one is right. That is how the arc found its 35 bits.

It is also *why* the arc never asked its own **data** a question. The
arc's own tables are not a change — they are the **baseline**. A baseline
is not measured against itself; it is the thing every change is measured
from. So for 35 days the arc's own data sat underneath every measurement
without ever being measured.

Today it is measured.

## 2. THE METHOD

Two models, differing in exactly one thing — the width table:

| Model | Rules | EGC tables (EP, Prepend, Extend, Linker, Consonant, SpacingMark) | Width table |
|---|---|---|---|
| **LIVE** | today's 35 bits, all on | libc++ 21's full tables | libc++ 21's full table |
| **MODEL A** | today's 35 bits, all on | **the arc's own** | libc++ 21's full table |
| **MODEL B** | today's 35 bits, all on | **the arc's own** | **the arc's own restricted** |

MODEL A is exactly Dec 04's `own`, so the two lessons are comparable.
MODEL B is what the arc's own data was *before* the width table was
replaced — a model built entirely out of the arc's own tables.

**Why the sweep is exhaustive.** A cell's column count is a function of
the memberships and widths of the code points *in* it. Where every table
the rule consults gives the arc's own and libc++ 21's the **same**
answer, the two models cannot differ. So the census of tables is also
the census of cells, and the sweep only has to visit cells that contain a
disagreement.

The sweep still visits **every scalar value in the plane** (1,114,112,
minus the 2,048 surrogates) in **all six contexts** — 6,672,384 cells.
The mask is a *filter*, not a shortcut: it tells the sweep which cells
*can* move, and the oracle is asked about every one that does.

The oracle is libc++ 21 itself, measured through `std::format`'s padding
(`stdlib_measured_width`), exactly as Nov 30 established it.

## 3. THE CENSUS — Dec 04's numbers, from a section that does not use Dec 04's code

The census must reproduce Dec 04's numbers exactly, or the lesson is
measuring something other than the arc.

```
      property                        arc   libc++   arc-only libc++-only
      GB9a  SpacingMark                --       --          5        354
      GB9b  Prepend                    --       --          0          1
      GB11  ExtendedPictographic       --       --        528       1378
      GB9   Extend                     --       --         49       1674
      GB9c  InCB=Linker                --       --          9          0
      GB9c  InCB=Consonant             --       --         38          3
      GB12/13 RegionalIndicator        --       --          0          0
      GB9   ZWJ                        --       --          0          0
      GB6-8 Hangul classes             --       --          0          0
      GB3-5 Control ranges             --       --          0          0
      width (2 columns)            174749   182942        150       8343
```

- **629 over-claims** and **3,410 gaps** — Dec 04's numbers, unmoved.
- SpacingMark 5 over / 354 gap — Dec 03's, unmoved.
- EP 528 over — Dec 04's, unmoved. Linker 9 over — Nov 29's, unmoved.
- Hangul 0/0 (Dec 02 closed its gap), Control 0/0 (transcribed in full).
- Width: 150 over + 8,343 gap = **8,493** — Nov 27's number, unmoved.

Only **12,466 of 1,112,064** scalar values carry a disagreement in any
table the rule consults. Those are the only ones whose cells can move.

## 4. THE SWEEP — the first measurement of the arc's own model as a whole

```
      model                       cells wrong columns wrong  cells moved
      MODEL A (arc's EGC)                8269         8313         8269
      MODEL B (all arc's own)           59157        59189        59157
      the LIVE rule                         0            0           --

    6672384 cells examined, 59157 of them consulted, 59157 oracle consultations.
```

**MODEL A was worth 8,269 wrong cells and 8,313 wrong columns.**

That is **13× the 623 cells** Dec 04 attributed to the over-claims. The
reason is the direction: Dec 04 measured the *over-claim* direction's
worth. The whole model also carries the *gap* direction — the 3,410 code
points the arc's own tables **miss** — and the gap is worth more than
five times the over-claim. A whole-model measurement is **not** the sum
of the per-table measurements, because the per-table measurements looked
at one direction.

**MODEL B was worth 59,157 wrong cells and 59,189 wrong columns.**

And the LIVE rule is wrong on **no cell of the sweep**. Every one of the
arc's 35 bits still stands.

## 5. THE ATTRIBUTION — which table the worth belongs to

```
      GB9a  SpacingMark                  1416         1416
      GB9b  Prepend                         4            4
      GB9   Extend                       6848         6892
      GB9c  InCB=Linker                     9            9
      GB9c  InCB=Consonant                  4            4

    12 cells have MORE THAN ONE cause in them -- the arc's own
    tables are wrong in the same cell in more than one way.
    the WIDTH table alone is worth 50900 cells and 50900 columns to
    MODEL B -- the only table MODEL A does not use.
```

Three findings:

1. **Extend is the biggest single EGC table** — 6,848 of MODEL A's 8,269
   wrong cells. Its gap (1,674 code points) is far bigger than its
   over-claim (49), and the gap is what costs.

2. **The EP table's 528 over-claims are worth exactly zero cells.** Dec 04
   found them over-claimed and asked what they were worth. Today's
   whole-model measurement answers: *nothing*, because the branch that
   reads that table never fires on them. Dec 04's masking finding,
   confirmed from the other side.

3. **The width table is the whole thing.** 50,900 of MODEL B's 59,157
   wrong cells — **86%** — are the width table alone. The arc's own model
   *kept* that table (Nov 27 measured the restriction as worth nothing,
   in the battery). Measured as a whole, it is worth more than every
   other table the arc owns, put together.

## 6. THE CONTEXTS — where the worth lands

```
      ctx     A cells wrong      A columns  B cells wrong      B columns
      0                   0              0           8493           8493
      1                2064           2075          10554          10562
      2                   1              1           8494           8494
      3                2074           2085          10564          10572
      4                2065           2076          10526          10534
      5                2065           2076          10526          10534
```

MODEL A is right in context 0 (the code point alone) and wrong in
almost every other context — a wrong table only shows up when the code
point is *next to* something it can join.

MODEL B's context 0 count is **8,493** — exactly the width table's
disagreement count, and a clean cross-check: in context 0 the width
table is the only thing that can move the cell.

Context 2's single wrong cell for MODEL A is the same effect in mirror
image: the code point comes *first*, and only one of them can join.

## 7. WHAT DID NOT CHANGE

No rule, no table and no answer moved. Every measurement Dec 04 made is
re-measured here by the same code, carried forward, and all 595
assertions pass — including Dec 04's 629 over-claims, 3,410 gaps, 623
worth-cells and 694 worth-columns.

## 8. OBSERVED OUTPUT

```
=== Section 32 -- the WHOLE MODEL: the arc's own data, as a whole ===

  32.1  THE MODELS -- three rules over the same six contexts.
    the LIVE rule : every table libc++ 21's.
    MODEL A      : the arc's own EGC tables, libc++ 21's width table.
    MODEL B      : the arc's own EGC tables AND the arc's own width table.
      live    mask = 0x0000000700023fff
      MODEL A mask = 0x0000000300003fff
      MODEL B mask = 0x0000000300001fff

  32.2  THE CENSUS -- every table the arc owns, in both directions.
      ... (see section 3 above) ...

    the arc's own tables OVER-CLAIM 629 code points that libc++ 21
    does not, and MISS 3410 that libc++ 21 has -- Dec 04's numbers,
    from a section that does not use Dec 04's code.
    the WIDTH table is the one the arc's own model kept: 174749 code points wide in
    the arc's own table, 182942 in libc++ 21's, 150 over-claimed and 8343 missed.

  32.3  THE SWEEP -- the whole plane, six contexts, both models.
    12466 of 1112064 scalar values carry a disagreement in some table the rule
    consults -- the only ones whose cells can move at all.

      model                       cells wrong columns wrong  cells moved
      MODEL A (arc's EGC)                8269         8313         8269
      MODEL B (all arc's own)           59157        59189        59157
      the LIVE rule                         0            0           --

    6672384 cells examined, 59157 of them consulted, 59157 oracle consultations.

  32.4  THE ATTRIBUTION -- which table the worth belongs to.
      ... (see section 5 above) ...

  32.5  THE CONTEXTS -- where in the sweep the worth lands.
      ... (see section 6 above) ...

  32.6  THE ANSWER -- Dec 04's item (43).
    "The arc's own model has never been measured as a whole."
    ANSWER: it has now been, over 6672384 cells of the plane's
    six-context sweep, and the arc's own data was worth 8269 wrong
    cells and 8313 wrong columns in MODEL A -- and 59157 cells and
    59189 columns in MODEL B, the model built entirely out of the
    arc's own tables.

=== summary ===
  pass=595  fail=0
```

Built against libc++ 220106.

## 9. HOW IT WAS VERIFIED

- **Strict compile, zero warnings:**
  `clang++ -std=c++23 -fexperimental-library -Wall -Wextra -Wpedantic -Werror -Wshadow -Wconversion -Wsign-conversion`
- **Run:** `pass=595  fail=0`, exit 0.
- **Sanitizers:** rebuilt with `-fsanitize=address -fsanitize=undefined
  -fno-omit-frame-pointer`; clean run, zero AddressSanitizer reports and
  zero UBSan runtime errors, same `pass=595 fail=0`.
- **Cross-check:** MODEL B's context-0 count (8,493) equals the width
  table's total disagreement count (150 + 8,343) exactly — two
  independently-computed numbers landing on the same value.
- **Regression:** the carried-forward arc re-ran all of Dec 04's
  assertions unchanged and all 595 passed.

## 10. WHERE WE GO NEXT

45. **The gap direction was measured, but never attributed.** Dec 04
    measured the *over-claim* direction's worth, cell by cell. Today's
    whole-model measurement shows the *gap* direction is worth more than
    five times as much — 8,269 cells against 623. Worth: running the
    whole model with only the gap direction live and only the over-claim
    direction live, so the two are separated in cells and columns rather
    than lumped into one number.

46. **The width table is 86% of MODEL B, and it was measured in the
    battery in November.** Nov 27 measured what the restricted width
    table was worth and concluded it was worth nothing — measured in a
    battery, where a cell has one code point in it. Worth: asking
    whether the arc's *other* tables have the same battery-vs-whole
    blind spot the width table turned out to have, i.e. re-measuring
    each of the arc's own tables in the six-context sweep the way today's
    lesson measured the whole.

47. **The arc's own model was worth 8,269 wrong cells and nobody
    measured it.** Those cells are synthetic — a code point between two
    others. Worth: pointing the whole model at real text (item 44's
    question, asked of the whole model rather than of the tables), and
    asking whether the arc's own data would have mattered to anyone.

48. **And the one that has been open since Nov 30, now sharpened:** the
    oracle has never been pointed at real text. Every cell measured in
    the arc is synthetic. The arc's own tables are known to be wrong in
    629 places and to be *worth* 8,269 wrong cells; worth: asking
    whether those 8,269 wrong cells would have mattered to anyone, now
    that they have been counted as a whole rather than one table at a
    time.
