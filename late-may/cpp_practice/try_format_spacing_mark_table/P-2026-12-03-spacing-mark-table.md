# P-2026-12-03 — try_format_spacing_mark_table

## The SPACING MARK table is the LAST data defect in the arc. Close the 354, and find out what a 354-code-point table gap was worth.

---

## 1. THE QUESTION

Dec 02 closed the last data defect in the **Hangul branch**. What was
left in the arc was the **SpacingMark table** — and the chain's next
steps said it plainly:

> "The SPACING MARK table is 354 behind, and it is the **LAST data
> defect in the arc**. Worth: asking whether the arc's SpacingMark
> table is worth anything at all now — the same question Nov 27 asked
> of the other five, asked of the sixth. And today's lesson shows how
> the *other* kind of question is answered: closing the 354 would be
> one bit and one table, exactly like the five of today, and the
> measurement would say what that gap was worth in cells and in
> columns."

So today's question has two halves, and they are the two halves of
every lesson in this arc:

1. **Do the 354 close?** — a table change, measured against the same
   oracle everything else is measured against.
2. **What was the gap worth?** — in cells and in columns.

And there is a third half that only shows up once you go looking for
it, and it is the one I did not expect:

3. **What else was the arc's table wrong about?** — and the answer is
   that the arc's SpacingMark table was wrong in **both directions**.

---

## 2. THE GAP, EXACTLY

The arc's own SpacingMark table had **29 code points**. libc++ 21's
table has **378**. The census over the whole code point space
(1,114,112 scalar values) found the disagreement in both directions:

```
                    agree   arc-only   libc++-only
GB9a  SpacingMark  1113753          5            354
```

**354 code points libc++ 21 calls SpacingMark and the arc's table did
not.** And **5 code points the arc's table called SpacingMark and
libc++ 21 does not.**

The gap is not one contiguous run — it is **143 ranges**, from
**U+0ABE** (GUJARATI VOWEL SIGN AA) to **U+16F87**:

```
  U+0ABE .. U+0AC0     U+0AC9 .. U+0AC9     U+0ACB .. U+0ACC
  U+0B02 .. U+0B03     U+0B40 .. U+0B40     U+0B47 .. U+0B48
  U+0B4B .. U+0B4C     U+0BBF .. U+0BBF     ...
  ... 135 more ranges ...
  U+16F51 .. U+16F87
```

### 2.1 THE OVER-CLAIM — the five

The five the arc's table claimed and libc++ 21 does not:

```
  U+0901   the arc's table says SpacingMark; libc++ 21 says Extend
  U+0902   the arc's table says SpacingMark; libc++ 21 says Extend
  U+09BE   the arc's table says SpacingMark; libc++ 21 says Extend
  U+0A81   the arc's table says SpacingMark; libc++ 21 says Extend
  U+0A82   the arc's table says SpacingMark; libc++ 21 says Extend
```

**All five are Extend in libc++ 21** — not SpacingMark at all.

Why does the arc's table have them? Because the arc's table is written
in *ranges*, and the ranges are a little too generous at the bottom
end. `{0x0901u, 0x0903u}` is "Devanagari candrabindu .. visarga" — but
U+0901 and U+0902 are Extend; only U+0903 is a SpacingMark. The same
happens at U+09BE and at U+0A81/U+0A82.

### 2.2 THE MASKING — why the over-claim never showed up

Here is the part worth stopping on.

The arc's rule consults **GB9 (Extend)** *before* **GB9a
(SpacingMark)**:

```cpp
// GB9: an Extend joins the preceding cluster.
if (extend_is(cp.value, rules)) { ... }

// GB9a: a SpacingMark joins the preceding cluster too.
if ((rules & gb::gb9a) != 0u && spacing_mark_is(cp.value, rules)) { ... }
```

And libc++ 21's **own** Extend table (which the arc already reads in
full, behind `gb::props_full`) says all five of the over-claimed code
points are Extend.

