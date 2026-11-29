# P-2026-11-29 — try_format_virama_reconcile

## Can the two tables be ONE table?  Reconcile them and find out.

Closes Nov 28's "Where we go next" item (26b):

> **"The arc's two restricted tables disagree about the same 8 viramas.**
> The Extend table lists 7 of the linker table's 15, and the other 8
> are exactly the ones that move from under-charging to over-charging
> when the linker table is deleted.  Worth: asking what the arc's own
> rule does with a virama it calls a Linker but does not call Extend --
> whether the two tables can be reconciled into one table of viramas,
> and what that would cost the 6 agreements."

**CLOSED — and the answer is YES, they reconcile, and the 6 agreements
cost NOTHING.**

---

## 1. THE QUESTION, MADE SHARP

Nov 28 closed item 26a: the arc's linker table is not to be deleted,
because deleting it makes the arc's rule worse (6 conjuncts right with
the table, 1 without).  But the ledger that produced that verdict also
turned up a fact Nov 28 could not use:

```
the arc's LINKER table     15 code points
the arc's EXTEND table covers  7 of those 15
```

Eight of the arc's own viramas are Linkers that its Extend table does
not list.  Those eight are exactly the conjuncts that moved from
*under-charging* to *over-charging* when the linker table was deleted
(Nov 28's "8 moves").  So the two tables are not merely redundant —
they **contradict each other**, about eight code points.

That contradiction is worth a question of its own, because the standard
has no such contradiction to make:

```
InCB=Linker  ⊆  GCB=Extend
```

A linker joins the preceding cluster, so it is necessarily an Extend.
Measured against the linked stdlib over the whole code point space
(0x0000..0x10FFFF): **6 linkers, 6 of them Extend.**  The standard's two
tables *cannot* disagree, and one table with one flag per row is enough
to express them.

The arc's two tables can, and do.  So the sharp question is:

> **Can the arc's two tables be reconciled into ONE table of viramas,
> and what would that cost the 6 agreements?**

And the sharper form of "what would it cost" is: *cost* in which
experiment?  There are two, and they answer differently.

---

## 2. THE INVARIANT, MEASURED

Section 26.1 measures it directly rather than asserting it:

```
the LINKED STDLIB (Unicode 16.0.0): 6 linkers, 6 of them Extend,
and 2198 Extend code points in all.  Every linker
is an Extend, so the standard's two tables cannot disagree.
the arc's OWN tables: 15 linkers, but its Extend table covers only 7
of them -- and the 8 it misses are exactly the ones that move from
under-charging to over-charging when the linker table is deleted.
and in the LIVE model all 15 of them are Linkers, so the Extend table is
never asked about any of them -- the disagreement is invisible to the rule.
```

That last line is the crux of the whole lesson, and it is a fact about
the *rule*, not about the tables.  In `split_clusters()` the GB9c
**linker** branch is consulted **before** the GB9 **extend** branch, and
the linker branch `continue`s — it consumes the code point:

```cpp
// GB9c's LINKER: a virama joins the cluster, and marks the
// cluster as "a consonant with a linker in it".
if ((rules & gb::gb9c) != 0u && linker_is(cp.value, rules)) {
    cb_linker = true;
    i += cp.length;
    ...
    continue;          // <-- the EXTEND branch below is never reached
}
// GB9: an Extend joins the preceding cluster.
if (extend_is(cp.value, rules)) { ... }
```

So for any code point the arc calls a Linker, **the Extend table is
never consulted at all**.  The two tables disagreed about eight code
points and the rule never noticed.

---

## 3. THE RECONCILED TABLE

One table of viramas, consulted by both properties:

```cpp
// Is this code point one of the arc's own viramas?  ONE table of viramas,
// consulted by BOTH properties -- that is the reconciliation.
[[nodiscard]] constexpr bool is_virama(char32_t cp) noexcept {
    for (const WidthRange& r : kIndicLinker) {
        if (cp >= r.lo && cp <= r.hi) return true;
    }
    return false;
}

// The RECONCILED Extend table: the arc's own Extend table, plus the
// viramas its Linker table names.  With this table the two tables can no
// longer contradict each other -- the standard's invariant, restored.
[[nodiscard]] constexpr bool is_cluster_extend_reconciled(char32_t cp) noexcept {
    return is_cluster_extend(cp) || is_virama(cp);
}
```

The ledger against the linked stdlib, over the whole code point space:

```
extend table                    agree     over    under
the arc's own                     524       49     1674
the reconciled                    532       49     1666
the reconciliation adds 8 code points, all of them Extend to the
stdlib, and over-claims nothing: +483 instead of +475.
```

Read the arithmetic: `524 + 49 = 573` is the arc's Extend table's size
and `524 + 1674 = 2198` is the stdlib's.  The reconciliation adds
exactly 8 code points, all of them Extend to the stdlib, so it converts
8 *under-claims* into 8 *agreements* and leaves the 49 over-claims
alone.  The table's net worth goes from **+475 to +483**.

The eight it adds are, exactly, the viramas the Extend table was
missing:

```
  U+0D3B   MALAYALAM VERTICAL BAR VIRAMA    Extend to the stdlib: yes
  U+1B44   BALINESE ADEG ADEG               Extend to the stdlib: yes
  U+A9C0   JAVANESE PANGKON                 Extend to the stdlib: yes
  U+11A34  ZANABAZAR SQUARE SIGN VIRAMA     Extend to the stdlib: yes
  U+11A35  ZANABAZAR SQUARE SIGN VIRAMA 2   Extend to the stdlib: yes
  U+11D44  MASARAM GONDI VIRAMA             Extend to the stdlib: yes
  U+11D45  MASARAM GONDI VIRAMA 2           Extend to the stdlib: yes
  U+11D97  GUNJALA GONDI VIRAMA             Extend to the stdlib: yes
```

---

## 4. WHAT SHIPPING IT WOULD COST

The arc's six restricted tables are **exhibits** — the product reads
libc++'s tables behind `gb::props_full` and `gb::width_full` — so
reconciling the Extend table is a change to an exhibit, and it moves
Nov 27's deletion battery.  Measured with the same cells, the same
64-cell cap on the agree cells and the same rules:

```
table                           fixed   broken     same
the arc's own                      49       64     1674
the reconciled                     49       64     1666
over the six tables: 774 fixed, 289 broken, 11391 unchanged --
against Nov 27's 774, 289, 11399.  The 8 cells leave the
"unchanged" column and become agree cells beyond the 64-cell cap.
```

The eight leave the battery's cell set entirely: as under-claims they
were "unchanged" by the deletion, but as agree cells they sit past the
64-cell cap, so they are no longer cells at all.  The fixed and broken
counts do not move.

**That is why the reconciliation is not shipped today.**  It is a real
improvement to an exhibit, and it costs a re-measurement of two
carried-forward batteries — which is a decision for a lesson that has
the budget to re-measure them, not for a lesson that has to carry the
old numbers forward unchanged.

---

## 5. THE COST, IN COLUMNS AND IN CLUSTERS

Two payloads per virama.  The **conjunct** is `flank + virama + flank`
— the thing a linker is worth, since a linker is what lets a conjunct
*form*.  The **alone** payload is `flank + virama`, with no consonant
after it, so no conjunct can form and the virama's own Extend-ness is
the whole question.

Four models, all masks over the *same* rule:

| model | tables |
|---|---|
| `arc` | the arc's own restricted tables (the live rule) |
| `rec` | the same, with Extend taken from the linked stdlib |
| `arc-del` | the arc's own tables, Linker table deleted |
| `rec-del` | the reconciled table, Linker table deleted |

`rec` uses the existing `gb::full_extend` bit, which switches **only**
the Extend property to libc++'s table; the other four properties stay on
the arc's restricted tables.  Since libc++'s Extend table contains all
15 of the arc's viramas, `rec` measures the reconciled model on this
payload alphabet — and that is *proved*, not assumed: every code point
these payloads contain is checked, code point by code point, and the
reconciled table and libc++'s agree on all 22 of them.

The conjunct payload:

```
name                             stdlib    arc    rec arc-del  rec-del rec-del cl
DEVANAGARI SIGN VIRAMA                1      1      1      2        2        2
BENGALI SIGN VIRAMA                   1      1      1      2        2        2
GUJARATI SIGN VIRAMA                  1      1      1      2        2        2
ORIYA SIGN VIRAMA                     1      1      1      2        2        2
TELUGU SIGN VIRAMA                    1      1      1      2        2        2
KANNADA SIGN VIRAMA                   2      1      1      2        2        2
MALAYALAM VERTICAL BAR VIRAMA         2      1      1      3        2        2
MALAYALAM SIGN VIRAMA                 1      1      1      2        2        2
BALINESE ADEG ADEG                    2      1      1      3        2        2
JAVANESE PANGKON                      2      1      1      3        2        2
ZANABAZAR SQUARE SIGN VIRAMA          2      1      1      3        2        2
ZANABAZAR SQUARE SIGN VIRAMA 2        2      1      1      3        2        2
MASARAM GONDI VIRAMA                  2      1      1      3        2        2
MASARAM GONDI VIRAMA 2                2      1      1      3        2        2
GUNJALA GONDI VIRAMA                  2      1      1      3        2        2
```

Three readings.

**The live model is unchanged.**  `arc` and `rec` differ on **0** of
the 15.  The reconciliation is *free* in the live model, for the reason
in Section 2: the linker branch fires first, so a virama that is a
Linker is never asked the Extend question.  The 6 agreements survive
untouched — `rec` agrees with the stdlib on the same 6 that `arc` does.

**The deletion experiment is where it is worth something.**  With the
linker table deleted, the arc's own model agrees on **1** of the 15
conjuncts and the reconciled model on **9**.  The reconciliation
**fixes 8**, and every one of those 8 is a virama the two tables
disagree about — they are exactly the eight that were over-charging a
whole column.  (The eight over-charg by exactly one column each: the
arc charged 3 where the stdlib charges 2, because with no linker table
the virama joined *nothing* and the conjunct fell apart into three
clusters instead of two.)

**And the 6 are not the reconciliation's doing.**  All six of the
conjuncts the live model had right are broken by the *deletion*, in
both the arc's model and the reconciled one.  The reconciliation does
not cost them; the deletion does.

The alone payload says the same thing without a conjunct in the way:

```
name                             stdlib    arc    rec arc-del  rec-del arc-del cl
DEVANAGARI SIGN VIRAMA                1      1      1      1        1        1
KANNADA SIGN VIRAMA                   1      1      1      1        1        1
MALAYALAM VERTICAL BAR VIRAMA         1      1      1      2        1        2
BALINESE ADEG ADEG                    1      1      1      2        1        2
GUNJALA GONDI VIRAMA                  1      1      1      2        1        2
```

15 of 15 right in the live model; 7 of 15 with the linker table
deleted; 15 of 15 with the reconciled table.  The eight the Extend
table was missing are exactly the ones that stop being charged for.

And the clusters, which is the mechanism made visible: **a conjunct is
ONE cluster.**  15 of 15 conjuncts form in the live model, 15 of 15
with the reconciled table, and with the linker table deleted **0** form
in either.

---

## 6. WHAT DID NOT CHANGE

`petra::FormatError` / `petra::FormatErrorKind` (the four kinds, their
order and their meanings, exactly as since Sep 6), the two-pass
(measure, then write) design, the counting_output_iterator, the
bounded_char_writer, the TooLarge contract, the buffer-atomicity
behaviour, the type-category table from Oct 30, Nov 7's mask tables
and its derived override table and its 1,596-cell grid, Nov 13's fill
rule and its fill census, Nov 14's pair grid and the align/zero rule,
Nov 15's triple grid and the recovery path, Nov 16's fill behaviour
space, Nov 17's width census -- whose three numbers (1, 11, 28) are
re-measured here and must not move -- Nov 18's precision battery (56 of
56), Nov 19's boundary battery (20 of 20), Nov 20's collision battery
(24 of 24), Nov 21's control battery (19 of 19), Nov 22's width-table
battery (26 of 26), Nov 23's property-table battery (37 of 37), Nov 24's
Extend-table battery (364 of 364), Nov 25's Tags-block battery, Nov
27's deletion battery (774 fixed, 289 broken, 11,399 unchanged) and
Nov 28's linker battery (402 of 402), all of which are re-measured here
and must not move.

