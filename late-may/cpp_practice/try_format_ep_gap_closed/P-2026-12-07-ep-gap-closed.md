# P-2026-12-07 — try_format_ep_gap_closed

## THE EP TABLE'S GAP, CLOSED

Closes Dec 06's "Where we go next" item (51):

> **51.** The EP table is worth zero cells in BOTH directions — 0 of 528
> over-claims and 0 of 1,378 gaps. Dec 04 found the over-claims masked and
> asked what they were worth; today's split says the *gaps* are masked too,
> and that the branch which reads the table never fires on either set. Worth:
> closing the EP table's gap the way Dec 02 closed Hangul's five and Dec 03
> closed SpacingMark's 354 — because a table that is wrong in 1,906 code
> points and worth nothing is a table nobody can see.

**CLOSED.** The arc's own `Extended_Pictographic` table is replaced by
Unicode 16.0.0's own, which is libc++ 21's table *exactly* — so the table is
now wrong in **zero** code points. And the closure is worth **zero cells in
the sweep** and **1,901 cells in the cells that read the table**. The reason
is measured, not argued: the sweep's six contexts carry no ZWJ, so GB11 —
the only rule that consults the EP table — never fires in it.

---

## 1. WHAT THE LESSON IS ABOUT

The arc's own Extended_Pictographic table (`kExtendedPictographic`) was
hand-written as "the ranges the batteries need" — 33 ranges, 2,687 code
points. libc++ 21's own table (`kEgcEntries`, searched exactly as libc++
searches it) holds 3,537 code points. Dec 04 censused the difference:
**528 over-claims** (the arc calls a code point EP that libc++ does not) and
**1,378 gaps** (libc++ calls a code point EP that the arc does not).

Dec 06 separated the two directions and found something sharper than a
count: the EP table is worth **zero cells in both directions**. Not "small",
not "masked" — zero. The branch that reads the table, GB11, simply never
fires on any of the 1,906 disputed code points.