So the arc's rule **never reaches** its own SpacingMark table for any
of the five. The Extend branch fires first, joins them, and the
SpacingMark branch is never asked.

**The rule was RIGHT and the table was WRONG** — for the same reason,
in the same way, that a table can be wrong in a direction no
measurement can see. This is the sharpest form the arc's "masked
defect" idea has taken: not a rule that is right for the wrong reason,
but a **table** that is wrong for a reason the rule never consults.

The measurement confirms it: `extend_is(cp, gb::all)` is true for all
five. The over-claim is **masked**.

That is why Dec 02's census could report `arc-only 5` and still call
the class "DATA" and not "ORDER": the data is wrong, and fixing the
data is what makes the arc's table *libc++ 21's table* rather than
merely "right by accident".

---

## 3. THE CHANGE

**One bit.** `gb::spacing_mark_full` — the 35th bit in the mask — and
one new lookup, following the exact pattern of the five property
lookups the arc already had:

```cpp
// libc++ 21's SpacingMark set, read out of its own table.
[[nodiscard]] constexpr bool full_spacing_mark(char32_t cp) noexcept {
    return egc_property(cp) == EgcProp::spacing_mark;
}

// Which table is in use for the SPACING MARK property?
[[nodiscard]] constexpr bool spacing_mark_is(char32_t cp,
                                             std::uint64_t rules) noexcept {
    if ((rules & gb::spacing_mark_full) != 0u) {
        return full_spacing_mark(cp);
    }
    return is_spacing_mark(cp);
}
```

The bit is **ON in `gb::all`** — the live rule. **With the bit OFF the
model reproduces Dec 02's rule EXACTLY**, so the change is *measured*
against the same oracle rather than argued about. That is the rule the
whole arc has followed since Nov 27, and it is why the historical
sections in this file could be re-expressed with `~gb::spacing_mark_full`
switched on and every one of their numbers stayed put.

Note that the bit is **its own**, not part of `gb::props_full`. The
SpacingMark table was never one of the five properties `props_full`
switches — it was the arc's own table, behind **no bit at all**. Giving
it a bit of its own is what makes "the live rule" and "the arc's own
historical table" two things you can ask about separately.

---

## 4. THE MEASUREMENT

### 4.1 THE SHAPE — one cell, before and after

The cell is `"a"` + **U+0ABE** (GUJARATI VOWEL SIGN AA), the first code
point of the gap.

```
Dec 02's rule: 2 cluster(s) [1 byte(s)] [3 byte(s)]  -- 2 columns
today's rule:  1 cluster(s) [4 byte(s)]               -- 1 columns
libc++ 21:      1 columns
```

Dec 02's rule **broke** the cluster: the arc's table did not have
U+0ABE, so GB9a did not fire, so the spacing mark started a cluster of
its own and was charged for separately. Today's table makes it one
cluster, and the cluster is worth the width of its **first** code point
— the `"a"`.

**The arc was over-charging the cell by one column.**

### 4.2 THE CLOSURE — all 354, in both cells

| cell | Dec 02 wrong on | today wrong on | closed |
|---|---|---|---|
| `"a"` + cp | 354 | 0 | **354** |
| `"ka"` + cp + `"ssa"` | 354 | 0 | **354** |

All 354 close, in the short cell Nov 30 found the class in and in the
longer cell beside it.

### 4.3 THE COST — the whole plane, six contexts, both rules

"Only spacing marks can move" is an **argument**. The lesson measures
it: every scalar value in the plane, in six contexts, both rules, and
wherever the two rules differ, libc++ 21 is asked which one is right.

```
the two rules differ on 1416 cells: libc++ 21 agrees with today's
table on 1416 of them and with Dec 02's on 0 -- and 0 of the moved
cells contain a code point libc++ 21 does NOT call a SpacingMark.
```

And the per-context breakdown says something the total alone does not:

