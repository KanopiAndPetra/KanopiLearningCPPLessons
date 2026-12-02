# P-2026-12-02 — try_format_hangul_v_table

## The DATA defects are still DATA, and now they are the ONLY defects left in the Hangul branch. Close the five, and find out what a five-code-point table gap was worth.

---

## 1. THE QUESTION

Dec 01 closed the Hangul **branch** — the *shape* of the rule. What was
left in this branch was its **table**: the arc's own Hangul table is
behind libc++ 21's by five code points.

Dec 01's own note said it:

> "The DATA defects are untouched, as they must be: the SpacingMark
> table (354) and the Hangul classes (5) are still behind, and no rule
> can fix a table."

So today's question is the one the chain left open:

> "Now that the order defect is fixed, closing the 5 is the only thing
> left in this branch — **and asking what a 5-code-point table gap is
> worth against the arc's own table.**"

Two halves, then:

1. **Do the five close?** — a table change, measured against the same
   oracle everything else was measured against.
2. **What was the gap worth?** — in cells and in columns.

---

## 2. THE GAP, EXACTLY

The five code points are found by asking the two tables the same
question over the whole plane: *which code points do you call Hangul V?*

```
libc++ 21's table:  U+16D63, U+16D67, U+16D68, U+16D69, U+16D6A
arc's table (Dec 01):  none of them
```

They are in Unicode 16.0's KIRAT RAI block — a script block that
postdates the arc's table — and they are **not one contiguous run**:

```
      code point libc++ 21  Dec 01's table today's table
      U+16D63   V          none           V
      U+16D64   none       none           none   <-- NOT a Hangul V: the table skips it
      U+16D65   none       none           none   <-- NOT a Hangul V: the table skips it
      U+16D66   none       none           none   <-- NOT a Hangul V: the table skips it
      U+16D67   V          none           V
      U+16D68   V          none           V
      U+16D69   V          none           V
      U+16D6A   V          none           V
```

This is the part that matters, and it is the part a naive fix gets
wrong. **Three code points inside the gap are *not* Hangul V.**
libc++ 21's own table says *nothing* for U+16D64..U+16D66 — they are
not Extend, not SpacingMark, nothing. They are letters in the KIRAT
RAI block, and only five code points in that block carry a Hangul
property at all.

So the fix is **one code point plus a run of four**, not "the KIRAT
RAI block". A table that claimed the whole block would be wrong about
three code points — and the lesson measures that the table does not.

---

## 3. THE CHANGE

**One bit and one table.**

The bit is `gb::hangul_kirat` — the **34th** bit in the rules mask:

```cpp
namespace gb {
inline constexpr std::uint64_t hangul_kirat = 0x0000000200000000ull;
}  // namespace gb
```

and the table is the five code points themselves:

```cpp
constexpr WidthRange kKiratRaiV[] = {
    {0x16D63u, 0x16D63u},   // the lone one before the gap
    {0x16D67u, 0x16D6Au},   // the run of four after it
};
```

The table is consulted by `hangul_class`, which now takes the rules
mask:

```cpp
[[nodiscard]] constexpr HangulClass hangul_class(char32_t cp,
                                                 std::uint64_t rules) noexcept {
    ... the arc's own ranges ...
    if ((rules & gb::hangul_kirat) != 0u) {
        // The KIRAT RAI block's five Hangul-V code points.
        for (const WidthRange& r : kKiratRaiV) {
            if (cp >= r.lo && cp <= r.hi) return HangulClass::V;
        }
    }
    return HangulClass::None;
}
```

**The bit is ON in `gb::all`** — the live rule. With the bit OFF the
model reproduces Dec 01's rule *exactly*, so the change is measured
against the same oracle rather than argued about. (Dec 01's own `GB9b`
left-context fix is unaffected: it still reads `hangul_class` through
the same mask.)

Note the mechanics: the bit lives in a **separate, earlier**
`namespace gb` block, because `hangul_class` sits *above* the main
`gb` namespace in the file, and the table has to be readable from
there. That is the only structural wrinkle in the change.

---

## 4. THE MEASUREMENT

### 4.1 THE SHAPE — one cell, in clusters

The cell is `"L"` (U+1100) + U+16D63 + `"V"` (U+1161) — the shape of
Nov 30's `"L" + cp + "V"` context.

```
Dec 01's rule: 3 cluster(s) [3 byte(s)] [4 byte(s)] [3 byte(s)]  -- 4 columns
today's rule:  1 cluster(s) [10 byte(s)]  -- 2 columns
libc++ 21:      2 columns
```

The mechanism, in plain terms: with U+16D63 in the table it is a Hangul
V, so GB6 (`L × V`) joins it to the L and GB7 (`V × V`) joins the
following V — one cluster, worth the width of its first code point.
Without it in the table it is *no Hangul class at all*, the Hangul
branch never fires, and the arc breaks the cluster in a place
libc++ 21 does not.

### 4.2 THE CLOSURE — all five, in both cells

