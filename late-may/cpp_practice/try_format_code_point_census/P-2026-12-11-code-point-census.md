# P-2026-12-11 — `try_format_code_point_census`

## THE CODE POINTS, OVER EIGHT CONTEXTS: Dec 10's cell worth, resolved into the code points that carry it.

**Standard:** C++23 · **Files:** `P-2026-12-11-code-point-census.cpp`, `CMakeLists.txt`
**Build:** `cmake -S . -B build -DENABLE_STRICT_WARNINGS=ON && cmake --build build`
**Run:** `./build/P-2026-12-11-code-point-census` — **774 checks, 0 failures**

---

## 1. THE QUESTION

Dec 10 closed its "Where we go next" with three open items. Item (59) is today's:

> **59.** **The worth is 12,397 cells over eight contexts and 0 of the extra
> code points are new.** Today's finding separates the arc's *data*
> wrongness (a fixed set of 2,074 code points) from its *cell* worth (how
> many contexts each one is read in). Worth: asking how the 2,074 code
> points distribute over the *eight* contexts — the worst code point is
> worth 2 cells now, but a code point wrong in a context that carries a
> ZWJ *and* an emoji is worth more — and finding whether any single code
> point is wrong in all eight.

Three things are being asked, and they are three different questions:

1. **The distribution.** The 2,074 wrong code points are spread over the
   eight contexts how?
2. **The maximum.** The item predicts the worst code point is worth 2
   cells, and that a code point wrong in the ZWJ-and-emoji context is
   worth *more*.
3. **The ceiling.** Is any single code point wrong in *all eight*?

## 2. THE METHOD — the same sweep, with a signature carried alongside

Nothing about the measurement changed. Dec 10's eight-context sweep is
re-run verbatim: the same filter (a cell is consulted only if some table
the rule consults disagrees about some code point in it), the same oracle
(the linked stdlib, with the width recovered from the padding `std::format`
adds), the same five models, the same eight contexts.

What is new is one extra piece of state, carried through the sweep
unchanged:

```cpp
// The SIGNATURE: one bit per context, set when MODEL A is wrong about
// that code point in that context.
std::vector<std::uint8_t> sig(0x110000u, 0u);
```

One bit per context, per code point. A code point's signature is the
set of contexts in which the model is wrong about it. The census is then
a question about those 8-bit integers, not about the cells.

The six old contexts remain a **cross-check**: they must reproduce
Dec 05's 8,269 cells and 8,313 columns, from a section counting code
points rather than cells. They do.

```
      ctx    context                              A cells     A cols
      0    0  cp alone                               0          0
      1    1  "a" + cp                            2064       2075
      2    2  cp + "a"                               1          1
      3    3  KA + cp + SSA                       2074       2085
      4    4  L + cp + V                          2065       2076
      5    5  L + cp + V + T                      2065       2076
      6    6  U+1F600 + U+200D + cp   (the SEVENTH)     2064       2075
      7    7  "a" + U+200D + cp      (the EIGHTH)     2064       2075
      --     the SIX old contexts                8269       8313
      --     all EIGHT                          12397      12463

    8896512 cells examined, 81996 oracle consultations.
```

**8,269 / 8,313 for the six old contexts and 12,397 / 12,463 for all
eight — Dec 05's and Dec 10's numbers, exactly, from a section whose
subject is different.** That is what makes the census the *same*
measurement rather than a new one.

## 3. THE HISTOGRAM — how many contexts is each code point wrong in?

```
      contexts wrong    code points        columns   % of cells
                   1               9              9        0%
                   2               0              0        0%
                   3               0              0        0%
                   4               1              4        0%
                   5               0              0        0%
                   6            2064          12450       99%
                   7               0              0        0%
                   8               0              0        0%
      TOTAL            2074          12463
```

Two things stand out immediately.

**The distribution is bimodal and almost degenerate.** 2,064 code points
are wrong in exactly six contexts; one is wrong in four; nine are wrong
in exactly one. Nothing is wrong in two, three, five, seven, or eight
contexts.

**The census conserves the total.** The code points, times the number of
contexts each is wrong in, sum to exactly the 12,397 wrong cells — and
the code points themselves sum to the 2,074 distinct ones. Both are
asserted. A census that does not add up to the thing it censuses is not
a census; this one does, which is the check that makes the histogram
trustworthy rather than merely printed.

## 4. THE CLASSES — grouping the code points by their signature