```
  cp alone                        0 cell(s) moved
  "a" + cp                      354 cell(s) moved
  cp + "a"                        0 cell(s) moved
  "ka" + cp + "ssa"             354 cell(s) moved
  "L" + cp + "V"                354 cell(s) moved
  "L" + cp + "V" + "T"          354 cell(s) moved
```

**The two contexts where the code point comes FIRST move nothing.** The
reason is the rule itself: GB9a joins the **preceding** cluster, and
there is none to join. A SpacingMark at the start of a string is the
first code point of its own cluster either way.

So the change moved **1,416 cells** — 354 code points in exactly four
of the six contexts — and:

- libc++ 21 agrees with **today's** table on **all 1,416**;
- libc++ 21 agrees with **Dec 02's** table on **none** of them;
- **0** of the moved cells contain a code point libc++ 21 does not
  call a SpacingMark.

**The change costs nothing.** It is a pure fix.

### 4.4 THE WORTH — what a 354-code-point table gap cost

```
the gap was 354 code points out of 1114112 scalar values -- and it was
wrong in 1416 cells, by 1416 columns in total, every one of them in a cell
that mentions one of the 354.
```

1,416 columns of wrong answers — **one column per moved cell**, because
the error is always the same shape: the arc broke a cluster libc++ 21
keeps whole, and charged for the two halves of it.

A table gap is cheap to fix and cheap to miss: 354 code points out of
a million, and 1,416 columns of wrong answers, every one of them where
a SpacingMark meets a letter.

### 4.5 THE CENSUS — the last one

This is the measurement the whole arc has been building toward, and it
is the reason today matters.

The arc's live rule consults **eight** properties. The census asks
one question: does the arc's **live** rule agree with libc++ 21's own
table, on every code point in the plane, for every property it
consults?

```
  property                     disagreements
  GB9a  SpacingMark                       0
  GB6-8 Hangul classes                    0
  GB3-5 Control ranges                    0
  GB9   Extend                            0
  GB9b  Prepend                           0
  GB9c  InCB=Consonant                    0
  GB9c  InCB=Linker                       0
  GB11  ExtendedPictographic              0

  0 disagreements in total -- across eight properties and 1114112 code points.
```

**Zero.** After today, every property the arc's rule consults is
libc++ 21's own table, read from libc++ 21's own data, and the arc's
live rule agrees with libc++ 21 **on every code point in the plane**.

For the record, this is what that required:

| property | source | status |
|---|---|---|
| GB9a SpacingMark | libc++ 21's table | **today** — was the arc's own, 354 behind |
| GB6-8 Hangul | arc's own table + Dec 02's bit | Dec 02 — was 5 behind |
| GB3-5 Control | transcribed in full from the linked stdlib | already exact |
| GB9 Extend | libc++ 21's table (`props_full`) | Nov 23 |
| GB9b Prepend | libc++ 21's table (`props_full`) | Nov 23 |
| GB9c Consonant | libc++ 21's table (`props_full`) | Nov 23 |
| GB9c Linker | libc++ 21's table (`props_full`) | Nov 23 |
| GB11 ExtPict | libc++ 21's table (`props_full`) | Nov 23 |

---

## 5. OBSERVED OUTPUT

Built and run under Apple Clang 21 / libc++ 21:

```
$ c++ -std=c++23 -fexperimental-library -Wall -Wextra -Wpedantic -Werror \
      -Wshadow -Wconversion -Wsign-conversion -O2 \
      -o /tmp/cxx_dec03 P-2026-12-03-spacing-mark-table.cpp
$ /tmp/cxx_dec03
P-2026-12-03 -- try_format_spacing_mark_table
The SPACING MARK table is the LAST data defect in the arc.  Close the 354, and find out what a 354-code-point table gap was worth.
built against libc++ 21
...
=== summary ===
  pass=541  fail=0
```

Dec 02's file passes **505** checks. Today's passes **541** — the same
505, unmoved, plus **36** new ones.