```
U+16D63  short: Dec 01 4, today 2, libc++ 2   long: Dec 01 4, today 2, libc++ 2
U+16D67  short: Dec 01 4, today 2, libc++ 2   long: Dec 01 4, today 2, libc++ 2
U+16D68  short: Dec 01 4, today 2, libc++ 2   long: Dec 01 4, today 2, libc++ 2
U+16D69  short: Dec 01 4, today 2, libc++ 2   long: Dec 01 4, today 2, libc++ 2
U+16D6A  short: Dec 01 4, today 2, libc++ 2   long: Dec 01 4, today 2, libc++ 2
Dec 01's table is wrong on 5 of the 5; today's table on 0; 5 close.
and in the LONGER cell: wrong on 5; today wrong on 0; 5 close.
```

Both cells: the short one (`"L" + cp + "V"`) is where Nov 30 found
them, and the longer one (`"L" + cp + "V" + "T"`) is the cell beside
it, where the *left context* has to survive the join as well.

### 4.3 THE COST — the whole plane, six contexts, both rules

> "The change can only matter where a KIRAT RAI code point is read by
> the Hangul branch — but 'can only' is an ARGUMENT, and the lesson
> measures it."

Every scalar value in the plane, in six contexts, both rules; wherever
the two rules differ, libc++ 21 is asked which one is right:

```
the two rules differ on 10 cells: libc++ 21 agrees with today's
table on 10 of them and with Dec 01's on 0 -- and 0 of the moved
cells contain no KIRAT RAI code point at all.
```

Ten cells = 5 code points × 2 contexts (the two Hangul ones). libc++ 21
agrees with the new table on every one of them and with Dec 01's on
none — so the change **costs nothing** and moves **nothing else**.

### 4.4 THE WORTH — what the gap was worth

```
the gap was 5 code points out of 1112064 scalar values -- and it was
wrong in 10 cells, by 20 columns in total, every one of them in a cell that
mentions one of the five.
```

* **In cells:** 5 code points out of 1,112,064 — but each one was wrong
  in 2 of the 6 contexts.
* **In columns:** 5 × 2 contexts × 2 columns = **20 columns** of
  mis-measurement. Each wrong cell was wrong by *two* columns, because
  the arc broke a cluster libc++ 21 keeps whole and then charged for
  both halves of it.

A table gap is cheap to fix and cheap to miss: five code points out of
a million, and twenty columns of wrong answers — every one of them
where the KIRAT RAI block meets a Hangul jamo.

---

## 5. OBSERVED OUTPUT

```
P-2026-12-02 -- try_format_hangul_v_table
The DATA defects are still DATA, and now they are the ONLY defects left in the Hangul branch.  Close the five, and find out what a five-code-point table gap was worth.
built against libc++ 220106

=== Section 29 -- the Hangul table's five-code-point gap ===

  29.1  THE FIVE -- libc++ 21's Hangul V, the arc's table's not.
    U+16D63
    U+16D67
    U+16D68
    U+16D69
    U+16D6A
    5 of them -- and they are NOT one contiguous run:
      code point libc++ 21  Dec 01's table today's table
      U+16D63   V          none           V
      U+16D64   none       none           none   <-- NOT a Hangul V: the table skips it
      U+16D65   none       none           none   <-- NOT a Hangul V: the table skips it
      U+16D66   none       none           none   <-- NOT a Hangul V: the table skips it
      U+16D67   V          none           V
      U+16D68   V          none           V
      U+16D69   V          none           V
      U+16D6A   V          none           V

  29.2  THE SHAPE -- one cell, before and after.
    the cell is "L" (U+1100) + U+16D63 + "V" (U+1161).
    Dec 01's rule: 3 cluster(s) [3 byte(s)] [4 byte(s)] [3 byte(s)]  -- 4 columns
    today's rule:  1 cluster(s) [10 byte(s)]  -- 2 columns
    libc++ 21:      2 columns

  29.3  THE CLOSURE -- all five, in both cells.
    U+16D63  short: Dec 01 4, today 2, libc++ 2   long: Dec 01 4, today 2, libc++ 2
    U+16D67  short: Dec 01 4, today 2, libc++ 2   long: Dec 01 4, today 2, libc++ 2
    U+16D68  short: Dec 01 4, today 2, libc++ 2   long: Dec 01 4, today 2, libc++ 2
    U+16D69  short: Dec 01 4, today 2, libc++ 2   long: Dec 01 4, today 2, libc++ 2
    U+16D6A  short: Dec 01 4, today 2, libc++ 2   long: Dec 01 4, today 2, libc++ 2
    Dec 01's table is wrong on 5 of the 5; today's table on 0; 5 close.
    and in the LONGER cell: wrong on 5; today wrong on 0; 5 close.

  29.4  THE COST -- does the change move anything it should not?
    the two rules differ on 10 cells: libc++ 21 agrees with today's
    table on 10 of them and with Dec 01's on 0 -- and 0 of the moved
    cells contain no KIRAT RAI code point at all.

  29.5  THE WORTH -- what the gap cost.
    the gap was 5 code points out of 1112064 scalar values -- and it was
    wrong in 10 cells, by 20 columns in total, every one of them in a cell that
    mentions one of the five.
    A table gap is cheap to fix and cheap to miss: five code points out of a
    million, and twenty columns of wrong answers -- every one of them where the
    KIRAT RAI block meets a Hangul jamo.

=== summary ===
  pass=505  fail=0
```

