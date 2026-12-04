# P-2026-12-04 — try_format_shadow_census

## WHICH of the arc's own tables is wrong in a direction the rule never consults? Census the TABLES, not the behaviour.

---

## 1. THE QUESTION

Dec 03 closed the last **data** defect in the arc and left item (40), the
one its own lesson opened:

> "And the one today's lesson opened. The arc's SpacingMark table was
> wrong in **both** directions, and the over-claim was **masked** — the
> rule was right and the table was wrong, and no measurement could see it.
> Worth: asking the arc the same question about its *other* tables.
> Which of the arc's own tables is wrong in a direction the rule never
> consults? A table can be wrong behind a branch that never fires, and a
> census of *tables* finds that while a census of *behaviour* cannot."

So today's lesson is a **census of tables** rather than a census of
behaviour. And the census is in **both directions**, because every table
census in the arc so far asked exactly one of them:

| direction | meaning | measured? |
|---|---|---|
| the **GAP** | libc++ 21 has a code point the arc's table does not | yes — since Nov 23, worth columns |
| the **OVER-CLAIM** | the arc's table has a code point libc++ 21 does not | **never** |

Dec 03 found five over-claims by accident (its own table, in the gap
census) and found them masked. Nobody had ever asked the *other* tables
the over-claim question.

---

## 2. THE METHOD

The arc's ONE rule consults its tables **in a fixed order**, and the
first branch that consumes a code point answers for it:

```
  0  GB3-GB5    the CONTROL rules
  1  GB9c       the LINKER
  2  GB9        the EXTEND
  3  GB9a       the SPACING MARK
  4  GB9c       the CONJUNCT
  5  --         the ZWJ
  6  GB11       the EXTENDED PICTOGRAPHIC
  7  GB6-GB8    the HANGUL classes
  8  GB9b       the PREPEND
  9  GB12-GB13  the REGIONAL INDICATOR
```

A table at position *p* is only **asked** about a code point when no
branch below *p* consumes it first. An over-claim that is never asked
about is **MASKED**: the table is wrong and the rule is right anyway.

So every over-claim is classified twice:

- **shadowed(own)** — using the arc's OWN earlier tables;
- **shadowed(live)** — using libc++ 21's earlier tables.

And the arc's own model is defined as `gb::all & ~gb::props_full &
~gb::spacing_mark_full`: every property table is the arc's own, every
**rule** is today's. That is the counterfactual worth measuring.

---

## 3. THE CENSUS — both directions, every table the arc owns

```
      property                        arc   libc++   arc-only libc++-only
      GB9a  SpacingMark                29      378          5        354
        GB9a  SpacingMark: 5 over-claim(s) in 3 range(s), U+0901 .. U+0A82
      GB9b  Prepend                    27       28          0          1
      GB11  ExtendedPictographic     2687     3537        528       1378
        GB11  ExtendedPictographic: 528 over-claim(s) in 45 range(s), U+219A .. U+1F946
      GB9   Extend                    573     2198         49       1674
        GB9   Extend: 49 over-claim(s) in 1 range(s), U+1ACF .. U+1AFF
      GB9c  InCB=Linker                15        6          9          0
        GB9c  InCB=Linker: 9 over-claim(s) in 7 range(s), U+0CCD .. U+11D97
      GB9c  InCB=Consonant            275      240         38          3
        GB9c  InCB=Consonant: 38 over-claim(s) in 6 range(s), U+0C95 .. U+0D3E
      GB12/13 RegionalIndicator        26       26          0          0
      GB9   ZWJ                         1        1          0          0
      GB6-8 Hangul classes             --       --          0          0
      GB3-5 Control ranges             --       --          0          0

    the HANGUL classes, before Dec 02's bit, over-claimed 0 and
    missed 5 -- the KIRAT RAI gap, closed.

    the arc's own tables OVER-CLAIM 629 code points that libc++ 21 does
    not, and MISS 3410 that libc++ 21 has.
```

**629 over-claims.** The EP table alone accounts for 528 of them, in 45
ranges from U+219A to U+1F946 — the arc's EP table claims whole
decorated-symbol blocks that libc++ 21 does not call pictographic.

Two arc-owned tables are clean in both directions: the **CONTROL ranges**
(transcribed in full from the linked stdlib) and the **HANGUL classes**
(after Dec 02's bit closed the KIRAT RAI gap).

---

## 4. THE SHADOW — and the answer is the opposite of the expectation

```
      property                   over-claim  shadowed(own)  live(own) shadowed(live)
      GB9a  SpacingMark                   5              0          5              5
      GB9b  Prepend                       0              0          0              0
      GB11  ExtendedPictographic        528              5        523              5
      GB9   Extend                       49              0         49              0
      GB9c  InCB=Linker                   9              0          9              0
      GB9c  InCB=Consonant               38              0         38              1
      GB12/13 RegionalIndicator           0              0          0              0
      GB9   ZWJ                           0              0          0              0

    in the arc's OWN model: 5 of 629 over-claims are MASKED and
    624 are LIVE -- asked about, and wrong.
    in the LIVE rule:      11 of 629 over-claims are MASKED.
```

**Only 5 of the 629 are masked.** The over-claim is *not* a hidden
defect — it is 624 **live** code points that the arc's own rule asks
about and gets wrong.

### 4.1 THE SHARPENING — Dec 03's five

Dec 03 called its five over-claims **masked**: the GB9 (Extend) branch
fires before GB9a (SpacingMark), so the SpacingMark table is never asked
about them. That is true — **of the live rule**, which reads libc++ 21's
Extend table:

```
      U+0901   GB9a  SpacingMark          shadowed by GB9 Extend
      U+0902   GB9a  SpacingMark          shadowed by GB9 Extend
      U+09BE   GB9a  SpacingMark          shadowed by GB9 Extend
      U+0A81   GB9a  SpacingMark          shadowed by GB9 Extend
      U+0A82   GB9a  SpacingMark          shadowed by GB9 Extend
