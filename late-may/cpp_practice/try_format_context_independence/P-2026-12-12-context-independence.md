# P-2026-12-12 — `try_format_context_independence`

## ARE THE EIGHT CONTEXTS INDEPENDENT? Dec 11's "one fact eight times" suspicion, measured.

**Standard:** C++23 · **Files:** `P-2026-12-12-context-independence.cpp`, `CMakeLists.txt`
**Build:** `cmake -S . -B build -DENABLE_STRICT_WARNINGS=ON && cmake --build build`
**Run:** `./build/P-2026-12-12-context-independence` — **804 checks, 0 failures**

---

## 1. THE QUESTION

Dec 11 closed its "Where we go next" with four open items. Item (62) is today's:

> **62.** **The 2,064 are all Extend.** The dominant class is one body of
> Extend characters, wrong in the same six contexts, and the cause is always
> GB9 — the Extend branch of the ONE rule. *Today's finding also shows the
> model's worth is not spread across the plane: it is one table's worth, in
> one rule's branch, repeated across six contexts.* Worth: asking whether
> the six contexts are independent at all — whether the model is wrong about
> the same 2,064 code points *because* it consults one table the same way in
> all of them, which would mean the eight-context sweep has been measuring
> one fact eight times, and the "33% of the worth in two new contexts"
> figure from Dec 10 would be a statement about contexts rather than about
> the model.

Three things are being asked, and they are three different questions:

1. **The redundancy.** How much of the eight contexts' information is
   duplicated? If the contexts are independent, a code point wrong in
   context 1 tells you nothing about context 3.
2. **The structure.** *Which* context discovers a given code point? If
   contexts 4, 5, 6 and 7 never discover anything the others missed, they
   are repeats.
3. **The cause.** Is the redundancy *caused* by one table consulted the
   same way everywhere — as the item predicts — or is it a coincidence of
   the scaffold?

The way to answer all three at once is to stop counting cells and start
counting **information**. Each context's verdict — "the model is wrong about
this code point here" — is a **binary random variable** over the code point
plane. Eight of them. The question "are the contexts independent?" then has
a standard, unambiguous meaning, and the standard's instrument is the
**mutual information**.

## 2. THE METHOD — the same sweep, with the whole plane kept

Nothing about the measurement changed. Dec 11's eight-context sweep is
re-run verbatim: the same filter (a cell is consulted only if some table
the rule consults disagrees about some code point in it), the same oracle
(the linked stdlib, with the width recovered from the padding `std::format`
adds), the same five models, the same eight contexts.

What is new is **one extra piece of state, carried through the sweep
unchanged** — and it is the piece Dec 11 threw away:

```cpp
// The SIGNATURE of EVERY code point -- one bit per context, set when
// MODEL A is wrong about that code point in that context.  Dec 11 kept
// this only for the WRONG code points; today it is kept for all
// 1,112,064 of them, because the joint distribution over the plane is
// the subject.
std::vector<std::uint8_t> sig(0x110000u, 0u);
```

Dec 11's census looked at the *support* of that distribution — which
signatures occur. Today's lesson looks at the *whole* distribution, and then
asks what the eight bits mean statistically.

The six old contexts remain a **cross-check**: they must reproduce Dec 05's
8,269 cells and 8,313 columns, from a section counting information rather
than cells. They do.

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

    8896512 cells examined, 81996 oracle consultations, over a plane of
    1112064 code points.
```

## 3. THE JOINT DISTRIBUTION — 256 possible signatures, four of them inhabited

There are 2⁸ = 256 possible 8-bit verdict vectors. Over a plane of 1,112,064
code points, **four** of them are ever inhabited:

```
      sig    contexts wrong      code points     probability
      0x00  (none -- the model is right in all eight)      1109990   0.99813500
      0x08  3                             9   0.00000809
      0x3C  2, 3, 4, 5                    1   0.00000090
      0xFA  1, 3, 4, 5, 6, 7           2064   0.00185601