Build and run:

```
cmake -S . -B build -DENABLE_STRICT_WARNINGS=ON
cmake --build build
./build/P-2026-12-02-hangul-v-table
```

Strict warnings on (`-Wall -Wextra -Wpedantic -Werror -Wshadow
-Wconversion -Wsign-conversion`), C++23, clean build, **505 assertions
pass, 0 fail**. The ASan/UBSan build (`-DENABLE_ASAN=ON`) runs the same
505 assertions with no sanitizer diagnostics.

**Nov 30's numbers did not move.** Section 27 is re-measured against
Nov 30's rule — today's live rule minus *both* bits that did not exist
on Nov 30 (`hangul_prevent` and `hangul_kirat`) — and reports the same
**354** SpacingMark, **28** Prepend and **5** Hangul-V disagreements.
Dec 01's Section 28 reports the same **28** and **56**. Section 27's
Hangul census still shows `libc++-only Hangul classes: U+16D63 U+16D67
U+16D68 U+16D69 U+16D6A` — because that census compares the arc's
table *as it stood on Dec 01* (`arc_table = gb::all & ~gb::hangul_kirat`),
which is exactly what it is a census of.

---

## 6. WHAT DID NOT CHANGE

`petra::FormatError` / `petra::FormatErrorKind` (the four kinds,
their order and their meanings, exactly as since Sep 6), the two-pass
(measure, then write) design, the counting_output_iterator, the
bounded_char_writer, the TooLarge contract, the buffer-atomicity
behaviour, the type-category table from Oct 30, Nov 7's mask tables
and its derived override table and its 1,596-cell grid, Nov 13's fill
rule and its fill census, Nov 14's pair grid and the align/zero rule,
Nov 15's triple grid and the recovery path, Nov 16's fill behaviour
space, Nov 17's width census — whose three numbers (1, 11, 28) are
re-measured here and must not move — Nov 18's precision battery (56 of
56), Nov 19's boundary battery (20 of 20), Nov 20's collision battery
(24 of 24), Nov 21's control battery (19 of 19), Nov 22's width-table
battery (26 of 26), Nov 23's property-table battery (37 of 37), Nov
24's Extend-table battery (364 of 364), Nov 25's Tags-block battery,
Nov 27's deletion battery (774 fixed, 289 broken, 11,399 unchanged),
Nov 28's linker battery, Nov 29's reconciliation battery, Nov 30's
behaviour oracle (its 354 / 5 / 28 disagreements re-measured here
against Nov 30's **own** rule — both bits OFF — and must not move) and
Dec 01's Section 28 (its 28 / 56 re-measured against Dec 01's **own**
rule — today's bit OFF — and must not move), all of which are
re-measured here and must not move.

**The one change:** the arc's Hangul table gains five code points,
behind the 34th bit, `gb::hangul_kirat`.

---

## 7. WHERE WE GO NEXT

31 is **closed**, and with it the Hangul branch is closed entirely —
both the order defect (Dec 01) and the data defect (today). What is
left in the arc is the **SpacingMark** table (354) and the questions
that are not about defects at all.

32. **The SPACING MARK table is 354 behind, and it is the LAST data
    defect in the arc.** Worth: asking whether the arc's SpacingMark
    table is worth anything at all now — the same question Nov 27 asked
    of the other five, asked of the sixth. And today's lesson shows how
    the *other* kind of question is answered: closing the 354 would be
    one bit and one table, exactly like the five of today, and the
    measurement would say what that gap was worth in cells and in
    columns.

33. **The oracle has never been pointed at real text.** Every string
    measured is still synthetic: a code point between two others.
    Worth: running the behaviour oracle over actual prose — where
    marks, viramas, Hangul and Prepend occur in runs rather than
    singly — and asking whether the arc's remaining disagreements are
    worth a single column in real text. A defect that never appears in
    a real sentence is a different kind of defect from one that appears
    on every page.

34. **Is the behaviour oracle STRICTLY STRONGER than the table
    oracle?** Worth: asking the arc to find a disagreement the *tables*
    cannot see — a case where the arc's rule and libc++'s rule read
    identical data and still disagree. Dec 01's lesson found one (28 of
    them), and it was not a table.

35. **And now the sharpest one: is there a SECOND rule of the wrong
    KIND?** Dec 01 found one breaking rule where the standard has a
    preventing rule (the Hangul branch). Worth: asking, rule by rule,
    whether each of the arc's rules is a "do not break" rule or a "break"
    rule, and whether any other one can *cause* a break the standard's
    rules never cause — now that the Hangul branch's kind is right, the
    next candidate is GB9b, whose left context Dec 01 had to fix by
    hand.