That is a strange state for a table to be in: a table the rule consults, on
every cell of a 6,672,384-cell sweep, which is wrong in 1,906 code points
and worth nothing. Dec 02 and Dec 03 closed two such gaps (Hangul's five,
SpacingMark's 354). Today's lesson closes this one, and — more usefully —
finds out **what closing it is worth**.

---

## 2. THE CENSUS OF THE EP TABLE ALONE

The first thing today's section does is stop comparing the *rule* and start
comparing the *table*. Dec 06 measured the arc's own model as a whole and
attributed the worth; today the table is lifted out and measured on its own,
in both directions, over the whole plane:

```
      set                                code points
      the arc's own EP table                  2687
      libc++ 21's EP table                    3537
      Unicode 16.0.0's EP table               3537
        both (arc & libc++)                   2159
        either (arc | libc++)                 4065

    the two DIRECTIONS: 528 over-claims (the arc calls EP what libc++
    does not) and 1378 gaps (libc++ calls EP what the arc does not) -- 1906 code
    points wrong in all, in a table the rule consults.
```

`2,159 + 528 = 2,687` ✓. `2,159 + 1,378 = 3,537` ✓.
`2,687 + 3,537 − 2,159 = 4,065` ✓. All three identities hold by
construction — they are set arithmetic, not independent measurements.

### The provenance: libc++ 21's table IS Unicode 16.0.0's

The closure needs a *correct* table to close the gap *with*. The arc already
carries two candidate tables in the file: `kUcd16ExtendedPictographic`
(Unicode 16.0.0) and `kUcd17ExtendedPictographic` (Unicode 17.0.0, 2,848
code points). Today's section compares libc++ 21's table against **both**,
code point for code point, over all 1,114,112 code points:

```
      lib-ucd16: 0   ucd16-lib: 0      <- libc++ IS 16.0.0's
      lib-ucd17: 689 ucd17-lib: 0      <- libc++ is NOT 17.0.0's
```

**libc++ 21's Extended_Pictographic table is exactly Unicode 16.0.0's** —
zero differences in both directions over the whole plane. (And it has all
689 code points that 17.0.0 dropped, which is how Dec 04 pinned it to
16.0.0 in the first place.) So the closed table is not a guess and not a
transcription: it is *libc++ 21's own table*, written out as ranges.

The closure is then checked in the only way that can be trusted — by
re-running the census against it:

```
    the CLOSURE -- the arc's own EP table replaced by Unicode 16.0.0's:
      over-claims left: 0   gaps left: 0
```

**Zero over-claims and zero gaps.** The gap is closed, and so is the
over-claim that came with it.

---

## 3. WHAT THE CLOSURE IS WORTH IN THE SWEEP — NOTHING

New bit: `gb::ep_closed` (the 40th bit; `gb::all` does **not** carry it, so
every section above behaves exactly as it did). Where the arc's own EP table
would have been consulted, it now answers from the closed table:

```cpp
    // NEW TODAY (Dec 07): the CLOSED table -- Unicode 16.0.0's own,
    // which is libc++ 21's table exactly.  It replaces the arc's own
    // table wherever the arc's own table would have been consulted.
    if ((rules & gb::ep_closed) != 0u) return is_ucd16_ep(cp);
    return is_extended_pictographic(cp);
```

The sweep is Dec 06's sweep: the same six contexts, the same plane, the same
oracle (the linked stdlib's own charged width, measured by letting it pad
the argument and counting the fill characters it wrote). One difference: the
EP table.

```
      model                           cells wrong columns wrong
      the LIVE rule                             0           --
      MODEL A (arc's own EP)                 8269         8313
      MODEL A (EP CLOSED)                    8269         8313

      cells examined: 6672384   candidates: 74796   oracle consultations: 8269
      cells the closure MOVED: 0
      candidate cells containing a ZWJ: 0
```

**MODEL A is wrong on 8,269 cells and 8,313 columns before the closure and
on 8,269 cells and 8,313 columns after it.** Dec 05's and Dec 06's numbers,
unmoved. The closure moves **zero** cells: the two models are *identical* on
every cell of the sweep.

So Dec 06's finding was right, and today explains it.

---

## 4. WHY ZERO — MEASURED, NOT ARGUED

GB11 is the only rule that consults Extended_Pictographic, and it fires on

```
\p{Extended_Pictographic} Extend* ZWJ × \p{Extended_Pictographic}
```

so **a cell can only be decided by the EP table if it contains a ZWJ**
(U+200D). The sweep's six contexts are a fixed scaffold plus *one* code
point, so the only way a cell could contain a ZWJ is if the code point were
the ZWJ itself. Measured:

```
      context 0: the scaffold carries a ZWJ: no
      context 1: the scaffold carries a ZWJ: no
      context 2: the scaffold carries a ZWJ: no
      context 3: the scaffold carries a ZWJ: no
      context 4: the scaffold carries a ZWJ: no
      context 5: the scaffold carries a ZWJ: no
```

and **not one of the 74,796 candidate cells contains a ZWJ**. The candidate
set is exactly the cells that *could* move — 12,466 code points carry a
disagreement in some table the rule consults, times the six contexts — and
the ZWJ is not one of them, because U+200D is not Extended_Pictographic in
any table (it is Extend, and the arc's own Extend table does not contain it
either).

**So the branch that reads the table never fires.** The EP table is
consulted at zero of the 6,672,384 cells, and a table consulted at zero
cells cannot be worth anything, however wrong it is.

---

## 5. THE CELLS THAT DO READ THE TABLE

The interesting question is therefore not "what is the closure worth in the
sweep" (nothing) but "what is it worth where the branch actually fires".
Today's battery builds GB11's own shape — an emoji, a ZWJ, and the disputed
code point — once per disputed code point, with the linked stdlib as the
oracle:

```
      cell                                             stdlib      arc   closed     live
      U+219A                                                3        2        3        3
      U+219B                                                3        2        3        3
      ...
      the arc OVER-claims EP (libc++: not EP)             528        5      528      528
      U+2388                                                2        3        2        2
      U+1F030                                               2        3        2        2
      ...
      the arc MISSES EP (libc++: EP)                     1378        0     1378     1378

    the arc's own EP table agrees with the linked stdlib on 5 of
    1906 GB11 cells; the CLOSED table agrees on 1906; libc++ 21's own
    tables (the live rule) agree on 1906.
    the closure CHANGES 1901 of those cells, by 1972 columns,
    and breaks 0 of them.
    of the cells it changes, 1378 the arc charges TOO MUCH and 523 TOO LITTLE.
```

Reading the sample rows:

* **U+219A** (the arc over-claims it EP; libc++ does not). The stdlib
  charges **3** columns — the ZWJ sequence breaks after the emoji, so the
  arrow is its own cluster. The arc's own table calls U+219A EP, so the arc
  *joins* the sequence and charges **2**. The arc charges **too little**,
  and silently: the string looks one column narrower than it is.
* **U+2388** (the arc *misses* it; libc++ calls it EP). The stdlib charges
  **2** — the sequence joins, one cluster, two columns. The arc's table
  does not, so the arc charges **3**. The arc charges **too much**, and
  visibly.

The two directions have the opposite blast radii, exactly as Dec 04 found
for the over-claim direction: an over-claimed property makes the arc join a
cluster libc++ breaks (too little, silently wrong); a missing property makes
it break a cluster libc++ joins (too much, visibly wide).

**1,378 cells charge too much; 523 charge too little.** The five cells the
closure does *not* change are the five emoji modifiers
(U+1F3FB…U+1F3FF): they are Extend in both tables, so GB9 (Extend) decides
them before GB11 is ever consulted — the same "the earlier branch consumes
the code point first" effect Dec 04's shadow census found.

And the closure **breaks none of them**: on every cell it changes, the
closed table agrees with the linked stdlib, and the live rule agrees on all
1,906.

---

## 6. WHAT DID NOT CHANGE

Everything Dec 05 and Dec 06 measured is re-measured here and did not move:

| quantity | Dec 05 / Dec 06 | today |
|---|---|---|
| cells examined by the sweep | 6,672,384 | 6,672,384 |
| MODEL A wrong cells | 8,269 | 8,269 |
| MODEL A wrong columns | 8,313 | 8,313 |
| MODEL B wrong cells | 59,157 | (carried forward) |
| the live rule's wrong cells | 0 | 0 |
| EP over-claims | 528 | 528 |
| EP gaps | 1,378 | 1,378 |

The arc's other five tables, the width table, and every rule bit are
untouched: `gb::ep_closed` is a new bit that `gb::all` does not carry, and it
is consulted only where the arc's own EP table would have been consulted.

---

## 7. THE IMPORTANT CODE

**The closed table** — the arc's range table, searched the way a range
table is searched, next to the UCD tables it draws on:

```cpp
[[nodiscard]] constexpr bool is_ucd16_ep(char32_t cp) noexcept {
    for (const WidthRange& r : kUcd16ExtendedPictographic) {
        if (cp >= r.lo && cp <= r.hi) return true;
    }
    return false;
}
```

**The bit** — the 40th, deliberately not in `gb::all`:

```cpp
inline constexpr std::uint64_t ep_closed = 0x0000008000000000ull;
```

**The census** — one pass over the plane, three sets compared at once, so
the "is libc++'s table really 16.0.0's?" question is answered by set
identity rather than by a citation:

```cpp
    for (char32_t cp = 0; cp <= 0x10FFFFu; ++cp) {
        if (cp >= 0xD800u && cp <= 0xDFFFu) continue;
        const bool a = is_extended_pictographic(cp);
        const bool l = full_extended_pictographic(cp);
        const bool u = is_ucd16_ep(cp);
        ...
        if (u != l) ++lib_vs_ucd;
    }
```

**The ZWJ test** — the reason, measured rather than argued:

```cpp
[[nodiscard]] bool contains_zwj(std::string_view s) noexcept {
    for (std::size_t i = 0; i + 2u < s.size(); ++i) {
        if (static_cast<unsigned char>(s[i]) == 0xE2u &&
            static_cast<unsigned char>(s[i + 1]) == 0x80u &&
            static_cast<unsigned char>(s[i + 2]) == 0x8Du) {
            return true;
        }
    }
    return false;
}
```

---

## 8. BUILD, RUN, VERIFICATION

**Strict compile, zero warnings:**

```
clang++ -std=c++23 -fexperimental-library \
        -Wall -Wextra -Wpedantic -Werror -Wshadow -Wconversion -Wsign-conversion \
        P-2026-12-07-ep-gap-closed.cpp -o e7
```

**Run:** `pass=695  fail=0`, exit 0. (673 assertions carried forward from
Dec 06, plus today's 22.)

**Sanitizers:** rebuilt with `-fsanitize=address -fsanitize=undefined
-fno-omit-frame-pointer`; clean run — zero AddressSanitizer reports and zero
UBSan runtime errors, same `pass=695 fail=0`.

**CMake:** `cmake -S . -B build -DENABLE_STRICT_WARNINGS=ON &&
cmake --build build` builds the same target under the same flags, with
`-DENABLE_ASAN=ON` for the sanitizer build.

**The oracle is the linked stdlib, not an assertion.** Every wrong-cell
count in today's section is measured by asking `std::format` to pad the
argument to a known width with a fill character that cannot occur in the
argument, and counting the fill characters it wrote. The arc's own model is
never trusted about its own correctness.

---

## 9. WHERE WE GO NEXT

53. **A table nobody can see is worth closing anyway — and now the arc
    knows which tables they are.** The EP table was consulted at *zero* of
    6,672,384 cells, so its 1,906 code points of wrongness were worth
    nothing; but the cells that *do* read it are worth 1,901 cells and
    1,972 columns. Worth: asking the same question of the other five
    tables — SpacingMark (1,416 cells), Prepend (4), Extend (6,848),
    Linker (9), Consonant (4) — because the arc now has a method that
    measures a table's worth twice: once in the sweep, and once in the
    cells that read it. The five tables' sweep numbers are known; their
    GB11-shaped numbers are not.

54. **The sweep's contexts are the blind spot, and they are fixable.**
    Six contexts, none of which contains a ZWJ, cannot see the branch that
    fires on a ZWJ. Dec 05's sweep was right to be exhaustive over the
    *code points* and blind over the *contexts*. Worth: adding a seventh
    context — an emoji, a ZWJ, and the code point — and asking what the
    whole model's worth becomes when the sweep can finally see the branch
    that today measured as worth 1,901 cells.

55. **And the one that has been open since Nov 30, still open:** the oracle
    has never been pointed at real text. Every cell measured in the arc is
    synthetic: a code point between two others. Today's battery is no
    exception — it is a ZWJ sequence built to shape. Worth: pointing the
    oracle at actual prose, where emoji, ZWJ sequences and combining marks
    occur in runs rather than singly, and asking whether a table wrong in
    1,906 code points and worth 1,901 synthetic cells is worth a single
    column in real text.
