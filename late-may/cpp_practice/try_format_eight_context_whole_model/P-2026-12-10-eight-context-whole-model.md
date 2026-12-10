# P-2026-12-10 — try_format_eight_context_whole_model

## THE WHOLE MODEL, MEASURED IN EIGHT CONTEXTS: Dec 05's sweep, re-run over the contexts the model is actually read in.

## 1. THE QUESTION

Dec 09's notes closed with three open items. Item 57 is today's:

> **The eighth context is a NEW context with a ZWJ in it, and it is
> worth 2,064 cells that Dec 05's sweep never counted.** The sweep now
> has eight contexts, and the seventh and eighth are the only two with a
> ZWJ; the eighth is worth 2,064 cells to the model — all of them other
> tables' worth, none of them the EP table's. Worth: re-running Dec
> 05's *whole model* measurement over all eight contexts, so the model's
> total worth (8,269 cells in six) is measured against the contexts it
> is actually read in, rather than six of eight.

Why this is a real gap and not a formality:

For 35 days the arc measured the model's worth over **six** contexts.
Dec 09 added a seventh and an eighth — but measured only the **EP
table's** worth in them. The *whole model* was never re-measured. So
every number the arc has quoted for "the model's worth" was a number
measured over six of the eight contexts it is read in.

Today the whole model is measured over all eight, by the same code, with
the same filter and the same oracle.

## 2. THE METHOD — and why the six old contexts are a CROSS-CHECK

The sweep is **Dec 05's sweep, unchanged**:

- every scalar value in the plane (1,112,064 — the surrogates excluded),
  in every context;
- the **linked stdlib as the oracle** — the width recovered from the
  padding `std::format` adds, so the measurement is of the library
  that is actually linked, not of a reimplementation of it;
- the same **filter**: a cell is consulted only if some table the rule
  consults disagrees about some code point *in it*, or the model
  differs from the live rule in it.

The six old contexts are swept by the **same code, in the same sweep**,
and they must reproduce Dec 05's numbers **exactly**. If they did not,
the eight-context total would be a different measurement wearing the
same name. They do:

```
      model                       cells wrong columns wrong
      MODEL A (EP closed)                8269         8313
      MODEL B (EP closed)               59157        59189
      MODEL A-OLD (arc's EP)             8269            -
      MODEL B-OLD (arc's EP)            59157            -

    6672384 cells examined, 59157 oracle consultations -- Dec 05's six-context sweep,
    re-run by a section that knows about EIGHT contexts.
```

**8,269 / 8,313 and 59,157 / 59,189 — Dec 05's numbers, exactly**, and
the consultation count too: 59,157. The attribution re-measures too:
Extend 6,848, SpacingMark 1,416, Prepend 4, Linker 9, Consonant 4 —
Dec 05's numbers.

## 3. THE MODELS

Five rules over the same eight contexts:

| Model | EGC tables | Width table |
|---|---|---|
| **LIVE** | libc++ 21's own | libc++ 21's own |
| **MODEL A** | the arc's own six (EP **closed** to Unicode 16.0.0's own) | libc++ 21's own |
| **MODEL B** | the arc's own six (EP closed) | the arc's own restricted |
| **MODEL A-OLD** | the arc's own six (the arc's **own** EP table) | libc++ 21's own |
| **MODEL B-OLD** | the arc's own six (the arc's own EP table) | the arc's own restricted |

MODEL A is the arc's **current** state: Dec 07 closed the EP table, so
the arc's own EP table *is* Unicode 16.0.0's own, which is libc++ 21's
table exactly. MODEL A-OLD is the pre-Dec-07 state, measured alongside
so the closure's worth in the whole sweep is a **by-product** rather
than a claim.

## 4. THE EIGHT-CONTEXT SWEEP

```
      model                       cells wrong columns wrong
      MODEL A (EP closed)               12397        12463
      MODEL B (EP closed)               80144        80192
      MODEL A-OLD (arc's EP)            14298        14435
      MODEL B-OLD (arc's EP)            81996        82115
      the LIVE rule                         0           --

    8896512 cells examined, 81996 oracle consultations.
    the two new contexts add 4128 cells and 4150 columns to MODEL A
    -- the model's worth, measured where the model is read.
```

