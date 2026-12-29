# P-2026-12-29 — RECONCILING DEC 27'S 418 WITH DEC 28'S 195

## Topic

Dec 28 closed with two halves in "Where we go next" item (2):

> "New: Dec 27's `carried 418` and today's `195` are measured over different sets, and the difference is the price of the consonant subtraction. 418 counts carried-table claims among the 1361 new claims of a widening; 195 counts them among the 1101 claims of the reduction. The gap should be the arc consonant code points that a carried table also claims — this program does not compute that intersection, so the reconciliation is unpriced."

Today prices it. Write `B` for the 1376 code points of the 12 blocks the arc's linker table touches, `L` for the arc's 15 linker code points and `C` for the arc's 275 consonant code points. Dec 28 already established that `L` and `C` are disjoint and that `C` lies entirely inside `B`, so the two candidate sets are

```
W = B \ L   (Dec 27's widening candidates)  -> 1361
R = B \ C   (Dec 28's reduction candidates) -> 1101
```

and `W \ R = C`, `R \ W = L`. Any per-code-point predicate `f` therefore satisfies `f(W) = f(R) − f(L) + f(C)`, because `W` is the disjoint union `(R \ L) ∪ C`.

## The answer

**The gap is 223, and it is exactly `carried(C) − carried(L)` = 238 − 15. The reconciliation closes with no unexplained remainder.**

```
carried(W) 418 = carried(R) 195 - carried(L) 15 + carried(C) 238
```

Both published figures are re-derived in today's program from the same sweep, so the 418 and the 195 are no longer taken on trust:

```
== the four sets over the same 12 blocks ==
  W = B \ L  (Dec 27 widen)  size 1361  any-carried  418   [GCB=Extend  178  InCB=Extend  178  InCB=Linker  0  InCB=Consonant  240]
  R = B \ C  (Dec 28 reduce) size 1101  any-carried  195   [GCB=Extend  192  InCB=Extend  186  InCB=Linker  6  InCB=Consonant    3]
  C = arc consonants         size  275  any-carried  238   [GCB=Extend    1  InCB=Extend    1  InCB=Linker  0  InCB=Consonant  237]
  L = arc linkers            size   15  any-carried   15   [GCB=Extend   15  InCB=Extend    9  InCB=Linker  6  InCB=Consonant    0]
```

Three things fall out of those four lines:

- **Every one of the arc's 15 linkers is already carried.** `L` shows `any-carried 15`: all 15 are `GCB=Extend`, 9 of them are also `InCB=Extend`, and 6 are the carried `InCB=Linker` code points — i.e. the arc's linker table *contains* the whole carried `InCB=Linker` table. That is why widening (`W`, which excludes `L`) shows `InCB=Linker 0`: the 6 linker code points are not among the 1361 *new* claims, because they were never outside the arc's table.
- **The arc's consonant table is 238/275 covered by the carried tables, and 237 of the 238 come from `InCB=Consonant`.** So the arc's consonant table is not an independent set: it is very nearly a subset of the carried `InCB=Consonant` table, with 37 code points missing.
- **The 37 missing code points are 36 Kannada plus one Malayalam.** Named individually by the program: the 36 arc Kannada consonants (`U+0C95..U+0CA8`, `U+0CAA..U+0CB3` minus `U+0CB4`, `U+0CB5..U+0CB9`, `U+0CDE`) and `U+0D04` (Malayalam letter vedan). Per block:

```
  U+0900..U+097F  consonants  53  any-carried  53  of which InCB=Consonant  53  "Devanagari"
  U+0980..U+09FF  consonants  35  any-carried  35  of which InCB=Consonant  35  "Bengali"
  U+0A80..U+0AFF  consonants  35  any-carried  35  of which InCB=Consonant  35  "Gujarati"
  U+0B00..U+0B7F  consonants  37  any-carried  37  of which InCB=Consonant  37  "Oriya"
  U+0C00..U+0C7F  consonants  39  any-carried  39  of which InCB=Consonant  39  "Telugu"
  U+0C80..U+0CFF  consonants  36  any-carried   0  of which InCB=Consonant   0  "Kannada"
  U+0D00..U+0D7F  consonants  40  any-carried  39  of which InCB=Consonant  38  "Malayalam"
```

- **One arc consonant is carried by the Extend tables but not by `InCB=Consonant`: `U+0D3E`, Malayalam letter dot reph.** The arc's consonant table calls it a consonant; `GCB=Extend` and `InCB=Extend` both name it. This is the table-level form of the `U+0D3E` shape flip that has been open since Dec 24 — the two table families disagree about this code point's role, and today is the first day the disagreement is visible as a counted, named row.

So Dec 27's 418 and Dec 28's 195 were never in tension: they are the same union-aware measurement over sets that differ by `C` (275 in, 238 of them carried) and `L` (15 out, 15 of them carried).

## Code worth keeping

One sweep function serves all four sets, because the four differ only in their membership predicate:

```cpp
template <typename Keep>
[[nodiscard]] Tally sweep(const std::vector<std::size_t>& ids, Keep keep) {
    Tally t;
    for (const std::size_t bi : ids) {
        const UnicodeBlock& blk = kUnicodeBlocks[bi];
        for (char32_t cp = blk.lo; cp <= blk.hi; ++cp) {
            if (!keep(cp)) continue;
            ++t.total;
            const bool g = in_table(kGcbExtend, cp);
            const bool e = in_table(kIncbExtend, cp);
            const bool l = in_table(kIncbLinker, cp);
            const bool c = in_table(kIncbConsonant, cp);
            if (g) ++t.gcb_extend;
            if (e) ++t.incb_extend;
            if (l) ++t.incb_linker;
            if (c) ++t.incb_consonant;
            if (g || e || l || c) ++t.any;
        }
    }
    return t;
}
```

`Tally::any` is the union and is **not** the sum of the four per-table counts — `GCB=Extend` and `InCB=Extend` overlap heavily (over `W`, the four counts sum to 596 against a union of 418). A program that added the four would have produced a plausible-looking number that means nothing.

The set identities are checked on materialised vectors rather than inferred from the counters:

```cpp
std::vector<char32_t> w_minus_r;
std::set_difference(vw.begin(), vw.end(), vr.begin(), vr.end(),
                    std::back_inserter(w_minus_r));
expect(w_minus_r == vc, "W \\ R is exactly the arc's consonant set C");
```

`vw`, `vr`, `vc` and `vl` are ascending without a sort because the block ids are sorted and the carried block table is sorted and disjoint; `std::set_difference` needs that, so `is_sorted` is asserted on the two big ones before it runs.

The reconciliation itself is computed, not asserted as a restatement:

```cpp
expect(r.any >= l.any, "carried(R) >= carried(L), so the subtraction cannot underflow");
const std::size_t gap = w.any - (r.any - l.any + c.any);
expect(gap == 0u, "carried(W) == carried(R) - carried(L) + carried(C)");
```

The `r.any >= l.any` guard is there because the identity is stated as a `size_t` subtraction; if the tables ever changed so that `R` carried fewer than `L`, the unsigned wrap would silently produce a number that passes `gap == 0` by accident.

## Verification

- Strict build: `clang++ -std=c++23 -O1 -g -Wall -Wextra -Wpedantic -Werror -Wshadow -Wconversion -Wsign-conversion` (Apple clang 21.0.0) — compiled clean, exit 0, zero warnings.
- Run: exit 0, **33 passed, 0 failed**. The assertions pin the carried tables (376/2198 `GCB=Extend`, 371/2192 `InCB=Extend`, 6/6 `InCB=Linker`), the block table's sortedness, the arc tables' row counts (30 consonant, 13 linker), their disjointness, the 12-block figure, the four set sizes (1361/1101/275/15), **both published carried figures** (418 over `W`, 195 over `R`), the identity, both set differences, the Kannada result, and the two named-outlier counts against the `C` tally.
- ASan+UBSan build of the same source: compiled clean, ran clean, **0** sanitizer diagnostics, and its captured output is byte-identical to the strict build's (`diff -q` → IDENTICAL).
- Binaries and captured output went to `/tmp` only (`/tmp/p1229_strict`, `/tmp/p1229_asan`, `/tmp/p1229_strict.out`, `/tmp/p1229_asan.out`); nothing compiled was staged.
- The editor's language server flags `No member named 'format' in namespace 'std'` on this file; that server is not configured for C++23. The `-std=c++23` clang++ build with `-Werror` is the build that counts and it is clean.

## Where we go next

1. **Dec 24's item (1) is still an unapplied one-commit job.** Nothing in today's program touches the header's under-specified sentence, so Dec 25's tripwire assertion is untouched and still armed.
2. **New: the Kannada hole is now the whole of the consonant gap except one code point.** Dec 28's item (3) asked whether UCD 16.0.0's `InCB=Consonant` really omits Kannada or the carried table is a filtered extract; today shows that question covers 36 of the 37 arc consonant code points no carried table names. It still cannot be settled from the headers alone — it needs the property file.
3. **New: `U+0D3E` is a consonant to the arc and an Extend code point to both carried Extend tables.** Dec 24's item (5) framed the `U+0D3E` shape flip as a question about real text; today shows it is already a disagreement between the tables, before any text is read. Whether the arc's consonant table is a different *kind* of table (a shape inventory rather than a property set) is unpriced.
4. **New: the arc's linker table contains all 6 carried `InCB=Linker` code points.** Today measures that containment (the `L` row) but does not say whether it is deliberate or coincidental — whether the arc was derived from the UCD linker table or built independently and happens to agree.
5. **Still open from Dec 26:** item (3) — `U+20D0..U+20F0` under-claims its block by 15 code points, and the carried headers carry property sets rather than an assigned-code-point set. Every "carried"/"unnamed" count in this arc inherits that limit: unnamed means "no carried table names it", not "unassigned".
6. **Still open from Dec 26:** item (4) — whether a per-block rule is worth having (Dec 27 showed widening is a no-op on the consonant and linker tables, Dec 28 showed reduction is not cheap); item (5) — Kannada `U+0CCD` as a tail code point of intersection row `U+0CCA..U+0CCD`; and Dec 24's item (4) — real Kannada prose.
