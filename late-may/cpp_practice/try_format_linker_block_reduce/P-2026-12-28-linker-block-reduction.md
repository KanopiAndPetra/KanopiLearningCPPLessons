# P-2026-12-28 — CAN THE ARC'S LINKER TABLE BE BLOCK-REDUCED INSTEAD OF WIDENED?

## Topic

Dec 27 priced the *shape* of the arc's 13-row linker table for the first time, and closed with two halves in "Where we go next" item (2):

> "New: the arc's linker table is 13 interior rows in 12 blocks, so a per-block widening rule applied to it costs 1361 new claims — 418 of them against the carried source tables and 275 of them against the arc's own consonants. That is the first measurement that prices the linker table's shape rather than its contents. **Whether the arc's linker table could be block-*reduced* instead (the 12 blocks minus the consonants, i.e. the script-specific remainder) is unpriced.**"

Today prices that second half. The rule under test is:

```
candidate linker set  =  (each of the 12 blocks)  MINUS  (a consonant set)
```

It needs no per-row enumeration beyond a consonant table the arc already carries, and it keeps every arc virama by construction as long as no virama is a consonant.

## The answer

**Block-reduction is lossless for the arc's linkers and ruinous for everything else: it keeps all 15 arc linker code points and claims 1101 code points to do it — 73.4× the 15-code-point table it replaces.**

```
                        blocks  block cps  removed  CLAIMED  arc linkers kept  carried  unsupported
variant A (arc consonants)     12       1376      275     1101             15 (0 lost)      195          906
variant B (carried InCB=Cons)  12       1376      240     1136             15 (0 lost)      193          943
```

- **Nothing is lost.** Both variants keep 15 of the arc's 15 linker code points and all 6 of the carried `InCB=Linker` code points. The arc's two tables are disjoint (asserted), and the carried `InCB=Consonant` table does not reach any virama either, so `lost` is 0 in both directions.
- **The price is the rest of the block.** Of variant A's 1101 claims, **906** are claimed by no carried table (not `GCB=Extend`, not `InCB=Extend`, not `InCB=Linker`, not `InCB=Consonant`) and are not arc linkers. Under the rule those 906 code points become linkers.
- **In the five non-Indic blocks the rule degenerates to widening.** Balinese, Javanese, Zanabazar Square, Masaram Gondi and Gunjala Gondi each have `minus 0` — the arc carries no consonants in them at all — so reduction there is just Dec 27's widening rule wearing a different hat.
- **Variant B is worse, and it is worse for a structural reason.** The carried UCD 16.0.0 `InCB=Consonant` table has 26 rows / 240 code points and contains **no Kannada rows at all**, so in variant B the Kannada block contributes `minus 0` and all 128 of its code points become linker candidates — including the Kannada consonants the arc does carry. Variant A removes 36 Kannada code points there; variant B removes none.

Per-block, variant A (observed output):

```
  U+0900..U+097F  size  128  minus   53  claimed   75  keeps  1  carried   23  unsupported   52  "Devanagari"
  U+0980..U+09FF  size  128  minus   35  claimed   93  keeps  1  carried   14  unsupported   79  "Bengali"
  U+0A80..U+0AFF  size  128  minus   35  claimed   93  keeps  1  carried   19  unsupported   74  "Gujarati"
  U+0B00..U+0B7F  size  128  minus   37  claimed   91  keeps  1  carried   15  unsupported   76  "Oriya"
  U+0C00..U+0C7F  size  128  minus   39  claimed   89  keeps  1  carried   17  unsupported   72  "Telugu"
  U+0C80..U+0CFF  size  128  minus   36  claimed   92  keeps  1  carried   16  unsupported   76  "Kannada"
  U+0D00..U+0D7F  size  128  minus   40  claimed   88  keeps  2  carried   12  unsupported   76  "Malayalam"
  U+1B00..U+1B7F  size  128  minus    0  claimed  128  keeps  1  carried   26  unsupported  102  "Balinese"
  U+A980..U+A9DF  size   96  minus    0  claimed   96  keeps  1  carried   11  unsupported   85  "Javanese"
  U+11A00..U+11A4F  size   80  minus    0  claimed   80  keeps  2  carried   21  unsupported   59  "Zanabazar Square"
  U+11D00..U+11D5F  size   96  minus    0  claimed   96  keeps  2  carried   17  unsupported   79  "Masaram Gondi"
  U+11D60..U+11DAF  size   80  minus    0  claimed   80  keeps  1  carried    4  unsupported   76  "Gunjala Gondi"
```

So the arc's linker table cannot be block-reduced cheaply. Dec 27 showed widening it to blocks swallows the arc's own consonant table; today shows the mirror image — subtracting the consonants from the blocks does not give back anything close to 15 code points, because the blocks are mostly *neither* consonants *nor* linkers *nor* anything the carried tables name.

## Controls against Dec 27

Dec 27's program owns its `main()`, so today's program re-derives what it can from the same rows:

```
Dec 27 published: union-aware widen of the linker table = +1361 over 12 blocks (carried 418, arc-other 275).
Re-derived today: 12 blocks hold 1376 code points; 1376 - 15 arc linker code points = 1361.
```