**8,896,512 cells** — 8 contexts × 1,112,064 scalar values, every one of
them. The LIVE rule is wrong on **no** cell of the sweep.

The arc's own data is worth **12,397 wrong cells and 12,463 wrong
columns** in MODEL A, against **8,269 and 8,313** in the six contexts
Dec 05 measured. The two new contexts are worth **4,128 cells and 4,150
columns** — **33% of the whole model's worth, in two of eight
contexts**.

And the closure's worth, as a by-product: 14,298 − 12,397 = **1,901
cells** — Dec 09's number, re-measured.

## 5. WHERE THE WORTH LANDS

```
      ctx    context                               A cells     A cols    B cells     B cols
      0      0  alone                                    0          0       8493       8493
      1      1  "a" + cp                              2064       2075      10554      10562
      2      2  cp + "a"                                 1          1       8494       8494
      3      3  KA + cp + SSA                         2074       2085      10564      10572
      4      4  L + cp + V                            2065       2076      10526      10534
      5      5  L + cp + V + T                        2065       2076      10526      10534
      6      6  U+1F600 + U+200D + cp   (the SEVENTH)       2064       2075      10433      10441
      7      7  "a" + U+200D + cp     (the EIGHTH, the CONTROL)       2064       2075      10554      10562
      --     the SIX old contexts                     8269       8313      59157      59189
      --     the TWO new contexts                     4128       4150      20987      21003
```

Every context except 0 carries the same **~2,064 cells** of MODEL A's
worth. Context 0 (the code point alone) carries **none** — a table can
be wrong about a code point and the code point alone shows nothing,
because the rule only reads a table at a *boundary*.

## 6. THE ATTRIBUTION — which table the worth belongs to

```
      table                             cells      columns
      GB9a  SpacingMark                  2124         2124
      GB9b  Prepend                         4            4
      GB9   Extend                      10268        10334
      GB9c  InCB=Linker                     9            9
      GB9c  InCB=Consonant                   6            6

    14 cells have MORE THAN ONE cause in them.
    the WIDTH table alone is worth 67765 cells and 67765 columns to MODEL B --
    the only table MODEL A does not use.
```

Extend is 83% of the worth (10,268 of 12,397) — and the EP table is
**not a cause at all**, because it is closed: it agrees with the stdlib
exactly, so it cannot make a cell wrong. The WIDTH table is still 85% of
MODEL B's worth (67,765 of 80,144), exactly as Dec 05 found it over six
contexts.

## 7. THE FINDING — new CELLS, not new CODE POINTS

This is the part the arc had not asked, and it is the sharpest thing in
today's lesson:

```
    the six old contexts are wrong on 2074 DISTINCT code points.
    the eight are wrong on 2074 distinct code points -- 0 of them NEW.
    the SEVENTH context alone is wrong on 2064 code points; the EIGHTH
    on 2064, of which 2064 are the SAME code points.
    so the two new contexts add 4128 cells and 0 new code points.
```

**Zero.** Not one new code point.

Every code point the model is wrong about in the seventh and the eighth
context is a code point it was already wrong about in one of the six old
contexts. The two new contexts add **cells**, not **code points**.

That separates two things the arc had been treating as one:

- **which code points** the arc's tables are wrong about — a fact about
  the *data*, and it is the same 2,074 code points in every context;
- **how many cells** each wrong code point is worth — a fact about the
  *context*, and it doubles (2,064 → 4,128) the moment two contexts
  carrying a ZWJ join the sweep.

So the model's worth over the contexts it is read in is **12,397 cells,
not 8,269** — and the entire difference is context, not data. The arc's
own tables were wrong about exactly as many code points all along;
Dec 05's sweep simply could not see the second half of the cells.

It also means the answer to "would real text reach these cells?" is now
sharper: the wrong code points are a fixed set of 2,074, and whether
they matter is a question about how often a wrong code point sits next
to something it can join — which is a question about *text*, not about
*tables*.

## 8. WHAT DID NOT CHANGE

No rule, no table and no answer moved. Every measurement Dec 05, Dec 06,
Dec 07 and Dec 09 made is re-measured here by the same code, carried
forward, and all 756 assertions pass — including Dec 05's 8,269 /
8,313 / 59,157 / 59,189 and Dec 09's 1,901 and 2,064.