```

**252 of the 256 cells carry nothing at all.** The eight contexts do not
spread their verdicts over the plane — they concentrate almost everything
into one signature (0xFA, the 2,064 Extend code points) and two tiny
exceptions.

## 4. THE MARGINALS AND THE TOTAL CORRELATION

Each context on its own is worth a very small amount of information: the
model is wrong about ~0.19% of the plane in each of the six big contexts.

```
      ctx    P(model wrong)        H(X_k), bits     share of the 8 cells
      0              0.00000000         0.000000               0.00%
      1              0.00185601         0.019516              16.65%
      2              0.00000090         0.000019               0.01%
      3              0.00186500         0.019597              16.73%
      4              0.00185691         0.019524              16.66%
      5              0.00185691         0.019524              16.66%
      6              0.00185601         0.019516              16.65%
      7              0.00185601         0.019516              16.65%

    the sum of the marginal entropies: 0.117212 bits.
    the JOINT entropy of all eight together: 0.019684 bits.
    the TOTAL CORRELATION (sum of the parts minus the whole): 0.097528 bits.
```

**The total correlation is the headline.** It is the sum of the eight
individual entropies minus the entropy of all eight together, and it is
**exactly zero if and only if the eight variables are independent**. Here it
is 0.097528 bits out of a possible 0.117212 — **83.2% of what eight
independent contexts would have carried is not carried at all.**

Read that the other way round, and it is the sharpest statement available:
**the eight contexts together know only 0.0197 bits — about one-sixth of
what a single context's 0.0195 bits would suggest.** Six of the eight are
near-copies of one another.

## 5. THE MUTUAL INFORMATION — the same thing, pairwise

Mutual information `I(X_i; X_j) = H(X_i) + H(X_j) − H(X_i, X_j)` is the
standard measure of how much one context's verdict tells you about
another's. As a share of the *smaller* context's entropy, 100% means "the
two carry exactly the same information":

```
           0        1        2        3        4        5        6        7
      0    n/a      n/a      n/a      n/a      n/a      n/a      n/a      n/a
      1    n/a  100.000    0.012   99.579   99.943   99.943  100.000  100.000
      2    n/a    0.012  100.000   42.118   42.147   42.147    0.012    0.012
      3    n/a   99.579   42.118  100.000   99.615   99.615   99.579   99.579
      4    n/a   99.943   42.147   99.615  100.000  100.000   99.943   99.943
      5    n/a   99.943   42.147   99.615  100.000  100.000   99.943   99.943
      6    n/a  100.000    0.012   99.579   99.943   99.943  100.000  100.000
      7    n/a  100.000    0.012   99.579   99.943   99.943  100.000  100.000
```

Contexts 1, 6 and 7 are **100.000%** redundant with each other — bit for
bit, they carry identical information. Contexts 4 and 5 are 100% redundant
*with each other*, and 99.94% with 1/6/7. Context 2 is the outlier: it
shares only 0.012% with context 1, because it is the one context whose
single wrong code point (the Prepend) is not in the big class.

## 6. THE INCREMENTAL INFORMATION — what each context is actually worth

The leave-one-out measure asks: if you drop one context, what do the other
seven *not* know? The answer is `H(all 8) − H(the other 7)`.

```
      ctx   H(all 8) - H(the other 7), bits    share of that context's own H
      0               0.00000000                0.000%
      1               0.00000000                0.000%
      2               0.00000000                0.000%
      3               0.00014855                0.758%
      4               0.00000000                0.000%
      5               0.00000000                0.000%
      6               0.00000000                0.000%
      7               0.00000000                0.000%
```

**Seven of the eight contexts add exactly nothing.** Only context 3 — the
Indic scaffold, `KA + cp + SSA` — carries information the others do not,
and even it contributes only 0.758% of its own entropy. Context 3 is the
only context that is not a repeat.

## 7. THE CONTAINMENT — which context DISCOVERS what

The set version of the same fact. For each wrong code point, take the
*first* context in which it is wrong — the context that discovers it:

```
      ctx    new code points
      0                 0
      1              2064
      2                 1
      3                 9
      4                 0
      5                 0
      6                 0
      7                 0
