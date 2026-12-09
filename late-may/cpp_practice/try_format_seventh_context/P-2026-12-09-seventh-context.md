# P-2026-12-09 — try_format_seventh_context

**THE SEVENTH CONTEXT.**

Closes Dec 07's "Where we go next" item (54):

> **The sweep's contexts are the blind spot, and they are fixable.** Six
> contexts, none of which contains a ZWJ, cannot see the branch that fires
> on a ZWJ. Dec 05's sweep was right to be exhaustive over the *code
> points* and blind over the *contexts*. Worth: adding a seventh context
> — an emoji, a ZWJ, and the code point — and asking what the whole
> model's worth becomes when the sweep can finally see the branch that
> today measured as worth 1,901 cells.

---

## 1. WHAT THE LESSON IS ABOUT

Dec 07 closed the arc's own `Extended_Pictographic` table — replacing it
with Unicode 16.0.0's own, which is libc++ 21's table exactly — and then
measured what that closure was worth:

> **ZERO cells in the sweep**, and 1,901 cells in the cells that read the
> table — because the sweep's six contexts carry no ZWJ, so GB11, the only
> rule that reads the table, never fires in it.

That sentence contains two different claims, and only one of them was
about the *table*:

- *"the table is wrong in 1,906 code points"* — a fact about the table.
- *"the closure is worth zero cells"* — a fact about **the sweep**.

A sweep that cannot build a cell in which a rule fires cannot measure
that rule. The table was wrong in 1,906 code points the whole time; the
sweep just had nowhere to put them.

So today's lesson is a **context**, and only a context:

```
SEVENTH   U+1F600 (an emoji) + U+200D (a ZWJ) + <the code point under test>
EIGHTH    "a"     (a letter) + U+200D (a ZWJ) + <the code point under test>
```

The seventh is GB11's own shape — UAX #29's rule is

```
GB11   \p{Extended_Pictographic} Extend* ZWJ × \p{Extended_Pictographic}
```

so the emoji supplies the **left** context, the ZWJ separates, and the
code point under test is the **right** side of the rule. Add that context
to the sweep and the branch fires.

The eighth is the **control**, and it is the more interesting of the two.
It carries the same ZWJ — so the sweep is still "seeing a ZWJ" — but the
letter to its left means GB11's left context (`\p{Extended_Pictographic}
Extend* ZWJ`) is **not** satisfied. The branch cannot fire whatever the
code point is, so the EP table cannot be read there at all.

> **A ZWJ is NECESSARY for the cell and not SUFFICIENT.** The ZWJ has to
> be preceded by a pictograph.

Without the eighth context, the seventh would only have shown that *a
ZWJ* makes a difference. With it, the seventh shows that *GB11* makes the
difference.

---

## 2. WHAT DID NOT CHANGE

No rule, no table, no bit. The whole arc below the header is Dec 07's,
carried forward unchanged; this lesson only adds two contexts and a
section that measures them. Every number Dec 05, Dec 06 and Dec 07
measured is re-measured by the same code in the same run and must not
move — the run reports `pass=732 fail=0`, and the pre-existing 695
assertions are among them.

---

## 3. THE CONTEXT CENSUS (35.1)

Measured, not argued: the sweep's blind spot is a property of its
*contexts*, so the contexts are what get counted.

```
      context                                    ZWJs  EP before   GB11 can
      0  alone                                      0         no         no
      1  "a" + cp                                   0         no         no
      2  cp + "a"                                   0         no         no
      3  KA + cp + SSA                              0         no         no
      4  L + cp + V                                 0         no         no
      5  L + cp + V + T                             0         no         no
      6  U+1F600 + U+200D + cp   (the SEVENTH)      1        yes        YES
      7  "a" + U+200D + cp     (the EIGHTH, the CONTROL)      1         no         no