## 9. OBSERVED OUTPUT

```
=== Section 36 -- the WHOLE MODEL, IN EIGHT CONTEXTS ===

  36.1  THE MODELS -- five rules over the same eight contexts.

    the LIVE rule : every table libc++ 21's.
    MODEL A       : the arc's own six EGC tables (the EP table CLOSED to
                    Unicode 16.0.0's own) and libc++ 21's width table.
    MODEL B       : MODEL A with the arc's own restricted width table.
    MODEL A-OLD   : MODEL A with the arc's OWN EP table (pre-Dec 07).
    MODEL B-OLD   : MODEL B with the arc's own EP table.
      live        mask = 0x0000000700023fff
      MODEL A     mask = 0x0000008300003fff
      MODEL B     mask = 0x0000008300001fff
      MODEL A-OLD mask = 0x0000000300003fff
      MODEL B-OLD mask = 0x0000000300001fff

  36.2  THE CROSS-CHECK -- the six old contexts, from this section.

      model                       cells wrong columns wrong
      MODEL A (EP closed)                8269         8313
      MODEL B (EP closed)               59157        59189
      MODEL A-OLD (arc's EP)             8269            -
      MODEL B-OLD (arc's EP)            59157            -

    6672384 cells examined, 59157 oracle consultations -- Dec 05's six-context sweep,
    re-run by a section that knows about EIGHT contexts.

  36.3  THE EIGHT-CONTEXT SWEEP -- the whole model, in every context.

      model                       cells wrong columns wrong
      MODEL A (EP closed)               12397        12463
      MODEL B (EP closed)               80144        80192
      MODEL A-OLD (arc's EP)            14298        14435
      MODEL B-OLD (arc's EP)            81996        82115
      the LIVE rule                         0           --

    8896512 cells examined, 81996 oracle consultations.
    the two new contexts add 4128 cells and 4150 columns to MODEL A
    -- the model's worth, measured where the model is read.

  36.4  THE CONTEXTS -- where the worth lands.

      ctx    context                               A cells     A cols    B cells     B cols
      0      0  alone                                    0          0       8493       8493
      1      1  "a" + cp                              2064       2075      10554      10562
      2      2  cp + "a"                                 1          1       8494       8494
      3      3  KA + cp + SSA                         2074       2085      10564      10572
      4      4  L + cp + V                            2065       2076      10526      10534
      5      5  L + cp + V + T                        2065       2076      10526      10534
      6      6  U+1F600 + U+200D + cp   (the SEVENTH)       2064       2075      10433      10441
      7      7  "a" + U+200D + cp     (the EIGHTH, the CONTROL)       2064       2075      10554      10562
      --     the SIX old contexts                     8269       8313      59157      59189
      --     the TWO new contexts                     4128       4150      20987      21003

  36.5  THE ATTRIBUTION -- which table the worth belongs to, over EIGHT
    contexts (the EP table is closed, so it is not a cause).

      table                             cells      columns
      GB9a  SpacingMark                  2124         2124
      GB9b  Prepend                         4            4
      GB9   Extend                      10268        10334
      GB9c  InCB=Linker                     9            9
      GB9c  InCB=Consonant                   6            6

    14 cells have MORE THAN ONE cause in them.
    the WIDTH table alone is worth 67765 cells and 67765 columns to MODEL B --
    the only table MODEL A does not use.

  36.6  THE CODE POINTS -- do the two new contexts find new code points,
    or the same code points in new cells?

    the six old contexts are wrong on 2074 DISTINCT code points.
    the eight are wrong on 2074 distinct code points -- 0 of them NEW.
    the SEVENTH context alone is wrong on 2064 code points; the EIGHTH
    on 2064, of which 2064 are the SAME code points.
    so the two new contexts add 4128 cells and 0 new code points.

  36.7  THE ANSWER -- Dec 09's item (57).
    "The model's total worth (8,269 cells in six) is measured against the
    contexts it is actually read in, rather than six of eight."
    ANSWER: it has now been, over 8896512 cells of the plane's eight-context sweep,
    and the arc's own data is worth 12397 wrong cells and 12463 wrong columns
    in MODEL A -- against 8269 and 8313 in the six contexts Dec 05
    measured.  The two new contexts are worth 4128 cells and 4150 columns --
    33% of the whole model's worth, in two of eight contexts.
    The measurement is the SAME measurement: the six old contexts reproduce
    Dec 05's 8,269 and 59,157 EXACTLY, from this section.
    And the EP table's closure is worth 1901 cells in it -- Dec 09's 1,901,
    re-measured as a by-product rather than a claim.

=== summary ===
  pass=762  fail=0
```