```

2,064 + 1 + 9 = 2,074 — every wrong code point, accounted for. And
**context 3's wrong-code-point set CONTAINS the wrong-code-point sets of
contexts 1, 2, 4, 5, 6 and 7**: every code point any of them catches, it
catches too.

So the eight contexts are not eight samples of the plane's wrongness. They
are **one body of 2,064 Extend code points, read six times, plus two small
exceptions.**

## 8. THE CAUSE — the counterfactual

Item (62) predicts the redundancy is *caused* by one table consulted the
same way in every context. That is a causal claim, so it gets a causal
test: **swap the arc's own Extend table for libc++ 21's — one table, one
bit (`gb::full_extend`) — and repeat the entire measurement.**

```
      ctx    context                       A cells  (fixed)   A cols  (fixed)
      0    cp alone                            0             0            0
      1    "a" + cp                         2064           354          354
      2    cp + "a"                            1             1            1
      3    KA + cp + SSA                    2074           364          364
      4    L + cp + V                       2065           355          355
      5    L + cp + V + T                   2065           355          355
      6    U+1F600 + U+200D + cp            2064           354          354
      7    "a" + U+200D + cp                2064           354          354
      --     all EIGHT                       12397          2137         2137

    the wrong code points: 2074 with the arc's own Extend table, 364 with
    libc++ 21's.  The TOTAL CORRELATION: 0.097528 bits -> 0.020763 bits.
```

**One table, one bit: the eight-context worth falls from 12,397 cells to
2,137 — an 82% fall — and the total correlation falls from 0.0975 bits to
0.0208, a 79% fall.** The redundancy was that table's.

But the item's prediction was slightly too strong, and the measurement says
so. The 2,064-code-point class **shrinks to 354, it does not vanish.** The
Extend table was 83% of that class's cause; the rest is other tables'. The
residual is named, code point by code point:

```
    the 364 code points STILL wrong after the Extend table is corrected,
    by the table that still disagrees about them:

      GB9a  SpacingMark                       354 code points
      GB9b  Prepend                             1 code points
      GB9   Extend                              8 code points
      GB9c  InCB=Linker                         9 code points
