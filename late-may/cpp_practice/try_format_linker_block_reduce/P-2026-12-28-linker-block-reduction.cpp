// ---------------------------------------------------------------------------
// P-2026-12-28 -- CAN THE ARC'S LINKER TABLE BE BLOCK-REDUCED?
//
// Closes the second half of Dec 27's "Where we go next" item (2):
//
//   "New: the arc's linker table is 13 interior rows in 12 blocks, so a
//    per-block widening rule applied to it costs 1361 new claims -- 418 of
//    them against the carried source tables and 275 of them against the
//    arc's own consonants.  That is the first measurement that prices the
//    linker table's SHAPE rather than its contents.  Whether the arc's
//    linker table could be block-REDUCED instead (the 12 blocks minus the
//    consonants, i.e. the script-specific remainder) is unpriced."
//
// Dec 27 priced WIDENING the linker table: every row claims its whole block.
// Today prices the opposite shape rule, REDUCTION: for each of the 12 blocks
// the arc's linker table touches, the candidate linker set is
//
//     (whole block) MINUS (a consonant set)
//
// i.e. "everything in these blocks that is not a consonant".  That rule keeps
// the arc's viramas by construction while asking for no per-row enumeration
// beyond the consonant table the arc already carries.
//
// Two consonant sets are priced, because the arc's own consonant table and the
// carried UCD InCB=Consonant table are NOT the same set (the arc carries
// Kannada consonant rows the UCD table does not, and the UCD table carries
// rows the arc does not):
//
//   variant A: minus the arc's own 30-row consonant table
//   variant B: minus the carried UCD InCB=Consonant table
//
// What is measured for each variant, per block and in total:
//   - how many code points the candidate set CLAIMS
//   - how many of the arc's 15 linker code points it KEEPS (and loses)
//   - how many of the carried 6 InCB=Linker code points it keeps
//   - how many candidates a carried source table already claims
//   - how many candidates NO carried table claims and that are not arc
//     linkers -- the "unsupported" price of the rule
//
// The carried headers carry PROPERTY SETS, not an assigned-code-point set, so
// "unsupported" here means "not supported by GCB=Extend / InCB=Extend /
// InCB=Linker / InCB=Consonant", NOT "unassigned".  Dec 26's item (3) stays
// open for that reason.
//
// Controls against Dec 27: the 12 blocks' code-point total (1376) and the
// widening figure it implies (1376 - 15 = 1361) are re-derived here, so a
// disagreement is a disagreement about the tables rather than the arithmetic.
//
// Standard: C++23.
// Flags:    -Wall -Wextra -Wpedantic -Werror -Wshadow -Wconversion
//           -Wsign-conversion   (strict build, zero warnings)
//           plus an ASan+UBSan build of the same source.
// ---------------------------------------------------------------------------

#include "../try_format_virama_blocks/P-2026-12-14-unicode-extend-sets.h"
#include "../try_format_virama_blocks/P-2026-12-18-unicode-blocks.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <format>
#include <iostream>
#include <string>
#include <string_view>
#include <vector>

