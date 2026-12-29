// ---------------------------------------------------------------------------
// P-2026-12-29 -- RECONCILING DEC 27'S 418 WITH DEC 28'S 195
//
// Closes Dec 28's "Where we go next" item (2):
//
//   "New: Dec 27's `carried 418` and today's `195` are measured over different
//    sets, and the difference is the price of the consonant subtraction.  418
//    counts carried-table claims among the 1361 new claims of a widening; 195
//    counts them among the 1101 claims of the reduction.  The gap should be
//    the arc consonant code points that a carried table also claims -- this
//    program does not compute that intersection, so the reconciliation is
//    unpriced."
//
// Let B = the code points of the 12 blocks the arc's linker table touches
// (1376).  Let L = the arc's 15 linker code points and C = the arc's 275
// consonant code points.  Dec 28 asserted L and C are disjoint and that C is
// entirely inside B, so:
//
//     W = B \ L   (Dec 27's WIDENING candidates)  -> 1361
//     R = B \ C   (Dec 28's REDUCTION candidates) -> 1101
//
// W \ R = C and R \ W = L, so W is the disjoint union (R \ L) + C and any
// per-code-point predicate f satisfies
//
//     f(W) = f(R) - f(L) + f(C)
//
// Applied to f = "a carried table claims this code point", with
// f(W) = 418 and f(R) = 195, the reconciliation the arc never priced is:
//
//     carried(C) - carried(L) = 418 - 195 = 223
//
// This program computes carried(C) and carried(L) directly rather than
// inferring them, and re-derives BOTH published figures (418 over W, 195 over
// R) from the same sweep so a disagreement is about the tables, not the
// arithmetic.  The set identities W \ R = C and R \ W = L are checked on
// materialised sorted vectors with std::set_difference, not assumed.
//
// The carried headers carry PROPERTY SETS, not an assigned-code-point set, so
// "a carried table claims it" means "GCB=Extend / InCB=Extend / InCB=Linker /
// InCB=Consonant names it", NOT "it is assigned".  Dec 26's item (3) stays
// open for that reason.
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
#include <iterator>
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

// ---- range helpers, generic over the row type -----------------------------
//
// The carried tables store {lo, hi} rows (CodePointRange) or {lo, hi, name}
// rows (UnicodeBlock); the arc's rows are {lo, hi, note}.  Every helper
// touches only .lo and .hi.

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

// ---- the arc's own two tables, carried row for row from Dec 28 ------------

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

// ---- the 12 blocks the arc's linker table touches -------------------------