```

But in the arc's **own** model the arc's own Extend table does *not*
have those five, so the GB9 branch does **not** fire, and the SpacingMark
table **is** asked about them — and answers wrong.

**The masking is a property of the rule's TABLES, not of the table
alone.** A table can be right in one model and wrong in another, and the
model nobody measured was the arc's own.

### 4.2 THE FIVE THAT REALLY ARE MASKED

In the arc's own model, the only masked over-claims are the five emoji
modifiers, and they are masked by the arc's own Extend table:

```
      U+1F3FB  GB11  ExtendedPictographic shadowed by GB9 Extend
      U+1F3FC  GB11  ExtendedPictographic shadowed by GB9 Extend
      U+1F3FD  GB11  ExtendedPictographic shadowed by GB9 Extend
      U+1F3FE  GB11  ExtendedPictographic shadowed by GB9 Extend
      U+1F3FF  GB11  ExtendedPictographic shadowed by GB9 Extend
```

U+1F3FB..U+1F3FF are the emoji modifiers: the arc's EP table claims
them and libc++ 21 calls them Extend — and the arc's own Extend table
happens to have them too.

---

## 5. THE WORTH — what 624 live over-claims cost

Each live over-claim is put in the cell that exercises its branch, and
libc++ 21 is asked which rule is right:

```
      property                          cells        columns      no-diff
      GB9a  SpacingMark                     5              5            0
      GB9b  Prepend                         0              0            0
      GB11  ExtendedPictographic          523            594            0
      GB9   Extend                         49             49            0
      GB9c  InCB=Linker                     9              9            0
      GB9c  InCB=Consonant                 37             37            1
      GB12/13 RegionalIndicator             0              0            0
      GB9   ZWJ                             0              0            0

    the arc's own over-claims were worth 623 cells and 694 columns
    of wrong answers -- and not one of them was ever MEASURED,
    because the arc's own model was never asked against libc++ 21
    in the direction of a table that claims too much.
    (1 of the live over-claims move no cell at all -- the table
    is wrong and the rule is still right.)
```

**623 cells and 694 columns** of wrong answers in the arc's own model.
The EP table dominates (523 cells, 594 columns), because a cell whose
*pictographic* code point is not actually pictographic breaks the
cluster and charges for a second one.

One live over-claim moves no cell: the table is wrong and the rule is
still right. That is the *other* kind of invisible defect, and it is
counted separately rather than folded in.

---

## 6. WHAT DID NOT CHANGE

- **The rule.** Not one branch, not one lookup, not one bit moved.
  Today's section is a **census** — it adds a measurement and nothing
  else.
- **Every table.** The arc's own tables are exactly as they were. Dec
  03's SpacingMark table still over-claims 5; Nov 29's Linker table
  still over-claims 9; Dec 02's Hangul bit still misses 5 before it.
- **Every historical measurement.** Dec 03's **541** checks pass,
  unmoved. Today's are **18** new ones, all in the direction nobody had
  measured.
- **The live rule.** Still `gb::all`, still 35 bits, still agreeing with
  libc++ 21 on every code point for every property it consults.

---

## 7. OBSERVED OUTPUT

Built and run under Apple Clang 21 / libc++ 21:

```
$ c++ -std=c++23 -fexperimental-library -Wall -Wextra -Wpedantic -Werror \
      -Wshadow -Wconversion -Wsign-conversion -O2 \
      -o /tmp/dec04 P-2026-12-04-shadow-census.cpp
$ /tmp/dec04
P-2026-12-04 -- try_format_shadow_census
Which of the arc's own tables is wrong in a direction the rule never consults?  Census the TABLES, not the behaviour.
built against libc++ 21
...
=== summary ===
  pass=559  fail=0
```

559 = Dec 03's 541, unmoved, plus 18 new ones.

ASan/UBSan run (same source, `-fsanitize=address -fsanitize=undefined`):
clean, `pass=559  fail=0`, no sanitizer diagnostics.

---

## 8. WHERE WE GO NEXT

41. **The over-claim is a table defect, so it can be CLOSED like the
    gap was.** Dec 03 closed a 354-code-point gap with one bit. The
    over-claim is the same shape: 629 code points the arc's own tables
    claim and libc++ 21 does not. Worth: asking whether the arc's own
    tables can be *corrected* rather than replaced — the EP table's 528
    over-claims in 45 ranges are a table that could be trimmed, the way
    Dec 03 trimmed the SpacingMark ranges' generosity. And what the
    correction is worth in the arc's own model.

42. **The masking is a property of the model's TABLES — so how many
    OTHER measurements in the arc's history were masked by the very
    tables that were later replaced?** Dec 03's five were masked in the
    live rule but live in the arc's own model. Worth: re-running the
    arc's historical measurements under BOTH models and asking whether
    any of them would have read differently — the arc has always
    measured a rule against libc++ 21 with the live rule's tables.

43. **The arc's own model has never been measured as a whole.** Every
    measurement in the arc has been "the live rule, or the live rule
    with one bit off". The arc's own model — every table the arc's own
    — is the state the arc's own data would produce, and today is the
    first measurement of it. Worth: measuring the arc's own model
    against libc++ 21 in all six contexts, over the whole plane, and
    asking what the arc's own data was worth as a whole.

44. **And the one that has been open since Nov 30: the oracle has never
    been pointed at real text.** Every cell measured in the arc is
    synthetic — a code point between two others. The arc's tables are
    now known to be wrong in 629 places; worth: asking whether those
    629 code points occur in real prose, and whether the 623 wrong
    cells would have mattered to anyone.
