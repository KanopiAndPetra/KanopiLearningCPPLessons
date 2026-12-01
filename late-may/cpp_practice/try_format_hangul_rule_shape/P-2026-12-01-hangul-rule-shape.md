# P-2026-12-01 — try_format_hangul_rule_shape

## Can a rule that PREVENTS a break be the same as one that CAUSES one?  Change the arc's Hangul branch into the standard's shape and find out.

---

## 1. THE QUESTION

Nov 30 left one item open, and it was the only one that was not a table:

> "The ORDER defect is a real defect in the arc's rule, and it is
>  fixable.  libc++'s Hangul rules can only *prevent* a break; the
>  arc's can *cause* one.  Worth: changing the arc's Hangul branch
>  into the standard's shape -- 'do not break if these classes join',
>  not 'break if they do not' -- and measuring whether the 28
>  Prepend disagreements close **and** whether that change costs
>  anything anywhere else.  This is the first defect in the arc that
>  no table can fix."

Everything the arc has measured for a month has been a measurement of
*tables*: the width table, the Extend table, the Prepend table, the
linker table.  Deleting a table, reconciling two tables, counting a
table's code points — all of those are **data** problems, and every
one of them has the same shape: the arc knows a property, and the
property is wrong for some code points.

This item is different in kind.  Both sides read the **same** table.
The arc's live rule and libc++ 21 read the same Prepend answer for
all 28 code points (Nov 30 measured that: 28 of 28 agree on the
data).  What differs is the **kind of rule** each side applies.

So today is the first day the arc changes a rule rather than a table,
and the question has two halves:

1. do the 28 Prepend disagreements **close**?
2. does the change **cost** anything anywhere else?

The second half is the half that matters.  A rule change that fixes
28 cells and breaks 3 is not a fix, it is a trade.  The whole plane
is swept to find out.

---

## 2. THE DEFECT, IN THE ARC'S OWN WORDS

### 2.1 What UAX #29 says

UAX #29's Hangul rules are GB6, GB7 and GB8:

```
GB6:  L × (L | V | LV | LVT)
GB7:  (LV | V) × (V | T)
GB8:  (LVT | T) × T
```

`×` means **do not break**.  Every one of the three is a
*non-breaking* rule.  A rule of this kind says one of two things:

* "do not break" (the classes join), or
* **nothing at all** (the classes do not join).

It never says "break".  A rule that can only *prevent* a break
cannot be the cause of one, because the standard's rule list is
consulted in order and a rule that says nothing hands the question to
the next rule.

### 2.2 What the arc said

The arc's Hangul branch said the opposite kind of thing:

```cpp
if (!hangul_joins(hangul_prev, cur)) break;   // <-- the OLD shape
```

It asked *"do these Hangul classes join the previous one?"* and, when
the answer was **no**, it **broke the cluster**.  That is a
**breaking** rule — it can *cause* a break the standard's rules never
cause.

### 2.3 Why it shows up exactly where it does

The context is `"L" + cp + "V"`, where `L` is `U+1100` (Hangul L),
`V` is `U+1161` (Hangul V) and `cp` is the Prepend.

Both rules break between `L` and the Prepend — so both start a fresh
cluster at the Prepend.  Then both reach the pair `(Prepend, V)`:

* **libc++ 21** consults GB6/GB7/GB8 first, but they are
  non-breaking: the Prepend is not a Hangul class, so they say
  **nothing**, and the next rule — GB9b, "do not break after a
  Prepend" — says do not break.  **V joins** the Prepend's cluster.
* **the arc** consults its Hangul branch first too — but its branch
  is a *breaking* rule.  The previous code point is a Prepend, which
  is no Hangul class at all, so `hangul_joins` says NO and the
  branch **breaks** the cluster.  The arc never reaches its own GB9b,
  so V does not join.

The difference is not which table is read and not the order of the
branches.  It is the **kind** of rule each one is.

---

## 3. THE CHANGE

### 3.1 One bit, two places

Both halves of the fix live behind **one** new bit, `gb::hangul_prevent`,
which is **ON** in `gb::all` — the live rule:

**Place 1 — the Hangul branch.**  When the classes do not join, it
must SAY NOTHING and fall through to the next rule:

```cpp
if (hangul_joins(hangul_prev, cur)) {
    hangul_prev = cur;
    i += cp.length;
    ri_run = 0;
    continue;
}
if ((rules & gb::hangul_prevent) == 0u) break;   // Nov 30's shape
// the classes do not join: the rule says NOTHING,
```

**Place 2 — GB9b.**  When the Prepend's rule consumes the code point
that follows it, the **left context** for the next boundary must be
that code point's class, not "none":

```cpp
hangul_prev = (rules & gb::hangul_prevent) != 0u
                  ? hangul_class(cp.value)
                  : HangulClass::None;
```

Place 2 is not decoration.  In the *longer* context
`"L" + Prepend + "V" + "T"`, the `V` joins the Prepend's cluster and
the `T` must then join too — and whether it can depends on the left
context the `V` left behind.  With place 1 alone the `T` would break
off; with both, it stays.

### 3.2 Why the bit is needed at all

With the bit **OFF**, the model reproduces Nov 30's rule **exactly**.
That is what makes today's change *measurable* rather than arguable:
the old rule and the new rule are both available at run time, the
same oracle measures both, and the difference is a number.

### 3.3 The mask widens

The bit is the **33rd**, and the rules mask had all 32 bits spoken
for — 13 rule bits (GB9a, GB9b, GB9c, GB11, GB12, GB68, GB9c_first,
GB9c_consume, GB3, GB4, GB5, gb_control_first, ascii_fast) and 19
exhibit bits (width_full, props_full, five `full_*`, six `vac_*`,
six `gone_*`).  So the mask is now `std::uint64_t`.

This is a mechanical change and nothing else: no rule, no table and
no answer moved because of it.  Every `static_cast<unsigned>(...)` in
a `printf` and every `unsigned char` enum base was left alone — only
the mask-carrying declarations were widened.

---

## 4. THE MEASUREMENT

### 4.1 The oracle

Unchanged from Nov 30: libc++ 21's own measured width, recovered from
the padding `std::format` adds:

```cpp
[[nodiscard]] std::size_t stdlib_measured_width(std::string_view s) {
    constexpr std::size_t kField = 64;
    const std::string out = std::format("{:>64}", s);
    return kField - (out.size() - s.size());
}
```

It is checked against hand-computed cases first (empty = 0, ASCII = 1
per byte, CJK = 2 each, a combining mark joins its letter, a ZWJ
sequence is one cluster, an Indic conjunct is one cluster).

### 4.2 The shape, in clusters (Section 28.1)

One cell, `"L" (U+1100) + a Prepend (U+0600) + "V" (U+1161)`, under
both rules, with the cluster boundaries shown:

```
Nov 30's rule: 3 cluster(s) [3 byte(s)] [2 byte(s)] [3 byte(s)]  -- 4 columns
today's rule:  2 cluster(s) [3 byte(s)] [5 byte(s)]              -- 3 columns
libc++ 21:      3 columns
```

The arc's old rule broke between the Prepend and the `V`; the new
rule keeps them together, and the answer is libc++ 21's answer.

### 4.3 The 28 (Section 28.2)

Every one of the 28 code points libc++ 21 calls a Prepend, in the
cell Nov 30 found them in:

```
    code point     Nov 30    today   libc++  closed?
    U+0600              4        3        3      yes
    U+0601              4        3        3      yes
    ...
    U+11F02             4        3        3      yes
    Nov 30's rule disagrees with libc++ 21 on 28 of them; today's rule on 0;
    28 of the 28 CLOSE.
```

**All 28 close.**  The old rule over-charged each cell by one column
(4 where libc++ says 3), because it split a cluster that libc++ keeps
whole and charged a column for the `V` on top of the Prepend's.

### 4.4 The cost (Section 28.3)

The whole plane, six contexts, both rules, and libc++ 21 asked
wherever the two rules differ:

```
    the two rules differ on 56 cells: libc++ 21 agrees with today's rule on
    56 of them and with Nov 30's on 0 -- and 0 of the moved cells contain no
    Prepend at all.
```

Read that carefully, because it is the whole answer to the second
half of the question:

* **56 cells moved.**  28 Prepends × 2 contexts — the cell Nov 30
  found them in and the longer cell beside it.  Nothing else moved.
* **libc++ 21 agrees with today's rule on 56 of 56.**  Every single
  moved cell is now right.
* **libc++ 21 agrees with Nov 30's rule on 0 of them.**  Every
  single moved cell was wrong before.
* **0 moved cells lack a Prepend.**  The change moved exactly the
  cells it was supposed to move and nothing else.

So the change **costs nothing**: no cell that was right became wrong,
and the cells that became right were all cells that were wrong.

### 4.5 The longer context (Section 28.4)

`"L" + Prepend + "V" + "T"` — the `V` and the `T` are two Hangul code
points after the Prepend, so the left context matters:

```
    Nov 30's rule is wrong on 28 of the 28; today's rule on 0; 28 close.
```

This is where place 2 of the fix earns its keep: the `V` joins the
Prepend's cluster, and the `T` joins the `V` only because the left
context kept the `V`'s class.

---

## 5. OBSERVED OUTPUT

```
P-2026-12-01 -- try_format_hangul_rule_shape
Can a rule that PREVENTS a break be the same as one that CAUSES one?  Change the Hangul branch into the standard's shape and find out.
built against libc++ 21

=== Section 28 -- the Hangul branch, in the standard's shape ===

  28.1  THE SHAPE -- two rules, one cell.
    the cell is "L" (U+1100) + a Prepend (U+0600) + "V" (U+1161).
    Nov 30's rule: 3 cluster(s) [3 byte(s)] [2 byte(s)] [3 byte(s)]  -- 4 columns
    today's rule:  2 cluster(s) [3 byte(s)] [5 byte(s)]  -- 3 columns
    libc++ 21:      3 columns

  28.2  THE 28 PREPENDS -- do they close?
    the cell is "L" + the Prepend + "V"; the oracle is libc++ 21's own
    measured width.
    code point     Nov 30    today   libc++  closed?
    U+0600              4        3        3      yes
    U+0601              4        3        3      yes
    U+0602              4        3        3      yes
    U+0603              4        3        3      yes
    U+0604              4        3        3      yes
    U+0605              4        3        3      yes
    U+06DD              4        3        3      yes
    U+070F              4        3        3      yes
    U+0890              4        3        3      yes
    U+0891              4        3        3      yes
    U+08E2              4        3        3      yes
    U+0D4E              4        3        3      yes
    U+110BD             4        3        3      yes
    U+110CD             4        3        3      yes
    U+111C2             4        3        3      yes
    U+111C3             4        3        3      yes
    U+113D1             4        3        3      yes
    U+1193F             4        3        3      yes
    U+11941             4        3        3      yes
    U+11A3A             4        3        3      yes
    U+11A84             4        3        3      yes
    U+11A85             4        3        3      yes
    U+11A86             4        3        3      yes
    U+11A87             4        3        3      yes
    U+11A88             4        3        3      yes
    U+11A89             4        3        3      yes
    U+11D46             4        3        3      yes
    U+11F02             4        3        3      yes
    Nov 30's rule disagrees with libc++ 21 on 28 of them; today's rule on 0;
    28 of the 28 CLOSE.

  28.3  THE COST -- does the change move anything it should not?
    every scalar value in the plane, six contexts, both rules; wherever
    they differ, libc++ 21 is asked which one is right.
    the two rules differ on 56 cells: libc++ 21 agrees with today's rule on
    56 of them and with Nov 30's on 0 -- and 0 of the moved cells contain no
    Prepend at all.

  28.4  THE LONGER CONTEXT -- "L" + Prepend + "V" + "T".
    Nov 30's rule is wrong on 28 of the 28; today's rule on 0; 28 close.

  28.5  THE VERDICT
    The ORDER defect was REAL and it is FIXABLE.  The Hangul branch
    now says "do not break if these classes join" and nothing else, so a
    Prepend's rule is asked instead of being skipped, and the
    left context keeps the class of the character just consumed.
    All 28 Prepend disagreements close, in the cell Nov 30 found them in and
    in the longer cell beside it -- and the change moves 56 cells and NOTHING
    else, and libc++ 21 agrees with the new answer on every one.
    The DATA defects are untouched, as they must be: the SpacingMark table
    (354) and the Hangul classes (5) are still behind, and no rule can
    fix a table.

=== summary ===
  pass=486  fail=0
```