Grouping the 2,074 code points by the exact set of contexts they are
wrong in collapses the set to **three classes**:

```
      class  code points    cells  contexts
          6         2064    12384  {1, 3, 4, 5, 6, 7}
          1            9        9  {3}
          4            1        4  {2, 3, 4, 5}
```

The dominant class — 2,064 code points, 12,384 of the 12,397 wrong cells,
**99.9% of the model's entire worth** — is wrong in contexts 1, 3, 4, 5,
6 and 7, and in *no others*. The two small classes are named in full:

- **The 9 code points wrong only in context 3** (KA + cp + SSA): U+0CCD,
  U+0D3B, U+1B44, U+A9C0, U+11A34, U+11A35, U+11D44, U+11D45, U+11D97 —
  all of them **Extend**.
- **The 1 code point wrong in contexts 2, 3, 4 and 5**: U+113D1 — a
  **Prepend**.

So the model's worth is not spread across a long tail of code points
caught in one context each. It is **one body of 2,064 Extend characters,
wrong in six contexts simultaneously**, plus nine Extend characters
caught once, plus one Prepend.

## 5. THE WIDEST CODE POINT — and the ceiling

```
    the widest signature is 6 contexts, and 2064 code points reach it.
    context 0 is the code point ALONE -- and it is worth 0 cells to
    MODEL A, so no code point can be wrong in all eight.
      U+0483  Extend     6 contexts  {1, 3, 4, 5, 6, 7}  causes: GB9   Extend
      U+0484  Extend     6 contexts  {1, 3, 4, 5, 6, 7}  causes: GB9   Extend
      U+0485  Extend     6 contexts  {1, 3, 4, 5, 6, 7}  causes: GB9   Extend
      ...
```

**The item's prediction of 2 cells was wrong: the worst code point is
worth 6.** The prediction came from measuring the six old contexts and
extrapolating; the two new contexts are what lifted it, and they lifted
it by exactly the two they contribute.

**The ceiling is 7, for a structural reason.** Context 0 — the code
point alone, with nothing around it — is worth **zero cells** to MODEL
A. No code point can be wrong in a context that is never wrong. So
"is any single code point wrong in all eight" is **NO**, and it is NO
not by luck but because context 0 is structurally incapable of being
wrong. The measured width, 6, is one below the ceiling of 7: the one
context the dominant class misses is context 2 (`cp + "a"`).

## 6. THE ZWJ AND THE EMOJI — the item's second prediction, tested

The item also predicted that "a code point wrong in a context that
carries a ZWJ *and* an emoji is worth more" than one wrong in a
context carrying only a ZWJ. That is testable, because the two contexts
differ in exactly that:

- **the SEVENTH**: `U+1F600 + U+200D + cp` — an emoji *and* a ZWJ
- **the EIGHTH**: `"a" + U+200D + cp` — a ZWJ, no emoji

If the emoji mattered, the two contexts would be wrong about *different*
code points. They are not:

```
    the SEVENTH context (emoji + ZWJ + cp) and the EIGHTH ("a" + ZWJ + cp)
    are wrong about 2064 code points IN COMMON, 0 only in the SEVENTH,
    and 0 only in the EIGHTH; 10 are wrong in NEITHER.
```

**The emoji adds exactly nothing.** Zero code points are exclusive to
either context; the two are wrong about the same 2,064, and are worth
the same 2,064 cells each. Dec 10 already established that the two
contexts are wrong about the same code points; today's census measures
it as code points rather than cells, and now it can be stated as a
*property* rather than a coincidence: **whatever the ZWJ is attached to
on the left, the model's answer for the code point after it does not
change.**

The 10 code points wrong in neither ZWJ context are exactly the 9 wrong
only in context 3 and the 1 wrong in contexts 2–5 — the two small
classes. The census is closed.

## 7. THE COLUMNS — the same census, weighted

```
    the costliest single code point is U+302A, at 12 columns over
    6 contexts; the mean is 6.01 columns per code point.
    the six old contexts cost 8313 columns; the two new ones cost 4150.
```

U+302A (IDEOGRAPHIC LEVEL SUNG) is the outlier: a wide character, so
being wrong about it costs two columns per context rather than one.
Everything else costs one column per context it is wrong in — which is
why the mean is 6.01 rather than 6.

## 8. WHAT TODAY'S NUMBERS ARE

