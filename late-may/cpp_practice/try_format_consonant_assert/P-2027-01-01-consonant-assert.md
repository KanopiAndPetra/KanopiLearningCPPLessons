# P-2027-01-01 — PRICING THE FIFTH ASSERTION: libc++ 21's OWN InCB=Consonant TABLE AGREES WITH THE CARRIED kIncbConsonant, 240 FOR 240

**Directory:** `late-may/cpp_practice/try_format_consonant_assert/`
**Standard:** C++23 (`-std=c++23`, Apple clang 21.0.0, libc++ 21)
**Flags:** `-Wall -Wextra -Wpedantic -Werror -Wshadow -Wconversion -Wsign-conversion` — zero warnings
**Carried forward (read-only):** the six copies of `P-2026-12-14-unicode-extend-sets.h` (UCD 16.0.0
sets) and one copy of `P-2026-12-14-generate-sets.py`. Nothing in the working tree was modified.

## Topic

Dec 31's notes (commit `128fa9c`, "pricing the unpriced item") closed with an open item that
nothing in the arc had exercised:

> "New: `kIncbConsonant` (240 code points) is unasserted. The generator pins `GCB=Extend`,
> `InCB=Extend`, `InCB=Linker` and `D` against libc++ 21 and says nothing about the consonant
> table. A fifth assertion would make the header as trustworthy for consonants as for the other
> three — but only if libc++ 21's own consonant count can be measured the way the other four were."

The generator's four "checks against libc++ 21" are in fact four constants written into the
script (`EXPECT_GCB_EXTEND`, `EXPECT_INCB_EXTEND = 2192`, `EXPECT_INCB_LINKER = 6`, `EXPECT_D`),
described as "as measured by reading them". So the open item is not "does the header carry a
consonant table" — it is **can the oracle be read at all, and does it agree**. Nobody had ever
opened libc++'s own table and counted.

The C++ idea worth the day: **an internal standard-library header is a legitimate measurement
instrument, provided you pin the library and prove the instrument first.** libc++ 21 keeps its
Indic_Conjunct_Break data in `<__format/indic_conjunct_break_table.h>` behind a `constexpr`
lookup. Reading it is not portable and not guaranteed stable — which is precisely why the
generator's prose already insists on "a SPECIFIC standard library". The lesson therefore
validates the instrument against the two InCB counts the generator already pins, and only then
uses it to price the unasserted one.

## What the program does

`P-2027-01-01-consonant-assert.cpp`, in nine sections. It is **read-only**: it reads six headers
and one generator, sweeps the stdlib's table in memory, and writes nothing anywhere.

**The instrument.**

```cpp
#include <__format/indic_conjunct_break_table.h>

using Prop = std::__indic_conjunct_break::__property;   // __Consonant, __Extend, __Linker, __none

constexpr std::size_t count_consonants_in(Cp lo, Cp hi) {
    std::size_t n = 0;
    for (Cp cp = lo; cp <= hi; ++cp) {
        if (std::__indic_conjunct_break::__get_property(static_cast<char32_t>(cp)) ==
            Prop::__Consonant) {
            ++n;
        }
    }
    return n;
}
```

`__get_property` is `[[nodiscard]] constexpr … noexcept` and guarded by
`#if _LIBCPP_STD_VER >= 20`, so the lookup is usable in a constant expression. The table behind
it is a bit-packed range list worth reading once: 403 `uint32_t` entries where bits [0,1] hold the
property, bits [2,10] the range size, and bits [11,31] the range's lower bound; the lookup is one
`std::upper_bound` over `(cp << 11) | 0x7ff` followed by one step back. The header's own comment
explains why the size field is only 9 bits (a 512-element maximum, with larger UCD ranges split
across consecutive entries) and why the probe value has the property/size bits set.

**0. Preconditions.** All six header copies are readable and byte-identical, and the generator
source is checked for the very thing the open item asserts: it contains `EXPECT_INCB_LINKER` and
does **not** contain `EXPECT_INCB_CONSONANT`. The premise of Dec 31's item (2) is verified from
the file rather than assumed from the notes.

**1. The carried tables, parsed out of the header text.** `kIncbConsonant`, `kIncbExtend` and
`kIncbLinker` are located by their declaration line and their `{0x0915u, 0x0939u},` items are
parsed with `std::from_chars` (base 16), then expanded into sorted code-point vectors. All three
are checked to be strictly increasing (sorted, no overlaps).

**2. The oracle.** A sweep of `U+0000..U+10FFFF` through `__get_property` collects libc++'s own
consonant, extend and linker sets.

**3. Apparatus validation.** The sweep must reproduce the two InCB numbers the generator already
pins — Extend 2192 and Linker 6 — *and* the full sets must equal the carried tables element for
element. This is what makes the next section worth believing: the same instrument that recovers
the pinned counts is the one measuring the unpinned one.