```

**The SpacingMark table is the residual** — 354 code points, the same 354
Dec 03 found and closed for the *spacing mark* branch, now visible from the
other side of the swap. So the corrected Extend table does not remove the
redundancy; it *relocates* it onto the SpacingMark table, which is consulted
the same way in the same six contexts.

## 9. WHAT TODAY'S NUMBERS ARE

| | Dec 11's census | today's independence test |
|---|---|---|
| wrong cells (8 contexts) | 12,397 | 12,397 (unchanged) |
| distinct wrong code points | 2,074 | 2,074 (unchanged) |
| signatures inhabited | 3 (of the wrong ones) | **4 (of all 256)** |
| sum of marginal entropies | — | 0.117212 bits |
| joint entropy | — | 0.019684 bits |
| **total correlation** | — | **0.097528 bits (83.2% redundant)** |
| contexts that discover something new | — | **3 of 8** (ctx 1, 2, 3) |
| after the Extend swap: worth | — | 2,137 cells (82% fall) |
| after the Extend swap: total correlation | — | 0.020763 bits (79% fall) |

## 10. WHAT DID NOT CHANGE

No rule and no table moved. Dec 05's 8,269 and Dec 10's 12,397 are
reproduced exactly, from a section whose subject is information rather than
code points. The 774 checks of Dec 11's program are still passing, plus 30
new ones.

## 11. BUILD AND RUN

```
cmake -S . -B build -DENABLE_STRICT_WARNINGS=ON
cmake --build build
./build/P-2026-12-12-context-independence
```

`ENABLE_STRICT_WARNINGS=ON` adds `-Wall -Wextra -Wpedantic -Werror
-Wshadow -Wconversion -Wsign-conversion`. The build is clean under all of
them, and the program finishes with **804 checks, 0 failures**.

The ASan/UBSan build (`-DENABLE_ASAN=ON`) is also clean: no sanitizer
diagnostics, same 804/0.

## 12. WHERE WE GO NEXT

Item (62) is closed. The two items Dec 11 left open, the one this lesson's
own finding opens, and the one this lesson's own finding sharpens:

**60.** **MODEL B's worth is 80,144 cells and 67,765 of them are the
width table alone.** The width table is 85% of the model's worth, over
eight contexts, and the arc's own restricted width table is what is worth
it. Worth: re-measuring the width table's worth over the eight contexts
the way Nov 27 measured it in the battery, so the arc's own width table's
8,493-code-point disagreement is priced against every context rather than
one. *Today's instrument is exactly the one for this: once every code
point carries a signature, a restricted table's disagreement can be priced
per context directly.*

**61.** **And the one that has been open since Nov 30, still open: the
oracle has never been pointed at real text.** Every cell measured in the
arc is synthetic. Worth: pointing the oracle at actual prose, where emoji,
ZWJ sequences and combining marks occur in *runs* rather than singly, and
asking whether a table worth 12,397 synthetic cells is worth a single
column in real text. **Today's finding sharpens this: the redundancy means
12,397 is not a worth at all — it is one fact read six times. What real
text needs is not more contexts but *different* ones.**

**64. (NEW, from today's finding.) The redundancy is NOT spread across the
plane — it is one table's worth, read six times.** The eight contexts have
an effective information content of 0.0197 bits, not 0.1172. *Worth:
asking what the arc's worth figures have been counting this whole time.*
Dec 04's "the value of a restricted table", Nov 27's battery and Dec 10's
eight-context sweep all report **cells**, and a cell count cannot tell a
repeat from a discovery. **The remedy is to report every sweep's worth as
a COUNT OF DISTINCT CODE POINTS DISCOVERED, not as a cell count** — and
then to report the marginal, so a reader can see what each new context
added. Today's 2,064 / 1 / 9 is the shape such a table would take.

**65. (NEW, from today's finding.) The counterfactual works, and it
locates the cause: correcting ONE table moves 82% of the worth.**
Swapping the Extend table for libc++ 21's took 12,397 cells to 2,137 and
the total correlation from 0.0975 bits to 0.0208 — and left 354 code
points whose cause is the **SpacingMark** table, the same 354 Dec 03
closed. *Worth: running the counterfactual for EVERY table in the mask,
one at a time, and asking whether the arc's own tables are worth ranking
by how much redundancy they create.* That is a table-level version of
Dec 04's census of tables, measured in bits rather than cells.

---

## 13. THE ARC SO FAR

- Nov 22 — the WIDTH TABLE
- Nov 23 — the PROPERTY TABLES
- Nov 27 — the VALUE OF A RESTRICTED TABLE
- Nov 30 — THE BEHAVIOUR ORACLE
- Dec 01 — the ORDER DEFECT, FIXED
- Dec 02 — the Hangul table's five-code-point gap, closed
- Dec 03 — the SpacingMark table's 354-code-point gap, closed
- Dec 04 — THE CENSUS OF TABLES, in the other direction
- Dec 05 — THE WHOLE MODEL, measured as a whole
- Dec 06 — the TWO DIRECTIONS, separated
- Dec 07 — the EP TABLE'S GAP, closed
- Dec 09 — THE SEVENTH CONTEXT
- Dec 10 — THE WHOLE MODEL, IN EIGHT CONTEXTS
- Dec 11 — THE CODE POINTS, OVER EIGHT CONTEXTS
- **Dec 12 — ARE THE EIGHT CONTEXTS INDEPENDENT?**