**No rule changed and no bit changed.**  Today's section only *reads*
the tables it finds, through masks that already existed
(`gb::full_extend`, `gb::vac_linker`).  The two new helpers —
`is_virama()` and `is_cluster_extend_reconciled()` — are new, and are
used only by today's measurements.

---

## 7. OBSERVED OUTPUT

```
$ cmake -S . -B build -DENABLE_STRICT_WARNINGS=ON
$ cmake --build build
$ ./build/P-2026-11-29-virama-reconcile
```

* Compiles clean under `-Wall -Wextra -Wpedantic -Werror -Wshadow
  -Wconversion -Wsign-conversion` with `-std=c++23`
  (`-fexperimental-library` for libc++ 21's `std::expected`).
* Runs clean under **ASan + UBSan**: no sanitizer report, no runtime
  error.
* **`pass=446  fail=0`**, exit status 0.  The 402 assertions carried
  forward from Nov 28 still pass, plus 44 new ones.
* Built against **libc++ 21** (`_LIBCPP_VERSION`), so the oracle is the
  linked stdlib, not an assertion about it.

The counts that must not move -- Nov 17's width census (1, 11, 28),
Nov 18's precision battery (56 of 56), Nov 19's boundary battery (20 of
20), Nov 20's collision battery (24 of 24), Nov 21's control battery
(19 of 19), Nov 22's width-table battery (26 of 26), Nov 23's
property-table battery (37 of 37), Nov 24's Extend-table battery (364
of 364), Nov 27's deletion battery (774/289/11,399) and Nov 28's linker
battery (402 of 402) -- are all re-measured in this binary and all still
hold.