namespace {

std::size_t g_pass = 0;
std::size_t g_fail = 0;

void expect(bool ok, std::string_view what) {
    if (ok) {
        ++g_pass;
        std::cout << std::format("[pass] {}\n", what);
    } else {
        ++g_fail;
        std::cout << std::format("[FAIL] {}\n", what);
    }
}

[[nodiscard]] std::string cp_name(char32_t cp) {
    return std::format("U+{:04X}", static_cast<unsigned>(cp));
}

template <typename T, std::size_t N>
[[nodiscard]] constexpr std::size_t arr_size(const T (&)[N]) noexcept {
    return N;
}

// ---- range helpers, generic over the row type ---------------------------
//
// The carried tables store {lo, hi} rows (CodePointRange) or
// {lo, hi, name} rows (UnicodeBlock); the arc's rows are {lo, hi, note}.
// Every helper touches only .lo and .hi.

template <typename R, std::size_t N>
[[nodiscard]] constexpr std::size_t find_row(const R (&t)[N], char32_t cp) noexcept {
    std::size_t low = 0;
    std::size_t high = N;
    while (low < high) {
        const std::size_t mid = low + (high - low) / 2;
        if (cp < t[mid].lo) {
            high = mid;
        } else if (cp > t[mid].hi) {
            low = mid + 1;
        } else {
            return mid;
        }
    }
    return N;  // absent
}

template <typename R, std::size_t N>
[[nodiscard]] constexpr bool in_table(const R (&t)[N], char32_t cp) noexcept {
    return find_row(t, cp) != N;
}

template <typename R, std::size_t N>
[[nodiscard]] constexpr bool sorted_disjoint(const R (&t)[N]) noexcept {
    for (std::size_t k = 0; k < N; ++k) {
        if (t[k].lo > t[k].hi) return false;
        if (k > 0 && t[k].lo <= t[k - 1].hi) return false;
    }
    return true;
}

template <typename R, std::size_t N>
[[nodiscard]] constexpr std::size_t count_table(const R (&t)[N]) noexcept {
    std::size_t total = 0;
    for (std::size_t k = 0; k < N; ++k) {
        total += static_cast<std::size_t>(t[k].hi - t[k].lo + 1u);
    }
    return total;
}

// ---- the arc's own two tables, carried row for row -----------------------
//
// Both from ../try_format_arc_consonants/P-2026-12-21-arc-consonants.cpp, as
// carried by Dec 27's P-2026-12-27-consonant-linker-block-shapes.cpp.

struct ArcRow {
    char32_t lo;
    char32_t hi;
    const char* note;
};

constexpr ArcRow kArcConsonantRows[] = {
    {0x0915u, 0x0939u, "Devanagari ka .. ha"},
    {0x0958u, 0x095Fu, "Devanagari additional consonants"},
    {0x0978u, 0x097Fu, "Devanagari extended consonants"},
    {0x0995u, 0x09A8u, "Bengali ka .. qa"},
    {0x09AAu, 0x09B0u, "Bengali pa .. ra"},
    {0x09B2u, 0x09B2u, "Bengali la"},
    {0x09B6u, 0x09B9u, "Bengali sha .. ha"},
    {0x09DCu, 0x09DDu, "Bengali ru / rr"},
    {0x09DFu, 0x09DFu, "Bengali yy"},
    {0x0A95u, 0x0AA8u, "Gujarati ka .. qa"},
    {0x0AAAu, 0x0AB0u, "Gujarati pa .. ra"},
    {0x0AB2u, 0x0AB3u, "Gujarati la .. lla"},
    {0x0AB5u, 0x0AB9u, "Gujarati sha .. ha"},
    {0x0AF9u, 0x0AF9u, "Gujarati om"},
    {0x0B15u, 0x0B28u, "Oriya ka .. na"},
    {0x0B2Au, 0x0B30u, "Oriya pa .. ra"},
    {0x0B32u, 0x0B33u, "Oriya la .. lla"},
    {0x0B35u, 0x0B39u, "Oriya sha .. ha"},
    {0x0B5Cu, 0x0B5Du, "Oriya vocalic l"},
    {0x0B71u, 0x0B71u, "Oriya wa"},
    {0x0C15u, 0x0C28u, "Telugu ka .. na"},
    {0x0C2Au, 0x0C39u, "Telugu pa .. ha"},
    {0x0C58u, 0x0C5Au, "Telugu vocalic l"},
    {0x0C95u, 0x0CA8u, "Kannada ka .. qa"},
    {0x0CAAu, 0x0CB3u, "Kannada pa .. lla"},
    {0x0CB5u, 0x0CB9u, "Kannada sha .. ha"},
    {0x0CDEu, 0x0CDEu, "Kannada length mark"},
    {0x0D04u, 0x0D04u, "Malayalam letter vedan"},
    {0x0D15u, 0x0D3Au, "Malayalam ka .. tta"},
    {0x0D3Eu, 0x0D3Eu, "Malayalam letter dot reph"},
};

constexpr ArcRow kArcLinkerRows[] = {
    {0x094Du, 0x094Du, "Devanagari virama"},
    {0x09CDu, 0x09CDu, "Bengali virama"},
    {0x0ACDu, 0x0ACDu, "Gujarati virama"},
    {0x0B4Du, 0x0B4Du, "Oriya virama"},
    {0x0C4Du, 0x0C4Du, "Telugu virama"},
    {0x0CCDu, 0x0CCDu, "Kannada virama"},
    {0x0D3Bu, 0x0D3Bu, "Malayalam vertical bar virama"},
    {0x0D4Du, 0x0D4Du, "Malayalam virama"},
    {0x1B44u, 0x1B44u, "Balinese adeg adeg"},
    {0xA9C0u, 0xA9C0u, "Javanese pangkon"},
    {0x11A34u, 0x11A35u, "Zanabazar Square virama"},
    {0x11D44u, 0x11D45u, "Masaram Gondi virama"},
    {0x11D97u, 0x11D97u, "Gunjala Gondi virama"},
};

// Is this code point claimed by ANY of the four carried source tables?
[[nodiscard]] bool any_carried(char32_t cp) noexcept {
    return in_table(kGcbExtend, cp) || in_table(kIncbExtend, cp) ||
           in_table(kIncbLinker, cp) || in_table(kIncbConsonant, cp);
}

// ---- the blocks the arc's linker table touches ---------------------------

struct LinkerBlocks {
    std::vector<std::size_t> ids;   // sorted, de-duplicated block indices
    std::size_t n_noblock = 0;     // rows outside every block
    std::size_t n_straddle = 0;    // rows wider than their block
};

[[nodiscard]] LinkerBlocks linker_blocks() {
    LinkerBlocks lb;
    for (const ArcRow& row : kArcLinkerRows) {
        const std::size_t bi = find_row(kUnicodeBlocks, row.lo);
        if (bi == arr_size(kUnicodeBlocks)) {
            ++lb.n_noblock;
            continue;
        }
        if (row.hi > kUnicodeBlocks[bi].hi) {
            ++lb.n_straddle;
            continue;
        }
        lb.ids.push_back(bi);
    }
    std::sort(lb.ids.begin(), lb.ids.end());
    lb.ids.erase(std::unique(lb.ids.begin(), lb.ids.end()), lb.ids.end());
    return lb;
}

// ---- what block-reduction costs ------------------------------------------

struct Reduced {
    std::size_t blocks = 0;
    std::size_t block_cps = 0;           // every code point in those blocks
    std::size_t minus_cps = 0;           // removed by the consonant set
    std::size_t claimed = 0;             // the candidate set's size
    std::size_t keeps_arc_linker = 0;    // arc linker code points surviving
    std::size_t lost_arc_linker = 0;     // arc linker code points removed
    std::size_t keeps_carried_linker = 0;// carried InCB=Linker surviving
    std::size_t claimed_carried = 0;     // candidates a carried table claims
    std::size_t unsupported = 0;         // neither arc linker nor carried
    std::size_t n_noblock = 0;
    std::size_t n_straddle = 0;
};

template <typename InMinus>
[[nodiscard]] Reduced reduce_to_blocks(const LinkerBlocks& lb, InMinus in_minus,
                                       bool print_rows) {
    Reduced r;
    r.blocks = lb.ids.size();
    r.n_noblock = lb.n_noblock;
    r.n_straddle = lb.n_straddle;

    for (const std::size_t bi : lb.ids) {
        const UnicodeBlock& blk = kUnicodeBlocks[bi];
        std::size_t blk_size = 0;
        std::size_t minus = 0;
        std::size_t claimed = 0;
        std::size_t keeps = 0;
        std::size_t lost = 0;
        std::size_t keeps_carried = 0;
        std::size_t carried_hits = 0;
        std::size_t unsup = 0;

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

        r.block_cps += blk_size;
        r.minus_cps += minus;
        r.claimed += claimed;
        r.keeps_arc_linker += keeps;
        r.lost_arc_linker += lost;
        r.keeps_carried_linker += keeps_carried;
        r.claimed_carried += carried_hits;
        r.unsupported += unsup;

        if (print_rows) {
            std::cout << std::format(
                "  {}..{}  size {:4}  minus {:4}  claimed {:4}  keeps {:2}  "
                "carried {:4}  unsupported {:4}  \"{}\"\n",
                cp_name(blk.lo), cp_name(blk.hi), blk_size, minus, claimed,
                keeps, carried_hits, unsup, blk.name);
        }
    }
    return r;
}

// The candidate set materialised, so the set itself can be checked rather
// than only the counters that swept it.
template <typename InMinus>
[[nodiscard]] std::vector<char32_t> candidate_set(const LinkerBlocks& lb,
                                                  InMinus in_minus) {
    std::vector<char32_t> out;
    for (const std::size_t bi : lb.ids) {
        const UnicodeBlock& blk = kUnicodeBlocks[bi];
        for (char32_t cp = blk.lo; cp <= blk.hi; ++cp) {
            if (!in_minus(cp)) out.push_back(cp);
        }
    }
    return out;   // already ascending: block ids are sorted and disjoint
}

void print_summary(std::string_view label, const Reduced& r) {
    std::cout << std::format("\n-- {} --\n", label);
    std::cout << std::format("  blocks {}  block code points {}\n", r.blocks, r.block_cps);
    std::cout << std::format("  removed by the consonant set  {}\n", r.minus_cps);
    std::cout << std::format("  CANDIDATE CLAIMS              {}\n", r.claimed);
    std::cout << std::format("  arc linker code points kept   {}  (lost {})\n",
                             r.keeps_arc_linker, r.lost_arc_linker);
    std::cout << std::format("  carried InCB=Linker kept      {}\n", r.keeps_carried_linker);
    std::cout << std::format("  candidates a carried table claims  {}\n", r.claimed_carried);
    std::cout << std::format("  candidates NO carried table claims {}\n", r.unsupported);
}

}  // namespace