struct LinkerBlocks {
    std::vector<std::size_t> ids;  // sorted, de-duplicated block indices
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

// ---- one sweep, four tallies ----------------------------------------------
//
// `any` is NOT the sum of the four per-table counts: a code point can be
// named by more than one carried table (GCB=Extend and InCB=Extend overlap
// heavily), so the union has to be measured rather than added up.

struct Tally {
    std::size_t total = 0;          // code points in the swept set
    std::size_t gcb_extend = 0;
    std::size_t incb_extend = 0;
    std::size_t incb_linker = 0;
    std::size_t incb_consonant = 0;
    std::size_t any = 0;            // claimed by at least one carried table
};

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

template <typename Keep>
[[nodiscard]] std::vector<char32_t> materialise(const std::vector<std::size_t>& ids,
                                                Keep keep) {
    std::vector<char32_t> out;
    for (const std::size_t bi : ids) {
        const UnicodeBlock& blk = kUnicodeBlocks[bi];
        for (char32_t cp = blk.lo; cp <= blk.hi; ++cp) {
            if (keep(cp)) out.push_back(cp);
        }
    }
    return out;  // ascending: block ids are sorted and the block table disjoint
}

void print_tally(std::string_view label, const Tally& t) {
    std::cout << std::format(
        "  {:<26} size {:4}  any-carried {:4}   [GCB=Extend {:4}  InCB=Extend {:4}  "
        "InCB=Linker {:2}  InCB=Consonant {:4}]\n",
        label, t.total, t.any, t.gcb_extend, t.incb_extend, t.incb_linker,
        t.incb_consonant);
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

    const std::size_t n_linker = count_table(kArcLinkerRows);
    const std::size_t n_cons = count_table(kArcConsonantRows);

    const LinkerBlocks lb = linker_blocks();
    expect(lb.ids.size() == 12u, "the arc's 13 linker rows live in 12 distinct blocks");
    expect(lb.n_noblock == 0u && lb.n_straddle == 0u,
           "no linker row falls outside a block or straddles one");

    const auto in_cons = [](char32_t cp) { return in_table(kArcConsonantRows, cp); };
    const auto in_link = [](char32_t cp) { return in_table(kArcLinkerRows, cp); };

    // ---- 2. the two arc tables are disjoint (Dec 28's control, re-derived) -
    std::size_t overlap = 0;
    for (const ArcRow& row : kArcLinkerRows) {
        for (char32_t cp = row.lo; cp <= row.hi; ++cp) {
            if (in_cons(cp)) ++overlap;
        }
    }
    expect(overlap == 0u, "arc linker table and arc consonant table are disjoint");

    // ---- 3. the four sets, swept with one function -----------------------
    const Tally w = sweep(lb.ids, [&](char32_t cp) { return !in_link(cp); });
    const Tally r = sweep(lb.ids, [&](char32_t cp) { return !in_cons(cp); });
    const Tally c = sweep(lb.ids, in_cons);
    const Tally l = sweep(lb.ids, in_link);

    std::cout << "\n== the four sets over the same 12 blocks ==\n";
    print_tally("W = B \\ L  (Dec 27 widen)", w);
    print_tally("R = B \\ C  (Dec 28 reduce)", r);
    print_tally("C = arc consonants", c);
    print_tally("L = arc linkers", l);

    expect(w.total == 1361u, "W holds 1361 code points (Dec 27's widening figure)");
    expect(r.total == 1101u, "R holds 1101 code points (Dec 28's variant A)");
    expect(c.total == n_cons, "every arc consonant code point lies in the 12 blocks (275)");
    expect(l.total == n_linker, "every arc linker code point lies in the 12 blocks (15)");

    // ---- 4. both published carried figures, re-derived --------------------
    expect(w.any == 418u, "re-derived: Dec 27's carried 418 over W");
    expect(r.any == 195u, "re-derived: Dec 28's carried 195 over R");

    // ---- 5. the identity that reconciles them ----------------------------
    expect(r.any >= l.any, "carried(R) >= carried(L), so the subtraction cannot underflow");
    const std::size_t gap = w.any - (r.any - l.any + c.any);
    expect(gap == 0u, "carried(W) == carried(R) - carried(L) + carried(C)");

    std::cout << "\n== the reconciliation ==\n";
    std::cout << std::format(
        "carried(W) {} = carried(R) {} - carried(L) {} + carried(C) {}\n",
        w.any, r.any, l.any, c.any);
    std::cout << std::format(
        "the price of the consonant subtraction: carried(C) - carried(L) = {} - {} = {}\n",
        c.any, l.any, c.any - l.any);

    // ---- 6. the set identities on materialised vectors --------------------
    const std::vector<char32_t> vw = materialise(lb.ids, [&](char32_t cp) { return !in_link(cp); });
    const std::vector<char32_t> vr = materialise(lb.ids, [&](char32_t cp) { return !in_cons(cp); });
    const std::vector<char32_t> vc = materialise(lb.ids, in_cons);
    const std::vector<char32_t> vl = materialise(lb.ids, in_link);

    expect(std::is_sorted(vw.begin(), vw.end()) && std::is_sorted(vr.begin(), vr.end()),
           "materialised W and R are ascending");
    expect(vw.size() == w.total && vr.size() == r.total,
           "materialised sizes match the swept counts");

    std::vector<char32_t> w_minus_r;
    std::set_difference(vw.begin(), vw.end(), vr.begin(), vr.end(),
                        std::back_inserter(w_minus_r));
    expect(w_minus_r == vc, "W \\ R is exactly the arc's consonant set C");

    std::vector<char32_t> r_minus_w;
    std::set_difference(vr.begin(), vr.end(), vw.begin(), vw.end(),
                        std::back_inserter(r_minus_w));
    expect(r_minus_w == vl, "R \\ W is exactly the arc's linker set L");

    // ---- 7. per-block: where the arc's consonants are carried ------------
    std::cout << "\n== the arc's consonants against the carried tables, per block ==\n";
    for (const std::size_t bi : lb.ids) {
        const UnicodeBlock& blk = kUnicodeBlocks[bi];
        std::size_t cons = 0;
        std::size_t any = 0;
        std::size_t incb_cons = 0;
        for (char32_t cp = blk.lo; cp <= blk.hi; ++cp) {
            if (!in_cons(cp)) continue;
            ++cons;
            if (any_carried(cp)) ++any;
            if (in_table(kIncbConsonant, cp)) ++incb_cons;
        }
        std::cout << std::format(
            "  {}..{}  consonants {:3}  any-carried {:3}  of which InCB=Consonant {:3}  \"{}\"\n",
            cp_name(blk.lo), cp_name(blk.hi), cons, any, incb_cons, blk.name);
    }

    // Kannada specifically, because Dec 28 found the carried InCB=Consonant
    // table has no Kannada rows and priced what that costs a block rule.
    std::size_t kannada_cons = 0;
    std::size_t kannada_incb_cons = 0;
    for (const ArcRow& row : kArcConsonantRows) {
        for (char32_t cp = row.lo; cp <= row.hi; ++cp) {
            if (cp < 0x0C80u || cp > 0x0CFFu) continue;
            ++kannada_cons;
            if (in_table(kIncbConsonant, cp)) ++kannada_incb_cons;
        }
    }
    std::cout << std::format(
        "\narc Kannada consonants {}; of those the carried InCB=Consonant table names {}\n",
        kannada_cons, kannada_incb_cons);
    expect(kannada_incb_cons == 0u,
           "the carried InCB=Consonant table names none of the arc's Kannada consonants");

    // The outliers, named rather than only counted: which arc consonant code
    // points no carried table names at all, and which ones a carried table
    // names without InCB=Consonant naming them.
    std::size_t n_unnamed = 0;
    std::size_t n_not_incb_cons = 0;
    std::cout << "\n== arc consonant code points the carried tables treat unevenly ==\n";
    for (const ArcRow& row : kArcConsonantRows) {
        for (char32_t cp = row.lo; cp <= row.hi; ++cp) {
            if (!any_carried(cp)) {
                ++n_unnamed;
                std::cout << std::format("  {}  no carried table names it   \"{}\"\n",
                                         cp_name(cp), row.note);
            } else if (!in_table(kIncbConsonant, cp)) {
                ++n_not_incb_cons;
                std::cout << std::format("  {}  carried, but not InCB=Consonant  \"{}\"\n",
                                         cp_name(cp), row.note);
            }
        }
    }
    expect(n_unnamed == c.total - c.any,
           "the named-and-counted unnamed agree with the C tally");
    expect(n_not_incb_cons == c.any - c.incb_consonant,
           "the carried-but-not-InCB=Consonant count agrees with the C tally");

    // ---- 8. verdict, computed rather than asserted -----------------------
    std::cout << "\n== verdict ==\n";
    std::cout << std::format(
        "Dec 27's 418 and Dec 28's 195 are the same measurement over sets that differ by "
        "C ({} in, {} of them carried) and L ({} out, {} of them carried).\n",
        c.total, c.any, l.total, l.any);
    std::cout << std::format(
        "The gap {} is exactly carried(C) {} minus carried(L) {}, so the reconciliation "
        "closes with no unexplained remainder.\n",
        w.any - r.any, c.any, l.any);

    std::cout << std::format("\n{} passed, {} failed\n", g_pass, g_fail);
    return g_fail == 0u ? 0 : 1;
}