```

The first six carry **no ZWJ at all** — that is Dec 05's blind spot,
stated as a fact about the contexts rather than inferred from a
zero. The seventh is the only context where GB11 *can* fire.

### The code

```cpp
[[nodiscard]] std::size_t context_zwj_count(std::size_t which) {
    const std::string ctx = context_bytes(which, 0x0061u);
    std::size_t zwjs = 0;
    std::size_t i = 0;
    while (i < ctx.size()) {
        const Utf8CodePoint cp = decode_utf8(ctx.substr(i));
        if (cp.length == 0) break;
        if (cp.value == kZwj) ++zwjs;
        i += cp.length;
    }
    return zwjs;
}
```

and its companion, which asks the question that actually decides GB11:

```cpp
[[nodiscard]] bool context_ep_before_zwj(std::size_t which) {
    const std::string ctx = context_bytes(which, 0x0061u);
    bool seen_zwj = false;
    std::size_t i = 0;
    while (i < ctx.size()) {
        const Utf8CodePoint cp = decode_utf8(ctx.substr(i));
        if (cp.length == 0) break;
        if (!seen_zwj) {
            if (cp.value == kZwj) {
                seen_zwj = true;
            } else if (full_extended_pictographic(cp.value)) {
                return true;   // a pictograph before the ZWJ
            }
        }
        i += cp.length;
    }
    return false;
}
```

---

## 4. THE HAND CASES (35.2)

Five cells worked out **by hand** from UAX #29, so the model's answers are
checked against something that is not the model. Four in the seventh
context, one control:

```
      cell                                         hand    model   closed   stdlib
      6  U+1F600 ZWJ U+1F600 -- GB11 fires            2        2        2        2
      6  U+1F600 ZWJ 'a' -- 'a' is not EP             3        3        3        3
      6  U+1F600 ZWJ U+2190 -- not EP                 3        3        3        3
      6  U+1F600 ZWJ U+2764 -- U+2764 IS EP           2        2        2        2
      6  U+1F600 ZWJ U+1F3FB -- GB9 (Extend)          2        2        2        2
      7  'a' ZWJ U+1F600 -- THE CONTROL               3        3        3        3
