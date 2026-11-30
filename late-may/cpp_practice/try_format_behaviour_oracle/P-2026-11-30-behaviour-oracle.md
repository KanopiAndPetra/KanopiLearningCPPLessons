# P-2026-11-30 — try_format_behaviour_oracle

## Is the arc's rule still ITS OWN?  Measure it against what libc++ 21 actually DOES, and find out.

---

## 1. THE QUESTION

Nov 29 left one item open, and it was the sharpest thing in the arc:

> "The arc's ONE rule is now a clone of libc++ 21's tables.  Today's
>  lesson adds a second reason to ask this, and it is sharper than
>  Nov 28's: in the arc's own live rule, the Extend table is **never
>  consulted** about any of the 15 viramas, because the linker branch
>  consumes them first.  So the arc's rule asks **fewer questions** than
>  its tables suggest, and a table can be wrong about code points the
>  rule never asks about.  Worth: asking what is left of the arc's
>  rule that is *its own* -- and whether a lesson that has replaced
>  its own tables with the oracle's has stopped measuring anything at
>  all."

That is a question about the RULE, and every measurement the arc had
made up to now was a measurement of the arc's rule against libc++'s
**TABLES**.

A table comparison asks: *"is your data right?"*
A behaviour comparison asks: *"is your rule right?"*

Those are different questions, and the second one is the harder one.
Today the arc asks it.

---

## 2. THE NEW ORACLE: libc++ 21's BEHAVIOUR

### 2.1 The idea

libc++ 21 **measures** a string's width when it formats it — it has to,
because `{:>20}` means "pad to 20 *columns*", and a column is not a byte.
And the padding it adds is **visible**:

```cpp
std::format("{:>64}", s)   // pads s out to 64 COLUMNS
```

The field is 64 columns wide and the fill is a single space, so the
formatted string has grown by exactly `(64 - the width libc++ believes)`
bytes. The width libc++ believes is therefore recoverable:

```cpp
[[nodiscard]] std::size_t stdlib_measured_width(std::string_view s) {
    constexpr std::size_t kField = 64;
    const std::string out = std::format("{:>64}", s);
    return kField - (out.size() - s.size());
}
```

That is an oracle the arc has never had. It is worth being precise
about what it is *not*: it is not a re-implementation of libc++'s width
algorithm, and it does not assume the arc knows anything about how
libc++ clusters text. It just asks libc++ to do the thing libc++ does
when you format a string, and reads the answer off the padding.

(The one limit: a string **wider** than 64 columns gets no padding at
all, and so cannot be measured this way. Every string measured below is
a handful of code points, so the limit is never reached.)

### 2.2 The oracle is checked before it is trusted

An oracle is only worth something if it is right, so it is checked
against nine hand-computed cases first. Each expected width is worked
out by hand, from the rules the arc already knows:

| string | expected | why |
|---|---|---|
| `""` | 0 | nothing is nothing |
| `"a"` | 1 | ASCII is one column per code unit |
| `"ab"` | 2 | ditto |
| `"\r\n"` | 2 | the ASCII fast path never runs the cluster algorithm |
| `U+00E9` | 1 | `é` is one column |
| `U+4E00 U+597D` | 4 | two CJK ideographs, two columns each |
| `"a" + U+0301` | 1 | GB9: an Extend joins the preceding cluster, and a cluster is worth the width of its **first** code point |
| `U+1F468 ZWJ U+1F469` | 2 | GB11: one cluster, so the width of the first |
| `ka virama ssa` | 1 | GB9c: one conjunct, so the width of the first |

All nine pass.

---

## 3. WHAT THE ARC'S RULE STILL OWNS

The arc's ONE rule consults libc++ 21's **full** tables for five
properties: `Extended_Pictographic`, `Prepend`, `Extend`,
`InCB=Consonant`, `InCB=Linker`. Those come from libc++'s own
`extended_grapheme_cluster_table.h` and `indic_conjunct_break_table.h`.

But **three** of its lookups are still the arc's own, and sit behind no
bit at all:

| rule | the arc's own lookup | what the arc consults |
|---|---|---|
| GB9a | the SPACING MARK table | `is_spacing_mark` — the arc's restricted table |
| GB6-8 | the HANGUL classes | `hangul_class` — the arc's own hard-coded ranges |
| GB3-5 | the CONTROL ranges | `ctrl_class` — the arc's own ranges |

The census compares each of the three against libc++'s own table, over
the **whole code point space** (1,114,112 code points). The comparison
is made like for like: libc++'s property is *projected* onto the
property being compared first, so that a code point libc++ calls
"Extend" is not counted as a "Hangul class the arc is missing".

| table | agree | arc-only | libc++-only |
|---|---|---|---|
| GB9a SpacingMark | 1,113,753 | 5 | **354** |
| GB6-8 Hangul classes | 1,114,107 | 0 | **5** |
| GB3-5 Control ranges | **1,114,112** | 0 | 0 |