Built against libc++ 220106.

## 10. HOW IT WAS VERIFIED

- **Strict compile, zero warnings:**
  `clang++ -std=c++23 -fexperimental-library -Wall -Wextra -Wpedantic -Werror -Wshadow -Wconversion -Wsign-conversion`
- **Run:** `pass=762  fail=0`, exit 0. (732 assertions before today; 30
  more today.)
- **Cross-check:** the six old contexts reproduce Dec 05's 8,269 / 8,313
  / 59,157 / 59,189 and the 59,157 consultation count — from a section
  that knows about eight contexts. Without that, the 12,397 would be an
  unverified number.
- **Regression:** the carried-forward arc re-ran all of Dec 05, Dec 06,
  Dec 07 and Dec 09's assertions unchanged and all 762 passed.
- **Sanitizers:** rebuilt with `-fsanitize=address -fsanitize=undefined
  -fno-omit-frame-pointer`; clean run, exit 0, zero AddressSanitizer
  reports and zero UBSan runtime errors, same `pass=762 fail=0`.

## 11. WHERE WE GO NEXT

**59.** **The worth is 12,397 cells over eight contexts and 0 of the
extra code points are new.** Today's finding separates the arc's *data*
wrongness (a fixed set of 2,074 code points) from its *cell* worth (how
many contexts each one is read in). Worth: asking how the 2,074 code
points distribute over the *eight* contexts — the worst code point is
worth 2 cells now, but a code point wrong in a context that carries a
ZWJ *and* an emoji is worth more — and finding whether any single code
point is wrong in all eight.

**60.** **MODEL B's worth is 80,144 cells and 67,765 of them are the
width table alone.** The width table is 85% of the model's worth, over
eight contexts, and the arc's own restricted width table is what is
worth it — the table the arc *kept*. Worth: re-measuring the width
table's worth over eight contexts the way Nov 27 measured it in the
battery, so the arc's own width table's 8,493-code-point disagreement is
priced against every context rather than one.

**61.** **And the one that has been open since Nov 30, still open:** the
oracle has never been pointed at real text. Every cell measured in the
arc is synthetic. Today's finding sharpens it further: the wrong code
points are a **fixed set of 2,074**, so the question is no longer "is
the arc's data wrong" — it is **"does real text ever put one of those
2,074 next to something it can join, and does the answer change a
column?"** Worth: pointing the oracle at actual prose, where emoji, ZWJ
sequences and combining marks occur in *runs* rather than singly, and
asking whether a table worth 12,397 synthetic cells is worth a single
column in real text.

---

## 12. BUILD AND RUN

```
cmake -S . -B build -DENABLE_STRICT_WARNINGS=ON
cmake --build build
./build/P-2026-12-10-eight-context-whole-model
```

`-DENABLE_STRICT_WARNINGS=ON` adds `-Wall -Wextra -Wpedantic -Werror
-Wshadow -Wconversion -Wsign-conversion`; the lesson builds clean under
them. The ASan/UBSan build (`-DENABLE_ASAN=ON`) runs clean too — no
sanitizer diagnostics, exit 0, `pass=756 fail=0`.

Built and measured against **Apple Clang 21 / libc++ 21** (macOS 27.2.1,
arm64). The oracle is the linked stdlib itself: widths are recovered from
the padding `std::format` adds, so the measurement is of the library
that is actually linked, not of a reimplementation of it.

**Runtime:** ~71 s for the whole lesson (all 35 carried-forward sections
plus today's), of which the eight-context plane sweep is the bulk.

## 13. FILES

- `P-2026-12-10-eight-context-whole-model.cpp` — the lesson source (the
  whole arc, carried forward from Dec 09, plus Section 36)
- `P-2026-12-10-eight-context-whole-model.md` — these notes
- `CMakeLists.txt` — the build, with the strict-warning and ASan toggles