**4. The new claim.** The carried `kIncbConsonant` is compared against libc++'s consonant set
with `std::set_difference` in both directions, and any difference is printed as `U+XXXX`.

**5. Compile-time cross-check.** A `constexpr` sweep over `U+0900..U+0D7F` is materialised into
`kCompileTimeIndicConsonants`, and three `static_assert`s pin individual code points
(U+0915 consonant, U+094D linker, U+0041 none). At run time the same range is recounted from the
measured set and compared with the compile-time constant, so the claim "libc++ 21 names these
code points as InCB=Consonant" is checked by the compiler as well as by the run.

**6. Mutation control.** The last carried code point is dropped in memory and the same comparison
runs again; it must fail, and it must name exactly the dropped code point. Otherwise "the sets are
equal" would be a check that passes because it can never fail.

**7. The price.** The program prints the assertion the generator would need and checks it against
what the header already carries.

**8. Extra datum for Dec 29's item (2).** The Kannada block `U+0C80..U+0CFF` is counted in both
the oracle and the carried table.

## Observed output

```
practice root: /Users/oppie1.kanopi/KanopiLearningCPPLessons/late-may/cpp_practice

-- 0. preconditions --
  ok   header present in try_format_conjunct_zwnj
  ok   header present in try_format_rule_repaired
  ok   header present in try_format_the_1674
  ok   header present in try_format_the_363
  ok   header present in try_format_the_49
  ok   header present in try_format_virama_blocks
  ok   all six header copies are readable
  ok   all six header copies are byte-identical
  ok   generator source readable
  ok   the generator pins InCB=Linker
  ok   the generator pins NOTHING for InCB=Consonant (Dec 31's open item 2)

-- 1. the carried tables, parsed out of the header text --
  ok   all three InCB tables parsed
  ok   carried kIncbConsonant is 240 code points (got 240)
  ok   carried kIncbExtend is 2192 code points (got 2192)
  ok   carried kIncbLinker is 6 code points (got 6)
  ok   all three carried sets are strictly increasing (sorted, no overlaps)

-- 2. libc++ 21's own InCB table, measured over U+0000..U+10FFFF --
  libc++ 21: Consonant=240 Extend=2192 Linker=6 none=1111674

-- 3. apparatus validation: do the two counts the generator already pins reproduce? --
  ok   measured InCB=Extend is 2192 (got 2192)
  ok   measured InCB=Linker is 6 (got 6)
  ok   carried kIncbExtend equals libc++'s Extend set (only-carried 0, only-libc++ 0)
  ok   carried kIncbLinker equals libc++'s Linker set (only-carried 0, only-libc++ 0)

-- 4. the new claim: carried kIncbConsonant vs libc++'s Consonant set --
  carried kIncbConsonant = 240   libc++ 21 Consonant = 240
  ok   carried kIncbConsonant equals libc++ 21's own Consonant set (only-carried 0, only-libc++ 0)

-- 5. compile-time vs run-time agreement over U+0900..U+0D7F --
  constexpr sweep = 240   run-time sweep = 240   carried in range = 240
  ok   the constexpr count equals the run-time count over the same range
  ok   the carried table names the same number of consonants in that range
  ok   the whole carried consonant table lives inside U+0900..U+0D7F (max U+0D3A)

-- 6. mutation control: can this comparison fail? --
  ok   dropping one carried code point makes the comparison fail
  ok   the control reports exactly the dropped code point U+0D3A

-- 7. what the fifth assertion would be --
  EXPECT_INCB_CONSONANT = 240   (libc++ 21's own count)
  the header already carries 240; adding the assertion changes no emitted byte
  ok   the fifth assertion can be pinned at the value the header already carries (240 vs 240)

-- 8. extra datum for Dec 29's item (2): the Kannada block U+0C80..U+0CFF --
  libc++ 21 names 0 Kannada consonants; the carried table names 0
  ok   the two agree on the Kannada block as well

this program wrote nothing: every path it touched was read-only
pass=28 fail=0
```

## What this settles

1. **Dec 31's item (2) is answered, and the answer is yes.** libc++ 21's own Indic_Conjunct_Break
   table names **240** consonants, and the carried `kIncbConsonant` is not merely the same size —
   it is the same *set*, with zero code points on either side of the difference. The fifth
   assertion is priceable: `EXPECT_INCB_CONSONANT = 240`.
2. **The fifth assertion costs no regeneration.** The header already carries 240, so pinning the
   number changes the generator's checks, not a single emitted byte. All six copies stay
   byte-identical (checked in section 0).
3. **The instrument reproduces the pinned numbers independently.** Measured Extend is 2192 and
   measured Linker is 6 — the generator's own constants, recovered from the stdlib rather than
   copied from the script — and both sets match the carried tables element for element. The
   consonant comparison therefore rests on a validated method, not on a second self-referential
   read of the header.