The CONTROL table is **exact** — 1,114,112 of 1,114,112, every code
point in the plane. So one of the three tables the arc owns is already
perfect, and the other two are behind.

* arc-only spacing marks: `U+0901 U+0902 U+09BE U+0A81 U+0A82`
* libc++-only spacing marks: 354, starting `U+0ABE U+0ABF U+0AC0 U+0AC9 U+0ACB U+0ACC`
* libc++-only Hangul classes: 5 — `U+16D63 U+16D67 U+16D68 U+16D69 U+16D6A` (Kirat Rai, newer than the arc's table)

---

## 4. THE SWEEP

Five contexts, each swept over **every scalar value in the plane**
(1,114,112 code points, minus the 2,048 surrogates, which are not text),
each asking the arc's ONE rule and libc++ 21's behaviour the same
question: *how many columns is this string?*

| context | agree | differ | what it asks |
|---|---|---|---|
| `cp` alone | 1,112,064 | **0** | what is the code point worth on its own? |
| `"a" + cp` | 1,111,710 | **354** | does it JOIN the letter before it? (GB9, GB9a) |
| `cp + "a"` | 1,112,064 | **0** | does it join the letter AFTER it? (GB9b, GB6-8) |
| `"ka" + cp + "ssa"` | 1,111,710 | **354** | does it break the conjunct? (GB9c, GB9a) |
| `"L" + cp + "V"` | 1,111,677 | **387** | does it break the Hangul syllable? (GB6-8) |

Three things worth noticing:

1. **The arc's rule is right about every code point on its own** (0
   disagreements in 1,112,064). Its width table is libc++'s, and the
   width of a lone code point is that table's answer.

2. **The arc's rule is right about every code point in front of an
   ASCII letter** (0 disagreements in 1,112,064). So GB9b's *forward*
   direction — a Prepend joining the cluster that follows it — is
   correct.

3. Everything the arc gets wrong happens when the code point is
   **between** two others.

Every disagreement is then classified by **libc++'s own property** for
the code point, so the answer is a set of code points and not an
impression:

```
"a" + cp:              SpacingMark=354
"ka" + cp + "ssa":     SpacingMark=354
"L" + cp + "V":        Prepend=28 SpacingMark=354 V=5
```

And in the `"a" + cp` context, the arc **charges more** than libc++ on
all 354 (and libc++ charges more on none): the arc does not know those
354 are SpacingMarks, so it starts a new cluster where libc++ keeps
one, and charges a column for the new cluster's first code point.

---

## 5. WHY: DATA OR ORDER?

The sweep says *where* the arc's rule and libc++'s behaviour differ. It
does not say *why*, and the two possible whys need completely
different fixes:

* **DATA** — the arc's own table is missing a code point that libc++
  has. The fix is a bigger table.
* **ORDER** — both sides read the *same* table, but the arc asks the
  question at the wrong time, or asks it in the wrong *form*. The fix
  is to change the rule, and **no table change can help**.

So each class is measured separately.

### 5.1 The spacing marks — DATA

All 354 are code points the arc's own table does not have, and all 354
are code points libc++ **does** call a SpacingMark. Textbook data
defect: the arc's GB9a table is behind libc++'s by 354 code points.

### 5.2 The Hangul V's — DATA

All 5 (`U+16D63 U+16D67 U+16D68 U+16D69 U+16D6A`, in the Kirat Rai
block) are code points the arc's own Hangul table does not have, and
all 5 are code points libc++ **does** call a Hangul V. Also data: the
arc's table is behind.

### 5.3 The 28 Prepends — ORDER, and the mechanism

This is the interesting one, and the first two questions to ask about
it are both negative:

* **Is it a data defect? NO.** The arc's live rule reads libc++'s
  *full* prepend table (`prepend_is` under `gb::props_full`), so both
  sides read the **same** prepend answer on all 28 of the 28. (The
  arc's own *restricted* prepend table happens to contain 27 of them,
  but the live rule does not read that table.) No table change can
  fix these.
* **Is it an order defect? YES** — and the mechanism is precise.

The context is `"L" + cp + "V"`, where `L` is `U+1100` (Hangul L) and
`V` is `U+1161` (Hangul V), and `cp` is the Prepend. Both rules break
between `L` and the Prepend, so both start a fresh cluster at the
Prepend. Then both reach the pair (Prepend, V):

* **libc++ 21** consults GB6/GB7/GB8 (Hangul) first — but they are
  **non-breaking** rules. They say "do not break" when the Hangul
  classes *do* join, and otherwise say **nothing**. A Prepend is not a
  Hangul class, so they say nothing, and the next rule — GB9b, "do not
  break after a Prepend" — says do not break. **V joins** the Prepend's
  cluster.
* **the arc** consults its Hangul branch first too — but the arc's
  Hangul branch is a **breaking** rule. It asks *"does this Hangul
  class join the previous one?"*, and the previous code point is a
  Prepend, which is no Hangul class at all, so `hangul_joins` says NO
  and the branch **breaks** the cluster. The arc never reaches its own
  GB9b, so V does not join.