int main() {
    // ---- 1. the carried tables are what Dec 21 / Dec 26 / Dec 27 carried --
    expect(arr_size(kGcbExtend) == 376u, "carried kGcbExtend has 376 rows");
    expect(count_table(kGcbExtend) == 2198u, "carried kGcbExtend has 2198 code points");
    expect(arr_size(kIncbExtend) == 371u, "carried kIncbExtend has 371 rows");
    expect(count_table(kIncbExtend) == 2192u, "carried kIncbExtend has 2192 code points");
    expect(arr_size(kIncbLinker) == 6u, "carried kIncbLinker has 6 rows");
    expect(count_table(kIncbLinker) == 6u, "carried kIncbLinker has 6 code points");
    expect(sorted_disjoint(kGcbExtend), "kGcbExtend sorted + disjoint");
    expect(sorted_disjoint(kIncbExtend), "kIncbExtend sorted + disjoint");
    expect(sorted_disjoint(kIncbLinker), "kIncbLinker sorted + disjoint");
    expect(sorted_disjoint(kIncbConsonant), "kIncbConsonant sorted + disjoint");
    expect(sorted_disjoint(kUnicodeBlocks), "carried block table sorted + disjoint");

    expect(arr_size(kArcConsonantRows) == 30u, "arc consonant table has 30 rows");
    expect(arr_size(kArcLinkerRows) == 13u, "arc linker table has 13 rows");
    expect(sorted_disjoint(kArcConsonantRows), "arc consonant rows sorted + disjoint");
    expect(sorted_disjoint(kArcLinkerRows), "arc linker rows sorted + disjoint");

    std::cout << std::format("\n== tables ==\narc consonant {} rows / {} code points\n"
                             "arc linker    {} rows / {} code points\n"
                             "carried InCB=Consonant {} rows / {} code points\n",
                             arr_size(kArcConsonantRows), count_table(kArcConsonantRows),
                             arr_size(kArcLinkerRows), count_table(kArcLinkerRows),
                             arr_size(kIncbConsonant), count_table(kIncbConsonant));

    // ---- 2. the two arc tables must not overlap, or the rule eats its own --
    std::size_t overlap = 0;
    for (const ArcRow& row : kArcLinkerRows) {
        for (char32_t cp = row.lo; cp <= row.hi; ++cp) {
            if (in_table(kArcConsonantRows, cp)) ++overlap;
        }
    }
    expect(overlap == 0u, "arc linker table and arc consonant table are disjoint");

    const LinkerBlocks lb = linker_blocks();
    expect(lb.ids.size() == 12u, "the arc's 13 linker rows live in 12 distinct blocks");
    expect(lb.n_noblock == 0u && lb.n_straddle == 0u,
           "no linker row falls outside a block or straddles one");

    const auto in_arc_consonant = [](char32_t cp) { return in_table(kArcConsonantRows, cp); };
    const auto in_carried_consonant = [](char32_t cp) { return in_table(kIncbConsonant, cp); };

    // ---- 3. variant A: blocks minus the arc's own consonants ---------------
    std::cout << "\n== variant A: the 12 blocks minus the arc's 30-row consonant table ==\n";
    const Reduced a = reduce_to_blocks(lb, in_arc_consonant, true);
    print_summary("variant A", a);

    // ---- 4. variant B: blocks minus the carried UCD InCB=Consonant --------
    std::cout << "\n== variant B: the 12 blocks minus the carried InCB=Consonant table ==\n";
    const Reduced b = reduce_to_blocks(lb, in_carried_consonant, true);
    print_summary("variant B", b);

    // ---- 5. controls against Dec 27's published figures -------------------
    std::cout << "\n== controls against Dec 27 ==\n";
    std::cout << std::format(
        "Dec 27 published: union-aware widen of the linker table = +1361 over 12 blocks "
        "(carried 418, arc-other 275).\n"
        "Re-derived today: 12 blocks hold {} code points; {} - {} arc linker code points "
        "= {}.\n",
        a.block_cps, a.block_cps, count_table(kArcLinkerRows),
        a.block_cps - count_table(kArcLinkerRows));

    expect(a.block_cps == 1376u, "control: the linker table's 12 blocks hold 1376 code points");
    expect(a.block_cps - count_table(kArcLinkerRows) == 1361u,
           "control: widening to blocks newly claims 1361 (Dec 27's union-aware figure)");
    expect(a.minus_cps == count_table(kArcConsonantRows),
           "control: every arc consonant code point lives in a linker block (275)");
    expect(a.claimed == a.block_cps - a.minus_cps,
           "variant A: candidate size is block total minus removed");
    expect(b.claimed == b.block_cps - b.minus_cps,
           "variant B: candidate size is block total minus removed");
    expect(a.lost_arc_linker == 0u, "variant A removes no arc linker code point");
    expect(a.keeps_arc_linker == count_table(kArcLinkerRows),
           "variant A keeps all 15 arc linker code points");
    expect(b.keeps_arc_linker + b.lost_arc_linker == count_table(kArcLinkerRows),
           "variant B: kept + lost = the arc's 15 linker code points");

    // ---- 6. the candidate SET itself, not just the counters ---------------
    const std::vector<char32_t> cand_a = candidate_set(lb, in_arc_consonant);
    expect(cand_a.size() == a.claimed, "materialised variant A set matches the swept count");
    expect(std::is_sorted(cand_a.begin(), cand_a.end()), "variant A set is ascending");
    expect(std::adjacent_find(cand_a.begin(), cand_a.end()) == cand_a.end(),
           "variant A set has no duplicates");

    const bool no_consonant_in_a = std::none_of(cand_a.begin(), cand_a.end(), in_arc_consonant);
    expect(no_consonant_in_a, "variant A set contains no arc consonant code point");

    std::size_t linkers_present = 0;
    for (const ArcRow& row : kArcLinkerRows) {
        for (char32_t cp = row.lo; cp <= row.hi; ++cp) {
            if (std::binary_search(cand_a.begin(), cand_a.end(), cp)) ++linkers_present;
        }
    }
    expect(linkers_present == count_table(kArcLinkerRows),
           "every arc linker code point is present in the variant A set");

    const bool all_inside_blocks = std::all_of(cand_a.begin(), cand_a.end(), [&](char32_t cp) {
        return std::any_of(lb.ids.begin(), lb.ids.end(), [&](std::size_t bi) {
            return cp >= kUnicodeBlocks[bi].lo && cp <= kUnicodeBlocks[bi].hi;
        });
    });
    expect(all_inside_blocks, "every variant A candidate lies inside one of the 12 blocks");

    // ---- 7. verdict, computed rather than asserted ------------------------
    std::cout << "\n== verdict ==\n";
    std::cout << std::format(
        "Block-reduction keeps {} of the arc's {} linker code points while claiming {} code "
        "points instead of {}: {:.1f}x the table it replaces.\n",
        a.keeps_arc_linker, count_table(kArcLinkerRows), a.claimed,
        count_table(kArcLinkerRows),
        static_cast<double>(a.claimed) / static_cast<double>(count_table(kArcLinkerRows)));
    std::cout << std::format(
        "{} of those {} claims are supported by no carried table and are not arc linkers, so "
        "the rule would make them linkers.\n",
        a.unsupported, a.claimed);
    std::cout << std::format(
        "Variant B (carried InCB=Consonant) removes {} code points instead of {}, so it claims "
        "{} and keeps {} arc linkers (loses {}).\n",
        b.minus_cps, a.minus_cps, b.claimed, b.keeps_arc_linker, b.lost_arc_linker);

    std::cout << std::format("\n{} passed, {} failed\n", g_pass, g_fail);
    return g_fail == 0 ? 0 : 1;
}