The 505 is the load-bearing number: **every historical measurement in
this file was re-expressed with `~gb::spacing_mark_full` and not one of
them moved.** The arc's rule bit by bit, table by table, is the same
rule it was on Dec 02 — except for the one bit.

ASan/UBSan run (same source, `-fsanitize=address -fsanitize=undefined`):
clean, `pass=541  fail=0`, no sanitizer diagnostics.

Section 30's output, verbatim:

```
=== Section 30 -- the SpacingMark table, the LAST data defect ===

  30.1  THE GAP -- the arc's table against libc++ 21's, over the plane.
    libc++ 21 calls SpacingMark:      378 code points
    the arc's own table:              29 code points
    libc++-only -- THE GAP:            354 code points
    arc-only -- THE OVER-CLAIM:        5 code points
    the gap is 143 ranges, from U+0ABE to U+16F87:
      U+0ABE .. U+0AC0
      U+0AC9 .. U+0AC9
      U+0ACB .. U+0ACC
      U+0B02 .. U+0B03
      U+0B40 .. U+0B40
      U+0B47 .. U+0B48
      U+0B4B .. U+0B4C
      U+0BBF .. U+0BBF
      ... 135 more ranges
      U+16F51 .. U+16F87

    the OVER-CLAIM -- what libc++ 21 calls each of the 5:
      U+0901   the arc's table says SpacingMark; libc++ 21 says Extend
      U+0902   the arc's table says SpacingMark; libc++ 21 says Extend
      U+09BE   the arc's table says SpacingMark; libc++ 21 says Extend
      U+0A81   the arc's table says SpacingMark; libc++ 21 says Extend
      U+0A82   the arc's table says SpacingMark; libc++ 21 says Extend
    all 5 of them are EXTEND in libc++ 21.

  30.2  THE MASKING -- the over-claim, and why it never showed.
    the GB9 (Extend) branch is consulted BEFORE the GB9a (SpacingMark)
    branch, and libc++ 21 calls all 5 of them Extend -- so the arc's own
    SpacingMark table is never asked about them.

  30.3  THE SHAPE -- one cell, before and after.
    the cell is "a" + U+0ABE (GUJARATI VOWEL SIGN AA), and libc++ 21 calls
    it a SpacingMark.
    Dec 02's rule: 2 cluster(s) [1 byte(s)] [3 byte(s)]  -- 2 columns
    today's rule:  1 cluster(s) [4 byte(s)]  -- 1 columns
    libc++ 21:      1 columns

  30.4  THE CLOSURE -- all 354, in both cells.
    short cell  ("a" + cp):         Dec 02 wrong on 354; today wrong on 0; 354 close.
    long cell   ("ka" + cp + "ssa"):   Dec 02 wrong on 354; today wrong on 0; 354 close.

  30.5  THE COST -- does the change move anything it should not?
    the two rules differ on 1416 cells: libc++ 21 agrees with today's
    table on 1416 of them and with Dec 02's on 0 -- and 0 of the moved
    cells contain a code point libc++ 21 does NOT call a SpacingMark.

    which contexts moved:
      cp alone                        0 cell(s) moved
      "a" + cp                      354 cell(s) moved
      cp + "a"                        0 cell(s) moved
      "ka" + cp + "ssa"             354 cell(s) moved
      "L" + cp + "V"                354 cell(s) moved
      "L" + cp + "V" + "T"          354 cell(s) moved
    the two contexts where the code point comes FIRST move nothing:
    GB9a joins the PRECEDING cluster, and there is none to join.

  30.6  THE WORTH -- what the gap cost.
    the gap was 354 code points out of 1114112 scalar values -- and it was
    wrong in 1416 cells, by 1416 columns in total, every one of them in a cell
    that mentions one of the 354.
    A table gap is cheap to fix and cheap to miss: 354 code points out of a
    million, and 1416 columns of wrong answers -- every one of them where a
    SpacingMark meets a letter.

  30.7  THE CENSUS -- the arc's LIVE rule against libc++ 21's own table,
    over the whole code point space, for every property it consults.

      property                     disagreements
      GB9a  SpacingMark                       0
      GB6-8 Hangul classes                    0
      GB3-5 Control ranges                    0
      GB9   Extend                            0
      GB9b  Prepend                           0
      GB9c  InCB=Consonant                    0
      GB9c  InCB=Linker                       0
      GB11  ExtendedPictographic              0

    0 disagreements in total -- across eight properties and 1114112 code points.
```