---

## 8. WHERE WE GO NEXT

26b is closed: the two tables **can** be reconciled into one table of
viramas, the reconciliation is worth **+8** to the Extend table's
ledger (+475 -> +483), and it costs the 6 agreements **nothing** in the
live model -- because the rule asks the LINKER branch first, so a
virama that is a Linker is never asked the Extend question at all.

25, 27, 28 and 29 are still open, and today's lesson sharpens one of
them.

25. **The corpus is audited, so the next question is what a corpus is
    FOR.**  Nov 27's deletion battery fixed 774 cells, broke 289 and
    left 11,399 unchanged; today's reconciliation would move 8 of the
    11,399 out of the battery entirely, because a cell that agrees is
    past the 64-cell cap and is no longer a cell.  Worth: measuring
    what a corpus deliberately built to contain code points the table
    gets WRONG looks like -- and whether a battery's *cell set* is
    part of what it measures.

26c. **The reconciliation is measured but NOT shipped, and that is a
    decision left open.**  It would move Nov 24's ledger (524/49/1674
    -> 532/49/1666) and Nov 27's deletion battery (774/289/11,399 ->
    774/289/11,391).  Worth: asking whether the arc's exhibits should
    be made mutually consistent at the cost of re-measuring two
    carried-forward batteries, or whether an exhibit's job is to show
    the error and the disagreement between the arc's two tables *is*
    the exhibit.