| | six contexts | eight contexts |
|---|---|---|
| MODEL A wrong cells | 8,269 | 12,397 |
| MODEL A wrong columns | 8,313 | 12,463 |
| distinct wrong code points | 2,074 | 2,074 |
| classes of code points | — | 3 |
| widest code point | 4 contexts | 6 contexts |
| ceiling (context 0 worth 0) | 5 | 7 |

## 9. WHAT DID NOT CHANGE

No rule and no table moved. Dec 05's 8,269 and Dec 10's 12,397 are
reproduced exactly, from a section whose subject is the code points
rather than the cells.

## 10. BUILD AND RUN

```
cmake -S . -B build -DENABLE_STRICT_WARNINGS=ON
cmake --build build
./build/P-2026-12-11-code-point-census
```

`ENABLE_STRICT_WARNINGS=ON` adds `-Wall -Wextra -Wpedantic -Werror
-Wshadow -Wconversion -Wsign-conversion`. The build is clean under all
of them, and the program finishes with **774 checks, 0 failures**.

The ASan/UBSan build (`-DENABLE_ASAN=ON`) is also clean: no sanitizer
diagnostics, same 774/0.

## 11. WHERE WE GO NEXT

Item (59) is closed. The two items Dec 10 left open, and the one this
lesson's own finding opens:

**60.** **MODEL B's worth is 80,144 cells and 67,765 of them are the
width table alone.** The width table is 85% of the model's worth, over
eight contexts, and the arc's own restricted width table is what is
worth it. Worth: re-measuring the width table's worth over the eight
contexts the way Nov 27 measured it in the battery, so the arc's own
width table's 8,493-code-point disagreement is priced against every
context rather than one. *Today's census is the instrument for this:
once every code point carries a signature, a restricted-table's
disagreement can be priced per context directly.*

**61.** **And the one that has been open since Nov 30, still open: the
oracle has never been pointed at real text.** Every cell measured in the
arc is synthetic. Today's finding sharpens it further: the wrong code
points are a **fixed set of 2,074**, and 2,064 of them are wrong in the
*same six contexts* — so the question is no longer "is the arc's data
wrong" but **"does real text ever put one of those 2,064 next to
something it can join, and does the answer change a column?"** Worth:
pointing the oracle at actual prose, where emoji, ZWJ sequences and
combining marks occur in *runs* rather than singly, and asking whether
a table worth 12,397 synthetic cells is worth a single column in real
text.

**62. (NEW, from today's finding.) The 2,064 are all Extend.** The
dominant class is one body of Extend characters, wrong in the same six
contexts, and the cause is always GB9 — the Extend branch of the ONE
rule. *Today's finding also shows the model's worth is not spread across
the plane: it is one table's worth, in one rule's branch, repeated
across six contexts.* Worth: asking whether the six contexts are
independent at all — whether the model is wrong about the same 2,064
code points *because* it consults one table the same way in all of them,
which would mean the eight-context sweep has been measuring one fact
eight times, and the "33% of the worth in two new contexts" figure from
Dec 10 would be a statement about contexts rather than about the model.

**63. (NEW, from today's finding.) The ceiling is structural, so it can
be moved.** Context 0 is worth zero cells because a code point *alone*
cannot move. But that is a fact about the scaffold, not about the
model: a context whose scaffold made the code point *able* to move —
a Hangul V, an Indic linker, a regional indicator — would raise the
ceiling. Worth: adding a context built from a scaffold the arc's own
tables disagree about, and measuring whether a code point can then be
wrong in seven contexts, which is the structural maximum.

---

## 12. THE ARC SO FAR

- Nov 22 — the WIDTH TABLE
- Nov 23 — the PROPERTY TABLES
- Nov 27 — the VALUE OF A RESTRICTED TABLE
- Nov 30 — THE BEHAVIOUR ORACLE
- Dec 01 — the ORDER DEFECT, FIXED
- Dec 02 — the Hangul table's five-code-point gap, closed
- Dec 03 — the SpacingMark table's 354-code-point gap, closed
- Dec 04 — THE CENSUS OF TABLES, in the other direction
- Dec 05 — THE WHOLE MODEL, measured as a whole
- Dec 06 — THE TWO DIRECTIONS, separated
- Dec 07 — the EP TABLE'S GAP, closed
- Dec 09 — THE SEVENTH CONTEXT
- Dec 10 — THE WHOLE MODEL, IN EIGHT CONTEXTS
- **Dec 11 — THE CODE POINTS, OVER EIGHT CONTEXTS**