```

Reading the first row: `U+1F600 ZWJ U+1F600` is **one** cluster (GB11
fires, both sides are pictographic) and a cluster is charged the width of
its *first* code point, so 2 columns. The third row: `U+2190` is not
pictographic, so the cluster ends after the ZWJ and `U+2190` is charged
its own width — 2 + 1 = 3. The last row is the control: with a letter
before the ZWJ, GB11's left context is not satisfied, the cluster ends
after the ZWJ, and the emoji is charged on its own — 1 + 2 = 3.

The fifth row is the one that is not about the EP table at all:
`U+1F3FB` is an emoji **modifier**, so GB9 (`× Extend`) joins it before
GB11 is ever consulted.

Note the `stdlib` column: these are the **linked** libc++ 21's own
measurements, recovered from the padding `std::format` adds. The model
agrees with the hand and with the linked stdlib on all six.

---

## 5. THE SEVENTH CONTEXT'S WORTH (35.3)

Every scalar value in the plane — 1,112,064 of them — in the seventh
context, three models, the linked stdlib as the oracle. The filter is
Dec 05's: a cell can move only if some table disagrees about some code
point in it, so the oracle is consulted about the cells that can move,
plus the cells where one of the four tables the arc owns in *every* model
disagrees (those can make a cell wrong without any model moving).

The three models are exactly Dec 07's:

| model | EP table |
|---|---|
| **MODEL A** | the arc's own restricted `Extended_Pictographic` |
| **MODEL A-CLOSED** | MODEL A with Unicode 16.0.0's own EP table (Dec 07's closure) |
| **LIVE** | libc++ 21's own tables — the arc's model of the linked stdlib |

```
    1112064 scalar values examined, 3965 oracle consultations.
    MODEL A (the arc's own EGC tables): 3965 wrong cells, 4047 columns.
    MODEL A-CLOSED (Unicode 16's EP):  2064 wrong cells, 2075 columns.
    LIVE (libc++ 21's own tables):      0 wrong cells, 0 columns.
    the EP table decides 1901 cells of the plane (1906 code points are
    disputed, and 5 of them are decided by GB9 (Extend)
    before GB11 is ever consulted -- 5 of those five are the emoji
    MODIFIERS); the closure fixes 1901 of the moved cells and
    breaks 0.
```

**The result.** The arc's own EP table decides **1,901** cells of the
plane — the same 1,901 Dec 07 measured by hand, and *not one more*.
Dec 07's hand-worked battery and today's full-plane sweep agree, which is
the point: the battery was right, and the sweep had simply been unable to
ask.

Of the 1,906 disputed code points, 5 are decided by GB9 (Extend) before
GB11 is consulted — the five emoji modifiers, `U+1F3FB`–`U+1F3FF`. They
are Extend in every table, so the cluster joins them either way and the
EP table's answer about them changes nothing. **1,906 − 5 = 1,901.**

The closure fixes all 1,901 and breaks none, and the LIVE rule — libc++
21's own tables — is wrong on **no** cell of the new context. So the
seventh context is not a new defect; it is a new *question*, and the
answer is that the model was already right and the table was already
wrong.

### The code

The sweep is Dec 05's sweep with one context added:

```cpp
const std::string cell = context_bytes(6u, cp);
const std::size_t a    = count_columns(cell, model_a);
const std::size_t cl   = count_columns(cell, model_a_closed);
const std::size_t live = count_columns(cell, live_rules);
if (a == cl && a == live && (m & whole_model::kFixedBits) == 0) {
    continue;   // nothing moved and no fixed table disagrees
}
++consulted;
const std::size_t oracle =
    static_cast<std::size_t>(stdlib_measured_width(cell));
```

`count_columns(cell, rules)` is the arc's ONE column rule with the rules
as a bit mask, so the three models are the same code with different
masks — `gb::all` for LIVE, `gb::all & ~gb::props_full` for MODEL A,
and `| gb::ep_closed` for the closed one. There is no second
implementation to disagree with.

---

## 6. THE EIGHTH CONTEXT — THE CONTROL (35.4)

The same sweep with a letter before the ZWJ:

```
    1112064 scalar values examined, 2064 able to move, 2064 oracle consultations.
    the EP table decides 0 cells here.  The model is wrong on 2064 cells
    (2075 columns) -- but NOT ONE of them is the EP table's: they are
    the OTHER tables' worth, which Section 35.5 adds up.  The CLOSED
    table: 2064.  The LIVE rule: 0.
```

**The EP table decides zero cells here.** Same ZWJ, different left
context, and the branch cannot fire — so the table cannot be read, and
nothing about it can matter. The 2,064 cells the model *is* wrong on are
entirely other tables' worth (Section 35.5 adds them up and the totals
match exactly).

This is what makes the seventh context's number mean what it says. If
the seventh context had been worth 1,901 *because of the ZWJ*, the eighth
would have been worth 1,901 too. It is worth zero. So the worth belongs
to **GB11** — to the rule, with its left context — and not to the
punctuation.

---

## 7. THE OTHER TABLES (35.5)

The eighth context asks the question Dec 07's item (53) asked of the
five tables the arc owns besides the EP one: what are *they* worth, in a
context that can see them? Each table is measured the same way — the
arc's own table against libc++ 21's own table, one property at a time,
in the seventh context, with the linked stdlib as the oracle:

```
      table                                          wrong cells    columns
      GB9a  SpacingMark                                     354        354
      GB9b  Prepend                                           0          0
      GB9   Extend                                         1710       1721
      GB9c  Consonant                                         0          0
      GB9c  Linker                                            0          0
      GB11  ExtendedPictographic                           1901       1972
      the OTHER five tables, added up                      2064       2075
```

Two things fall out:

- **The arithmetic is exact.** The other five tables add up to 2,064
  cells and 2,075 columns — *precisely* the eighth context's wrong-cell
  count. The eighth context's wrongness is entirely theirs, and the EP
  table's share of it is zero. (The lesson asserts this equality, so it
  cannot rot silently.)
- **Extend is now worth 1,710 cells** — more than SpacingMark's 354 and
  more than any single table Dec 03 closed. The arc's own Extend table
  is a short hand-written list of combining ranges, and in a context that
  carries a ZWJ it is worth 1,710 cells. That is the next thing to look
  at.

The EP row, 1,901 cells and 1,972 columns, is Dec 07's number again —
measured here by a different route (a per-table sweep rather than a
hand-built battery) and landing in the same place.

---

## 8. THE ANSWER (35.6)

> *"The sweep's contexts are the blind spot, and they are fixable."*

**The blind spot is fixed, and the fix is worth exactly what the
hand-worked battery predicted — 1,901 cells, and not one more.** The
seventh context (an emoji, a ZWJ, and the code point) is GB11's own
shape, and in it the arc's own EP table decides 1,901 cells — the same
1,901 Dec 07 measured by hand — and the closure fixes all 1,901 of them
without breaking one. The eighth context (the same ZWJ, a letter to its
left) decides **0** cells for that table, because GB11's left context is
`\p{Extended-Pictographic} Extend* ZWJ` and a letter is not pictographic.

**A ZWJ is NECESSARY for the cell and not SUFFICIENT.**

So the sweep was blind over the **contexts** and not over the code points,
and Dec 07's "worth zero cells" was a fact about the sweep. The table
was wrong in 1,906 code points all along; the sweep simply had nowhere to
put them.

---

## 9. WHERE WE GO NEXT

**56.** **The EP table's worth is now measured twice, and both agree —
so the remaining worth is in the OTHER tables.** The seventh context
measures the arc's own six EGC tables over the whole plane: MODEL A is
wrong on 3,965 cells, of which the EP table is 1,901, **Extend** is
1,710, and SpacingMark is 354 (1,901 + 1,710 + 354 = 3,965, exactly).
Worth: the same treatment Extend has not had — Dec 03 closed SpacingMark's
354 against Unicode 16.0.0's own table and found the arc's Extend table
is restricted to "the ranges the battery needs", 1,710 cells' worth of
it — asking how many code points the arc's Extend table has, how many
libc++ 21's own has, and whether the 1,710 are a gap, an over-claim, or
both.

**57.** **The eighth context is a NEW context with a ZWJ in it, and it is
worth 2,064 cells that Dec 05's sweep never counted.** The sweep now has
eight contexts, and the seventh and eighth are the only two with a ZWJ;
the eighth is worth 2,064 cells to the model — all of them other tables'
worth, none of them the EP table's. Worth: re-running Dec 05's *whole
model* measurement over all eight contexts, so the model's total worth
(8,269 cells in six) is measured against the contexts it is actually
read in, rather than six of eight.

**58.** **And the one that has been open since Nov 30, still open:** the
oracle has never been pointed at real text. Every cell measured in the
arc is synthetic: a code point between two others, or — from today — an
emoji, a ZWJ, and a code point. Worth: pointing the oracle at actual
prose, where emoji, ZWJ sequences and combining marks occur in runs
rather than singly, and asking whether a table worth 1,901 synthetic
cells is worth a single column in real text. Today makes the question
sharper: a synthetic ZWJ context is worth 1,901 cells, so the question
is no longer whether the arc is right in principle, but whether real text
ever reaches the cells it is wrong in.

---

## 10. BUILD AND RUN

```
cmake -S . -B build -DENABLE_STRICT_WARNINGS=ON
cmake --build build
./build/P-2026-12-09-seventh-context
```

`-DENABLE_STRICT_WARNINGS=ON` adds `-Wall -Wextra -Wpedantic -Werror
-Wshadow -Wconversion -Wsign-conversion`; the lesson builds clean under
them. The ASan/UBSan build (`-DENABLE_ASAN=ON`) runs clean too — no
sanitizer diagnostics, exit 0, `pass=732 fail=0`.

Built and measured against **Apple Clang 21 / libc++ 21** (macOS 27.2.1,
arm64). The oracle is the linked stdlib itself: widths are recovered from
the padding `std::format` adds, so the measurement is of the library
that is actually linked, not of a reimplementation of it.

**Runtime:** ~10 s for the whole lesson (all 34 carried-forward sections
plus today's), of which the plane sweep is the bulk. The oracle
consultations are cheap — 1,112,064 `std::format` calls cost 0.13 s — so
the sweep can afford to ask about every cell that can move.

---

## 11. FILES

- `P-2026-12-09-seventh-context.cpp` — the lesson source (the whole arc,
  carried forward from Dec 07, plus Section 35)
- `P-2026-12-09-seventh-context.md` — these notes
- `CMakeLists.txt` — the build, with the strict-warning and ASan toggles
