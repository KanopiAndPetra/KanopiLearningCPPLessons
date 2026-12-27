// ---------------------------------------------------------------------------
// P-2026-12-27 -- ARE THE ARC'S CONSONANT AND LINKER TABLES BLOCK-SHAPED TOO?
//
// Closes Dec 26's "Where we go next" item (2):
//
//   "New: the arc's 6 exact-block rows carry 528 of its 573 code points, and
//    the arc's table has never been checked for whether its *other* tables
//    are block-shaped too.  The consonant and linker tables were carried by
//    Dec 21-22; the same shape classification applied to them is unpriced."
//
// Dec 26 classified the arc's 15-row Extend table against the carried UCD
// 16.0.0 block table (exact block / block prefix / block suffix / interior)
// and found its rows are block-shaped.  Today runs the SAME classifier over
// the arc's 30-row consonant table and its 13-row linker table, both carried
// row for row from Dec 21's P-2026-12-21-arc-consonants.cpp, and prices the
// widening each table to its blocks would cost.
//
// Two things are priced that Dec 26 did not need:
//
//   - the WIDEN price is union-aware.  Several arc rows share one block, so
//     the naive per-row sum double counts; the union over distinct blocks is
//     the number a per-block rule would actually newly claim.
//   - widening a table to its blocks can make it collide with the arc's OWN
//     other table (a code point that is both consonant and linker in the
//     arc).  That collision count is priced too.
//
// The Extend table is re-classified as a control: this program re-derives
// Dec 26's numbers from Dec 26's own rows, so any disagreement between the
// two runs is a disagreement about the classifier, not about the tables.
//
// The carried headers carry PROPERTY SETS, not an assigned-code-point set,
// so this program cannot answer Dec 26's item (3) (whether the 15 code
// points U+20F1..U+20FF are assigned).  That item stays open.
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

// ---- range helpers, generic over the element type -----------------------
//
// The carried tables store {lo, hi} rows (CodePointRange), {lo, hi, name}
// rows (UnicodeBlock) or {lo, hi, note} rows (ArcRow), so every helper is
// templated on the row type and touches only .lo and .hi.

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

// ---- the arc's own three tables, carried row for row ---------------------

struct ArcRow {
    char32_t lo;
    char32_t hi;
    const char* note;
};

// From ../try_format_arc_blocks/P-2026-12-26-arc-block-shapes.cpp.
constexpr ArcRow kArcExtendRows[] = {
    {0x0300u, 0x036Fu, "combining diacritics"},
    {0x094Du, 0x094Du, "Devanagari virama"},
    {0x09CDu, 0x09CDu, "Bengali virama"},
    {0x0ACDu, 0x0ACDu, "Gujarati virama"},
    {0x0B4Du, 0x0B4Du, "Oriya virama"},
    {0x0C4Du, 0x0C4Du, "Telugu virama"},
    {0x0CCDu, 0x0CCDu, "Kannada virama"},
    {0x0D4Du, 0x0D4Du, "Malayalam virama"},
    {0x1AB0u, 0x1AFFu, "combining ext. A"},
    {0x1DC0u, 0x1DFFu, "combining supplement"},
    {0x20D0u, 0x20F0u, "combining for symbols"},
    {0xFE00u, 0xFE0Fu, "variation selectors"},
    {0xFE20u, 0xFE2Fu, "combining half marks"},
    {0x1F3FBu, 0x1F3FFu, "emoji modifiers"},
    {0xE0100u, 0xE01EFu, "variation selectors supp."},
};

// From ../try_format_arc_consonants/P-2026-12-21-arc-consonants.cpp
// (kArcConsonantRows, 30 rows).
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

// From the same file (kArcLinkerRows, 13 rows).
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

// ---- shape of an arc row inside its block (Dec 26's classifier) ----------

enum class Shape { ExactBlock, BlockPrefix, BlockSuffix, Interior };

[[nodiscard]] const char* shape_name(Shape s) noexcept {
    switch (s) {
        case Shape::ExactBlock: return "exact block";
        case Shape::BlockPrefix: return "block prefix";
        case Shape::BlockSuffix: return "block suffix";
        case Shape::Interior: return "interior";
    }
    return "?";
}

template <typename Row>
[[nodiscard]] Shape shape_of(const Row& row, const UnicodeBlock& b) noexcept {
    const bool lo_at_block = row.lo == b.lo;
    const bool hi_at_block = row.hi == b.hi;
    if (lo_at_block && hi_at_block) return Shape::ExactBlock;
    if (lo_at_block) return Shape::BlockPrefix;
    if (hi_at_block) return Shape::BlockSuffix;
    return Shape::Interior;
}

// Is this code point claimed by ANY of the four carried source tables?
[[nodiscard]] bool any_carried(char32_t cp) noexcept {
    return in_table(kGcbExtend, cp) || in_table(kIncbExtend, cp) ||
           in_table(kIncbLinker, cp) || in_table(kIncbConsonant, cp);
}

// ---- what one table costs if every row is widened to its whole block -----