27. **The Tags block is the widest gap, but is it the worst?**  The arc's
    restricted table under-claims 1,674 code points; the Tags block is
    96 of them.  Worth: ranking the under-claimed code points by
    **consequence** rather than by count -- which blocks have runs in
    real text, and which are singletons that only ever cost one column.

28. **The arc's ONE rule is now a clone of libc++ 21's tables.**
    Today's lesson adds a second reason to ask this, and it is sharper
    than Nov 28's: in the arc's own live rule, the Extend table is
    **never consulted about any of the 15 viramas**, because the linker
    branch consumes them first.  So the arc's rule asks fewer questions
    than its tables suggest, and a table can be wrong about code points
    the rule never asks about.  Worth: asking what is left of the arc's
    rule that is *its own* -- and whether a lesson that has replaced
    its own tables with the oracle's has stopped measuring anything at
    all.

29. **What should a lesson keep around purely to teach?**  Today's
    answer for the two virama tables is "a table you can point at and
    say *this is what the arc used to believe* -- and the interesting
    part is where TWO such tables contradict each other."  Worth:
    asking the same question of the arc's *batteries* -- a battery
    drawn from a table the arc no longer believes in is a fossil, and
    Nov 25 showed the arc's corpus is exactly right about every code
    point its restricted tables get wrong.