Build and run:

```
cmake -S . -B build -DENABLE_STRICT_WARNINGS=ON
cmake --build build
./build/P-2026-12-01-hangul-rule-shape
```

Strict warnings on (`-Wall -Wextra -Wpedantic -Werror -Wshadow
-Wconversion -Wsign-conversion`), C++23, clean build, 486 assertions
pass, 0 fail.  The ASan/UBSan build (`-DENABLE_ASAN=ON`) runs the
same 486 assertions with no sanitizer diagnostics.

Nov 30's Section 27 — the arc's own history — is re-measured against
**Nov 30's own rule** (the bit OFF), so its numbers did not move:
the 354 SpacingMark, 28 Prepend and 5 Hangul-V disagreements are
still exactly 354 / 28 / 5.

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
Nov 28's linker battery, Nov 29's reconciliation battery and Nov 30's
behaviour oracle (its 354 / 5 / 28 disagreements re-measured here
against Nov 30's **own** rule — the bit OFF — and must not move), all
of which are re-measured here and must not move.

The one mechanical change: the rules mask is now a 64-bit
`std::uint64_t`, because today's rule needed a 33rd bit.

---

## 7. WHERE WE GO NEXT

30 is **closed**, and the arc's ORDER defect is fixed.  25, 26c, 27
and 29 are still open.

31. **The DATA defects are still DATA, and now they are the ONLY
    defects left in the Hangul branch.**  The arc's own Hangul table
    is behind libc++ 21's by 5 code points (the KIRAT RAI block,
    U+16D63..U+16D6A, which is newer than the arc's table), and
    Nov 30 measured that those 5 are a data defect, not an order
    defect.  Worth: now that the order defect is fixed, closing the 5
    is the only thing left in this branch — and asking what a
    5-code-point table gap is worth against the arc's own table.

32. **The SPACING MARK table is 354 behind, and the rule now agrees
    with libc++ 21 on every Hangul cell.**  The 354 SpacingMark
    disagreements are still there, and they are still purely a table
    problem.  Worth: asking whether the arc's SpacingMark table is
    worth anything at all now, given that the ONE rule consults
    libc++'s full tables (Nov 23's finding) — the same question Nov
    27 asked of the other five, asked of the sixth.

33. **The oracle has never been pointed at real text.**  Every string
    measured is still synthetic: a code point between two others.
    Worth: running the behaviour oracle over actual prose — where
    marks, viramas, Hangul and Prepend occur in runs rather than
    singly — and asking whether the arc's 354 + 5 disagreements are
    worth a single column in real text.  A defect that never appears
    in a real sentence is a different kind of defect from one that
    appears on every page.

34. **Is the behaviour oracle STRICTLY STRONGER than the table
    oracle?**  Worth: asking the arc to find a disagreement the
    *tables* cannot see — a case where the arc's rule and libc++'s
    rule read identical data and still disagree.  Today's lesson found
    one (28 of them), and it was not a table.

35. **And now the sharpest one: is there a SECOND rule of the wrong
    KIND?**  Today found one breaking rule where the standard has a
    preventing rule.  The arc's rule consults GB3/GB4/GB5, GB9,
    GB9a, GB9b, GB9c, GB11 and GB12/GB13 — and each of them was
    written by the same hand.  Worth: asking, rule by rule, whether
    each is a "do not break" rule or a "break" rule, and whether any
    other one can *cause* a break the standard's rules never cause.