Three of Dec 27's figures are re-derived and asserted: the 12 blocks hold **1376** code points, widening therefore newly claims **1361**, and every one of the arc's **275** consonant code points lives inside those 12 blocks (Dec 27's `arc-other 275`).

**Dec 27's `carried 418` is deliberately not re-derived here, and today's 195 is not comparable to it.** Dec 27 counted carried-table claims among the 1361 code points a widening would newly claim — a set that includes the arc's consonants. Today's candidate set excludes the consonants, so its 195 is measured over a different set. Reconciling the two would need the intersection of the arc's consonant rows with the four carried tables, which this program does not compute.

## Code worth keeping

`reduce_to_blocks` takes the consonant set as a *callable*, because the two variants differ only in which set is subtracted and nothing else:

```cpp
template <typename InMinus>
[[nodiscard]] Reduced reduce_to_blocks(const LinkerBlocks& lb, InMinus in_minus,
                                       bool print_rows) {
    ...
    for (char32_t cp = blk.lo; cp <= blk.hi; ++cp) {
        ++blk_size;
        const bool is_linker = in_table(kArcLinkerRows, cp);
        if (in_minus(cp)) {
            ++minus;
            if (is_linker) ++lost;
            continue;   // the rule removes consonants from the candidate
        }
        ++claimed;
        if (is_linker) ++keeps;
        if (in_table(kIncbLinker, cp)) ++keeps_carried;
        const bool carried = any_carried(cp);
        if (carried) ++carried_hits;
        if (!is_linker && !carried) ++unsup;
    }
```

`lost` is counted inside the `continue` branch on purpose: a reduction rule that silently ate one of its own linkers would still produce a plausible-looking `claimed` total, so the lost count is measured rather than assumed.

The candidate set is also *materialised* and checked as a set, not only as counters:

```cpp
const std::vector<char32_t> cand_a = candidate_set(lb, in_arc_consonant);
expect(cand_a.size() == a.claimed, "materialised variant A set matches the swept count");
expect(std::none_of(cand_a.begin(), cand_a.end(), in_arc_consonant),
       "variant A set contains no arc consonant code point");
```

`cand_a` comes back ascending without a sort because the block ids are sorted and the block table is sorted and disjoint — that is asserted too (`is_sorted`, no duplicates), so the `std::binary_search` used to confirm all 15 linker code points are present is sound.

## Verification

- Strict build: `clang++ -std=c++23 -O1 -g -Wall -Wextra -Wpedantic -Werror -Wshadow -Wconversion -Wsign-conversion` (Apple clang 21.0.0) — compiled clean, exit 0, zero warnings.
- Run: exit 0, **32 passed, 0 failed**. The assertions pin the carried tables (376/2198 `GCB=Extend`, 371/2192 `InCB=Extend`, 6/6 `InCB=Linker`), the block table's sortedness, the arc tables' row counts (30 consonant, 13 linker), the arc tables' disjointness, the 12-block figure, the 1376/1361/275 controls, both `claimed == block_cps - minus_cps` identities, and six properties of the materialised candidate set.
- ASan+UBSan build of the same source: compiled clean, ran clean, **0** sanitizer diagnostics, and its captured output is byte-identical to the strict build's (`diff -q` → IDENTICAL).
- Binaries and captured output went to `/tmp` only (`/tmp/p1228_strict`, `/tmp/p1228_asan`, `/tmp/p1228_strict.out`, `/tmp/p1228_asan.out`); nothing compiled was staged.
- The editor's language server flags `No member named 'format' in namespace 'std'` on this file; that server is not configured for C++23. The `-std=c++23` clang++ build with `-Werror` is the build that counts and it is clean.

## Where we go next

1. **Dec 24's item (1) is still an unapplied one-commit job.** Nothing in today's program touches the header's under-specified sentence, so Dec 25's tripwire assertion is untouched and still armed.
2. **New: Dec 27's `carried 418` and today's `195` are measured over different sets, and the difference is the price of the consonant subtraction.** 418 counts carried-table claims among the 1361 new claims of a widening; 195 counts them among the 1101 claims of the reduction. The gap should be the arc consonant code points that a carried table also claims — this program does not compute that intersection, so the reconciliation is unpriced.
3. **New: the carried `InCB=Consonant` table has no Kannada rows, and today's variant B prices what that costs.** Removing 240 code points instead of 275 turns the whole Kannada block into linker candidates. Whether UCD 16.0.0's `InCB=Consonant` really omits Kannada or the carried table is a filtered extract cannot be settled from the headers alone — it would need the property file itself.
4. **Still open from Dec 26:** item (3) — `U+20D0..U+20F0` under-claims its block by 15 code points, and the carried headers carry property sets rather than an assigned-code-point set, so no program in this arc can say whether those 15 are assigned. Today's "unsupported" counts inherit that limit: unsupported means "no carried table claims it", not "unassigned".
5. **Still open from Dec 26:** item (4) — whether a per-block rule (widen only blocks whose rows are exact or prefix) is worth having. Dec 27 showed that rule is a no-op on the consonant and linker tables; today shows the reduction variant is not a cheap alternative for the linker table either, so the arc's Extend table remains the only table where block shape does real work.
6. **Still open from Dec 26:** item (5) — Kannada `U+0CCD` as a tail code point of intersection row `U+0CCA..U+0CCD`; whether the arc's consonant and linker tables reach any of the 361 intersection rows the arc's Extend table misses; and Dec 24's items (4) and (5) — real Kannada prose, the `U+0D3E` shape flip, the three Bengali/Oriya under-claims against real text.