4. **The claim is compiler-checked as well as run-checked.** The `constexpr` sweep over
   `U+0900..U+0D7F` yields 240, identical to the run-time sweep and to the carried table's count
   in that range; the whole consonant table lives inside that span (max `U+0D3A`), so the
   compile-time constant covers all of it.
5. **New datum, and it bears on Dec 29's item (2): the Kannada block `U+0C80..U+0CFF` contains
   zero InCB=Consonant code points** — in libc++ 21 and in the carried table alike. The consonant
   table's entries sit in six other blocks (Devanagari `U+0900`, Bengali `U+0980`, Gujarati
   `U+0A80`, Oriya `U+0B00`, Telugu `U+0C00`, Malayalam `U+0D00`). Note the block boundary: the
   carried rows `U+0C15..U+0C28`, `U+0C2A..U+0C39` and `U+0C58..U+0C5A` are **Telugu**
   (`U+0C00..U+0C7F`), not Kannada. So a table that names consonants cannot name Kannada ones at
   all: whatever the arc's 37 consonant code points are, this table closes the hole only if none of
   them is Kannada. The hole moves; it does not close.
6. **A note on the oracle's own coverage.** The sweep accounts for all 1,114,112 code points:
   240 + 2192 + 6 + 1,111,674 `__none`.

## Verification

- Strict build: `clang++ -std=c++23 -O1 -g -Wall -Wextra -Wpedantic -Werror -Wshadow
  -Wconversion -Wsign-conversion` — exit 0, zero warnings.
- Run: exit 0, **pass=28 fail=0**.
- ASan+UBSan build of the same source (`-fsanitize=address,undefined`): compiled clean, exit 0,
  **0** sanitizer diagnostic lines, and its captured output is byte-identical to the strict
  build's (`diff -q` → identical).
- The three `static_assert`s and the `constexpr` sweep are evaluated by the compiler; a
  disagreement with libc++'s table would fail the build rather than the run.
- First run of the finished program exited 1 with `pass=11 fail=1`: `parse_ranges` stopped at the
  `u` suffix that `std::from_chars` correctly refused to consume, so the second literal of each
  pair never parsed. Fixed by skipping the suffix before the next literal (`u` is not a hex digit,
  so the skip cannot eat a digit); the fixed source is what is committed.
- All artifacts went to `/tmp` only (`/tmp/p0101_strict`, `/tmp/p0101_asan`,
  `/tmp/p0101_strict.out`, `/tmp/p0101_asan.out`, and the throwaway probe
  `/tmp/p0101_probe/`); nothing compiled was staged, and `git status` shows no modification to
  any tracked file.
- The editor's language server again reports `No member named 'format' in namespace 'std'` and
  `No member named '__indic_conjunct_break' in namespace 'std'` on this file; that server is not
  configured for C++23. The `-std=c++23` clang++ build with `-Werror` is the build that counts
  and it is clean.

## Where we go next

1. **Dec 31's item (2) is now answered; the remaining work is mechanical and unpriced.** The
   generator can gain `EXPECT_INCB_CONSONANT = 240` plus its `assert`, and today's evidence says
   that changes no emitted byte. What is *not* settled is whether the five generator copies should
   all gain it, or whether the copies should stop being five — that is Dec 31's item (1), still
   open.
2. **Dec 31's item (3) is partly priced, and the price is negative.** The fresh `kIncbConsonant`
   table does name consonants, but it names none in the Kannada block, so it cannot close Dec 29's
   "Kannada hole". Settling the arc's 37 needs the arc's own consonant list, not another InCB
   table.
3. **Still open from Dec 29:** item (3) — `U+0D3E` being a consonant to the arc and an Extend to
   both carried Extend tables (today's consonant table's maximum is `U+0D3A`, so `U+0D3E` is
   outside it: that is a new fact about the same code point); item (4) — whether the arc's linker
   table containing all 6 carried `InCB=Linker` code points is derivation or coincidence (today's
   measurement re-confirms the containment against the oracle itself, still not the reason).
4. **Still open from Dec 26:** item (3) — `U+20D0..U+20F0` under-claims its block by 15 code
   points, and every "unnamed" count in this arc means "no carried table names it", not
   "unassigned"; item (4) — whether a per-block rule is worth having; item (5) — Kannada `U+0CCD`
   as a tail code point of intersection row `U+0CCA..U+0CCD`; and Dec 24's item (4) — real
   Kannada prose.
5. **New: the oracle is now readable, so a fifth and sixth assertion are both cheap.** Nothing has
   yet checked the generator's `EXPECT_GCB_EXTEND` (2198) or `EXPECT_D` against libc++ 21's
   *other* table, `__format/extended_grapheme_cluster_table.h`. The same instrument applied there
   would price the two remaining pinned constants the same way today's lesson priced the
   consonant one.