struct Priced {
    std::size_t rows = 0;
    std::size_t cps = 0;
    std::size_t n_exact = 0;
    std::size_t n_prefix = 0;
    std::size_t n_suffix = 0;
    std::size_t n_interior = 0;
    std::size_t n_straddle = 0;
    std::size_t n_noblock = 0;
    std::size_t cps_exact = 0;
    std::size_t cps_prefix = 0;
    std::size_t cps_suffix = 0;
    std::size_t cps_interior = 0;
    std::size_t widen_row_sum = 0;         // naive: summed per row
    std::size_t widen_row_sum_carried = 0;
    std::size_t widen_new = 0;             // union over distinct blocks
    std::size_t widen_new_carried = 0;
    std::size_t widen_new_other = 0;       // claimed by the arc's OTHER table
    std::size_t widen_blocks = 0;
};

template <typename Row, std::size_t N, typename InOther>
[[nodiscard]] Priced price_table(const Row (&rows)[N], InOther in_other, bool print_rows) {
    Priced p;
    std::vector<std::size_t> block_ids;

    for (const Row& row : rows) {
        ++p.rows;
        const std::size_t width = static_cast<std::size_t>(row.hi - row.lo + 1u);
        p.cps += width;

        const std::size_t bi = find_row(kUnicodeBlocks, row.lo);
        if (bi == arr_size(kUnicodeBlocks)) {
            ++p.n_noblock;
            if (print_rows) {
                std::cout << std::format("  {}..{}  width {:4}  NO CONTAINING BLOCK  \"{}\"\n",
                                         cp_name(row.lo), cp_name(row.hi), width, row.note);
            }
            continue;
        }
        const UnicodeBlock& blk = kUnicodeBlocks[bi];
        if (row.hi > blk.hi) {
            ++p.n_straddle;
            if (print_rows) {
                std::cout << std::format("  {}..{}  width {:4}  STRADDLES block {}..{}  \"{}\"\n",
                                         cp_name(row.lo), cp_name(row.hi), width,
                                         cp_name(blk.lo), cp_name(blk.hi), row.note);
            }
            continue;
        }

        const Shape shp = shape_of(row, blk);
        switch (shp) {
            case Shape::ExactBlock:
                ++p.n_exact;
                p.cps_exact += width;
                break;
            case Shape::BlockPrefix:
                ++p.n_prefix;
                p.cps_prefix += width;
                break;
            case Shape::BlockSuffix:
                ++p.n_suffix;
                p.cps_suffix += width;
                break;
            case Shape::Interior:
                ++p.n_interior;
                p.cps_interior += width;
                break;
        }
        block_ids.push_back(bi);

        // What widening THIS row to its whole block would newly claim.
        std::size_t row_new = 0;
        std::size_t row_new_carried = 0;
        for (char32_t cp = blk.lo; cp <= blk.hi; ++cp) {
            if (in_table(rows, cp)) continue;
            ++row_new;
            if (any_carried(cp)) ++row_new_carried;
        }
        p.widen_row_sum += row_new;
        p.widen_row_sum_carried += row_new_carried;

        if (print_rows) {
            std::cout << std::format(
                "  {}..{}  width {:4}  {:12}  block {}..{}  \"{}\"  widen +{} (carried {})\n",
                cp_name(row.lo), cp_name(row.hi), width, shape_name(shp),
                cp_name(blk.lo), cp_name(blk.hi), blk.name, row_new, row_new_carried);
        }
    }

    std::sort(block_ids.begin(), block_ids.end());
    block_ids.erase(std::unique(block_ids.begin(), block_ids.end()), block_ids.end());
    p.widen_blocks = block_ids.size();

    // Union-aware price: rows that share a block must not be charged twice.
    for (const std::size_t bi : block_ids) {
        const UnicodeBlock& blk = kUnicodeBlocks[bi];
        for (char32_t cp = blk.lo; cp <= blk.hi; ++cp) {
            if (in_table(rows, cp)) continue;
            ++p.widen_new;
            if (any_carried(cp)) ++p.widen_new_carried;
            if (in_other(cp)) ++p.widen_new_other;
        }
    }
    return p;
}

void print_summary(std::string_view label, const Priced& p) {
    std::cout << std::format("\n-- {} --\n", label);
    std::cout << std::format("rows {}  code points {}\n", p.rows, p.cps);
    std::cout << std::format("  exact block   {:3} rows {:5} code points\n", p.n_exact, p.cps_exact);
    std::cout << std::format("  block prefix  {:3} rows {:5} code points\n", p.n_prefix, p.cps_prefix);
    std::cout << std::format("  block suffix  {:3} rows {:5} code points\n", p.n_suffix, p.cps_suffix);
    std::cout << std::format("  interior      {:3} rows {:5} code points\n", p.n_interior, p.cps_interior);
    std::cout << std::format("  straddles     {:3} rows\n", p.n_straddle);
    std::cout << std::format("  no block      {:3} rows\n", p.n_noblock);
    std::cout << std::format("  per-row widen sum  +{} (carried {})\n",
                             p.widen_row_sum, p.widen_row_sum_carried);
    std::cout << std::format("  union-aware widen  +{} over {} blocks (carried {}, arc-other {})\n",
                             p.widen_new, p.widen_blocks, p.widen_new_carried, p.widen_new_other);
}

}  // namespace