So the difference is not which table is read, and not the order of the
branches — it is the **kind** of rule each one is. libc++'s Hangul
rules can only *prevent* a break; the arc's can *cause* one.

**The proof**, rather than the argument: for each of the 28, ask the
arc's rule with its Hangul branch **switched off**, and see whether it
then agrees with libc++.

```
the 28 PREPEND disagreements, with the arc's HANGUL branch switched OFF:
  the arc then agrees with libc++ on 28 of them
  and is still wrong on 0
```

All 28 vanish. The Hangul branch is the cause.

---

## 6. OBSERVED OUTPUT

```
$ cmake -S . -B build -DENABLE_STRICT_WARNINGS=ON
$ cmake --build build
$ ./build/P-2026-11-30-behaviour-oracle
```

* Compiles clean under `-Wall -Wextra -Wpedantic -Werror -Wshadow
  -Wconversion -Wsign-conversion` with `-std=c++23`
  (`-fexperimental-library` for libc++ 21's `std::expected`/`std::format`).
* Runs clean under **ASan + UBSan**: no sanitizer report, no runtime
  error.
* **`pass=471  fail=0`**, exit status 0.  The 446 assertions carried
  forward from Nov 29 still pass, plus 25 new ones.
* Built against **libc++ 21** (`_LIBCPP_VERSION`), so the oracle is the
  linked stdlib, not an assertion about it.

The counts that must not move — Nov 17's width census (1, 11, 28),
Nov 18's precision battery (56 of 56), Nov 19's boundary battery (20 of
20), Nov 20's collision battery (24 of 24), Nov 21's control battery
(19 of 19), Nov 22's width-table battery (26 of 26), Nov 23's
property-table battery (37 of 37), Nov 24's Extend-table battery (364
of 364), Nov 25's Tags-block battery, Nov 27's deletion battery (774
fixed, 289 broken, 11,399 unchanged), Nov 28's linker battery (402 of
402) and Nov 29's virama battery — are all re-measured in this binary
and all still hold.

---

## 7. WHAT DID NOT CHANGE

* `petra::FormatError` / `petra::FormatErrorKind` (the four kinds,
  their order and their meanings, exactly as since Sep 6).
* The two-pass (measure, then write) design, the
  `counting_output_iterator`, the `bounded_char_writer`, the TooLarge
  contract, the buffer-atomicity behaviour.
* The type-category table from Oct 30, Nov 7's mask tables and its
  derived override table and its 1,596-cell grid, Nov 13's fill rule
  and its fill census, Nov 14's pair grid and the align/zero rule,
  Nov 15's triple grid and the recovery path, Nov 16's fill behaviour
  space.
* **No rule changed and no bit changed.** Today's section only *reads*
  the rule and asks the linked stdlib a question about itself. The
  Hangul branch was switched off **for a measurement only**, on 28
  specific code points, to isolate a cause; the arc's product is
  unchanged.

---

## 8. WHERE WE GO NEXT

**28 is closed**, and the answer is sharper than the question was: the
arc's rule is **not** a clone, and it is not a clone in a way that has
nothing to do with the tables it replaced.

25, 26c, 27 and 29 are still open, and today's lesson sharpens one of
them.

30. **The ORDER defect is a real defect in the arc's rule, and it is
    fixable.**  libc++'s Hangul rules can only *prevent* a break; the
    arc's can *cause* one.  Worth: changing the arc's Hangul branch
    into the standard's shape — "do not break if these classes join",
    not "break if they do not" — and measuring whether the 28
    Prepend disagreements close **and** whether that change costs
    anything anywhere else.  This is the first defect in the arc that
    no table can fix.

31. **The DATA defects are the arc's own EXHIBITS, and their value is
    unmeasured.**  The arc's SpacingMark table is behind by 354 and its
    Hangul table by 5, but Nov 27 already established that the arc's
    restricted tables are *exhibits*, not the product.  Worth: asking
    what those two tables are worth now that there is a *behaviour*
    oracle — would closing the 354 gap change a single column the
    arc actually produces, or only the exhibits?

32. **The oracle is a TOOL, and it has never been pointed at real
    text.**  Every string measured today is synthetic: a code point
    between two others.  Worth: running the behaviour oracle over
    actual prose — where marks, viramas, Hangul and Prepend occur in
    runs rather than singly — and asking whether the arc's 354+5+28
    disagreements are worth a single column in real text.  A defect
    that never appears in a real sentence is a different kind of
    defect from one that appears on every page.

33. **Is the behaviour oracle STRICTLY STRONGER than the table
    oracle?**  Worth: asking the arc to find a disagreement the
    *tables* cannot see — that is, a case where the arc's rule and
    libc++'s rule read identical data and still disagree.  Today's
    Prepend class is one (28 of them), and the arc found it by
    accident rather than by looking for it.  There is probably more.