---

## 6. WHAT DID NOT CHANGE

- **The rule.** GB9a is still "a SpacingMark joins the preceding
  cluster, and breaks the conjunct's left context". Only the *table
  the branch reads* changed.
- **Every other property.** The five `props_full` lookups, the
  Hangul classes, the Control ranges — untouched, and still libc++ 21's
  own data.
- **Every historical measurement.** All **505** of Dec 02's checks
  pass, unmoved. The historical rules were re-expressed with
  `~gb::spacing_mark_full` switched on:
  - Sections 27, 28, 29 (Nov 30's rule, Dec 01's rule, Dec 02's rule);
  - Sections 21, 22, 23, 25, 26 (the "arc's restricted tables" model);
  - the deletion battery's six per-table masks in Section 24.
- **The width table, the format machinery, the two-pass design, the
  `FormatError` kinds** — all of it, exactly as it was.
- **The bit count.** The mask was already 64 bits wide (Dec 01 needed
  the 33rd, Dec 02 the 34th). Today's is the **35th**, so the mask did
  not have to grow again.

---

## 7. WHERE WE GO NEXT

The arc's **DATA** defects are now **closed**. Every table the arc's
live rule consults is libc++ 21's own table, and the census over all
1,114,112 code points reports **zero** disagreements for all eight
properties. What is left in the arc is the questions that are not
about defects at all.

36. **The arc is now a CLONE of libc++ 21's tables — so is it still
    the arc's OWN rule?** Worth: asking the sharpest question the arc
    can now ask. The rule is libc++ 21's *tables* and libc++ 21's
    *behaviour*, but the ORDER in which the arc consults them is still
    the arc's own. Dec 01 already found one place where the order was
    wrong (the Hangul branch). Worth: asking whether the arc's rule
    can now be *simplified* into libc++ 21's own rule — or whether
    there is a difference in order that no table comparison can see.

37. **The oracle has never been pointed at real text.** Every string
    measured is still synthetic: a code point between two others.
    Worth: running the behaviour oracle over actual prose — where
    marks, viramas, Hangul and Prepend occur in runs rather than
    singly — and asking whether the arc's remaining disagreements are
    worth a single column in real text.

38. **Is the behaviour oracle STRICTLY STRONGER than the table
    oracle?** Worth: asking the arc to find a disagreement the *tables*
    cannot see — a case where the arc's rule and libc++'s rule read
    identical data and still disagree. Dec 01 found one (28 of them),
    and it was not a table.

39. **And now the sharpest one: is there a SECOND rule of the wrong
    KIND?** Dec 01 found one breaking rule where the standard has a
    preventing rule (the Hangul branch). Worth: asking, rule by rule,
    whether each of the arc's rules is a "do not break" rule or a
    "break" rule, and whether any other one can *cause* a break the
    standard's rules never cause — now that the Hangul branch's kind is
    right, the next candidate is GB9b, whose left context Dec 01 had to
    fix by hand.

40. **And the one today's lesson opened.** The arc's SpacingMark
    table was wrong in **both** directions, and the over-claim was
    **masked** — the rule was right and the table was wrong, and no
    measurement could see it. Worth: asking the arc the same question
    about its *other* tables. Which of the arc's own tables is wrong
    in a direction the rule never consults? A table can be wrong
    behind a branch that never fires, and a census of *tables* finds
    that while a census of *behaviour* cannot.