int main() {
    // ---- 1. the carried tables are what Dec 21 / Dec 26 carried -----------
    expect(arr_size(kGcbExtend) == 376u, "carried kGcbExtend has 376 rows");
    expect(count_table(kGcbExtend) == 2198u, "carried kGcbExtend has 2198 code points");
    expect(arr_size(kIncbExtend) == 371u, "carried kIncbExtend has 371 rows");
    expect(count_table(kIncbExtend) == 2192u, "carried kIncbExtend has 2192 code points");
    expect(arr_size(kIncbLinker) == 6u, "carried kIncbLinker has 6 rows");
    expect(sorted_disjoint(kGcbExtend), "kGcbExtend sorted + disjoint");
    expect(sorted_disjoint(kIncbExtend), "kIncbExtend sorted + disjoint");
    expect(sorted_disjoint(kIncbLinker), "kIncbLinker sorted + disjoint");
    expect(sorted_disjoint(kIncbConsonant), "kIncbConsonant sorted + disjoint");
    expect(sorted_disjoint(kUnicodeBlocks), "carried block table sorted + disjoint");

    expect(arr_size(kArcExtendRows) == 15u, "arc Extend table has 15 rows");
    expect(count_table(kArcExtendRows) == 573u, "arc Extend table has 573 code points");
    expect(arr_size(kArcConsonantRows) == 30u, "arc consonant table has 30 rows");
    expect(arr_size(kArcLinkerRows) == 13u, "arc linker table has 13 rows");
    expect(sorted_disjoint(kArcExtendRows), "arc Extend rows sorted + disjoint");
    expect(sorted_disjoint(kArcConsonantRows), "arc consonant rows sorted + disjoint");
    expect(sorted_disjoint(kArcLinkerRows), "arc linker rows sorted + disjoint");

    std::cout << std::format("\n== the carried block table ==\nblocks {}  code points {}\n",
                             arr_size(kUnicodeBlocks), count_table(kUnicodeBlocks));
    std::cout << std::format("arc consonant table: {} rows, {} code points\n",
                             arr_size(kArcConsonantRows), count_table(kArcConsonantRows));
    std::cout << std::format("arc linker table: {} rows, {} code points\n",
                             arr_size(kArcLinkerRows), count_table(kArcLinkerRows));

    const auto in_arc_consonant = [](char32_t cp) { return in_table(kArcConsonantRows, cp); };
    const auto in_arc_linker = [](char32_t cp) { return in_table(kArcLinkerRows, cp); };
    const auto in_arc_cons_or_link = [&](char32_t cp) {
        return in_arc_consonant(cp) || in_arc_linker(cp);
    };

    // ---- 2. control: re-derive Dec 26's Extend classification ------------
    std::cout << "\n== control: the arc's Extend table against its blocks ==\n";
    const Priced ext = price_table(kArcExtendRows, in_arc_cons_or_link, true);
    print_summary("arc Extend table", ext);
    std::cout << std::format(
        "\nDec 26 published: 6 exact-block rows carrying 528 of 573 code points.\n"
        "Re-derived today: {} exact-block rows carrying {} of {} code points.\n",
        ext.n_exact, ext.cps_exact, ext.cps);

    // ---- 3. the question: the arc's consonant table ----------------------
    std::cout << "\n== the arc's consonant table against its blocks ==\n";
    const Priced con = price_table(kArcConsonantRows, in_arc_linker, true);
    print_summary("arc consonant table", con);

    // ---- 4. the question: the arc's linker table -------------------------
    std::cout << "\n== the arc's linker table against its blocks ==\n";
    const Priced lnk = price_table(kArcLinkerRows, in_arc_consonant, true);
    print_summary("arc linker table", lnk);

    // ---- 5. verdict, computed rather than asserted ------------------------
    std::cout << "\n== verdict ==\n";
    std::cout << std::format(
        "arc consonant table: {} of {} rows are exact blocks; widening every row to its block "
        "would newly claim {} code points ({} already claimed by a carried source table, "
        "{} claimed by the arc's own linker table).\n",
        con.n_exact, con.rows, con.widen_new, con.widen_new_carried, con.widen_new_other);
    std::cout << std::format(
        "arc linker table: {} of {} rows are exact blocks; widening every row to its block "
        "would newly claim {} code points ({} already claimed by a carried source table, "
        "{} claimed by the arc's own consonant table).\n",
        lnk.n_exact, lnk.rows, lnk.widen_new, lnk.widen_new_carried, lnk.widen_new_other);
    std::cout << std::format(
        "per-row widen sum double counts where rows share a block: consonant {} -> union {}, "
        "linker {} -> union {}.\n",
        con.widen_row_sum, con.widen_new, lnk.widen_row_sum, lnk.widen_new);

    std::cout << std::format("\n{} passed, {} failed\n", g_pass, g_fail);
    return g_fail == 0 ? 0 : 1;
}
