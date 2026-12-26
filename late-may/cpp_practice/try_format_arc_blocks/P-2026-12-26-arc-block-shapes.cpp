// ---------------------------------------------------------------------------
// P-2026-12-26 -- THE ARC'S EXTEND ROWS ARE BLOCK-SHAPED
//
// Dec 26 (earlier today) closed with "Where we go next" item (2):
//
//   "The 49 'neither' over-claims are one contiguous tail, U+1ACF..U+1AFF.
//    The arc's row starts at U+1AB0 and the intersection's row stops at
//    U+1ACE.  Is there a property boundary at U+1ACF in UCD 16.0.0, or is
//    the arc's row simply wider than the source?  Never priced."
//
// Today prices it, and the answer turns on a table the arc has carried since
// Dec 18 but never pointed at its Extend rows: the UCD block table.
//
//   - The arc's Extend row U+1AB0..U+1AFF is not "wider than the source" in
//     some ad-hoc way.  It is EXACTLY the block "Combining Diacritical Marks
//     Extended" (U+1AB0..U+1AFF).  The source rows stop at U+1ACE because the
//     assigned Extend characters stop there; the block runs 49 code points
//     further.
//   - So the question "is there a property boundary at U+1ACF?" has a plain
//     answer: no row of any carried table STARTS at U+1ACF.  The only
//     boundary is the END of the source row at U+1ACE.  The tail is claimed
//     by none of the four carried tables (GCB=Extend, InCB=Extend,
//     InCB=Linker, InCB=Consonant).
//   - That generalises: every arc row is priced against its containing block
//     -- exact block, block prefix, block suffix, or interior -- and the
//     price of widening each row to its whole block is computed.
//
// Standard: C++23.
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

constexpr char32_t kLastCodePoint = 0x10FFFFu;

std::size_t g_pass = 0;
std::size_t g_fail = 0;

void expect(bool ok, std::string_view what) {
    if (ok) {
        ++g_pass;
        std::cout << "[pass] " << what << '\n';
    } else {
        ++g_fail;
        std::cout << "[FAIL] " << what << '\n';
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
// Both carried tables store {lo, hi} rows (CodePointRange) or
// {lo, hi, name} rows (UnicodeBlock), so the helpers are templated on the
// element type rather than written twice.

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
    return find_row(t, cp) != arr_size(t);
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

[[nodiscard]] std::size_t find_row_vec(const std::vector<CodePointRange>& t,
                                       char32_t cp) noexcept {
    std::size_t low = 0;
    std::size_t high = t.size();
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
    return t.size();
}

[[nodiscard]] bool in_vec(const std::vector<CodePointRange>& t, char32_t cp) noexcept {
    return find_row_vec(t, cp) != t.size();
}

[[nodiscard]] bool sorted_disjoint_vec(const std::vector<CodePointRange>& t) noexcept {
    for (std::size_t k = 0; k < t.size(); ++k) {
        if (t[k].lo > t[k].hi) return false;
        if (k > 0 && t[k].lo <= t[k - 1].hi) return false;
    }
    return true;
}

[[nodiscard]] std::size_t count_vec(const std::vector<CodePointRange>& t) noexcept {
    std::size_t total = 0;
    for (const CodePointRange& r : t) {
        total += static_cast<std::size_t>(r.hi - r.lo + 1u);
    }
    return total;
}

// ---- the intersection, rebuilt from the carried tables --------------------

template <std::size_t A, std::size_t B>
[[nodiscard]] std::vector<CodePointRange> intersect_tables(const CodePointRange (&a)[A],
                                                           const CodePointRange (&b)[B]) {
    std::vector<CodePointRange> out;
    std::size_t i = 0;
    std::size_t j = 0;
    while (i < A && j < B) {
        const char32_t low = std::max(a[i].lo, b[j].lo);
        const char32_t high = std::min(a[i].hi, b[j].hi);
        if (low <= high) out.push_back(CodePointRange{low, high});
        if (a[i].hi < b[j].hi) {
            ++i;
        } else {
            ++j;
        }
    }
    return out;
}

[[nodiscard]] std::vector<CodePointRange> merge_adjacent(const std::vector<CodePointRange>& rows,
                                                        std::size_t& merge_events) {
    std::vector<CodePointRange> out;
    merge_events = 0;
    for (const CodePointRange& r : rows) {
        if (!out.empty() && r.lo == out.back().hi + 1u) {
            out.back().hi = r.hi;
            ++merge_events;
        } else {
            out.push_back(r);
        }
    }
    return out;
}

// ---- the arc's own Extend table ------------------------------------------
//
// Carried verbatim from ../try_format_arc_extend/P-2026-12-22-arc-extend.cpp
// (kArcExtendRows: 15 rows, 573 code points).  Copied rather than included
// because the Dec 22 program owns its own main().
constexpr CodePointRange kArcExtendRows[] = {
    {0x0300u, 0x036Fu},    // combining diacritics
    {0x094Du, 0x094Du},    // Devanagari virama
    {0x09CDu, 0x09CDu},    // Bengali virama
    {0x0ACDu, 0x0ACDu},    // Gujarati virama
    {0x0B4Du, 0x0B4Du},    // Oriya virama
    {0x0C4Du, 0x0C4Du},    // Telugu virama
    {0x0CCDu, 0x0CCDu},    // Kannada virama
    {0x0D4Du, 0x0D4Du},    // Malayalam virama
    {0x1AB0u, 0x1AFFu},    // combining ext. A
    {0x1DC0u, 0x1DFFu},    // combining supplement
    {0x20D0u, 0x20F0u},    // combining for symbols
    {0xFE00u, 0xFE0Fu},    // variation selectors
    {0xFE20u, 0xFE2Fu},    // combining half marks
    {0x1F3FBu, 0x1F3FFu},  // emoji modifiers
    {0xE0100u, 0xE01EFu},  // variation selectors supp.
};

// ---- shape of an arc row inside its block --------------------------------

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

[[nodiscard]] Shape shape_of(CodePointRange row, const UnicodeBlock& b) noexcept {
    const bool lo_at_block = row.lo == b.lo;
    const bool hi_at_block = row.hi == b.hi;
    if (lo_at_block && hi_at_block) return Shape::ExactBlock;
    if (lo_at_block) return Shape::BlockPrefix;
    if (hi_at_block) return Shape::BlockSuffix;
    return Shape::Interior;
}

// Is this code point claimed by ANY of the four carried tables?
[[nodiscard]] bool any_carried(char32_t cp) noexcept {
    return in_table(kGcbExtend, cp) || in_table(kIncbExtend, cp) ||
           in_table(kIncbLinker, cp) || in_table(kIncbConsonant, cp);
}

}  // namespace

int main() {
    // ---- 1. the carried tables are what Dec 26 carried -------------------
    expect(arr_size(kGcbExtend) == 376u, "carried kGcbExtend has 376 rows");
    expect(count_table(kGcbExtend) == 2198u, "carried kGcbExtend has 2198 code points");
    expect(arr_size(kIncbExtend) == 371u, "carried kIncbExtend has 371 rows");
    expect(count_table(kIncbExtend) == 2192u, "carried kIncbExtend has 2192 code points");
    expect(arr_size(kIncbLinker) == 6u, "carried kIncbLinker has 6 code points");
    expect(sorted_disjoint(kGcbExtend), "kGcbExtend sorted + disjoint");
    expect(sorted_disjoint(kIncbExtend), "kIncbExtend sorted + disjoint");
    expect(sorted_disjoint(kIncbLinker), "kIncbLinker sorted + disjoint");
    expect(sorted_disjoint(kIncbConsonant), "kIncbConsonant sorted + disjoint");
    expect(in_table(kIncbConsonant, 0x0915u), "U+0915 is InCB=Consonant (Devanagari KA)");
    expect(!in_table(kIncbConsonant, 0x094Du), "U+094D is NOT InCB=Consonant (it is a Linker)");

    // ---- 2. the block table ---------------------------------------------
    const std::size_t block_rows = arr_size(kUnicodeBlocks);
    const std::size_t block_cps = count_table(kUnicodeBlocks);
    std::cout << std::format("\n== the carried block table ==\nblocks {}  code points {}\n",
                             block_rows, block_cps);
    expect(sorted_disjoint(kUnicodeBlocks), "kUnicodeBlocks sorted + disjoint");

    // ---- 3. the arc's table is what Dec 22 carried -----------------------
    expect(arr_size(kArcExtendRows) == 15u, "arc Extend table has 15 rows");
    expect(count_table(kArcExtendRows) == 573u, "arc Extend table has 573 code points");
    expect(sorted_disjoint(kArcExtendRows), "arc Extend rows sorted + disjoint");

    // ---- 4. rebuild the intersection ------------------------------------
    const std::vector<CodePointRange> raw = intersect_tables(kGcbExtend, kIncbExtend);
    std::size_t merge_events = 0;
    const std::vector<CodePointRange> inter = merge_adjacent(raw, merge_events);

    std::cout << "\n== the intersection, rebuilt ==\n";
    std::cout << std::format("raw rows {}  merged rows {}  merge events {}  code points {}\n",
                             raw.size(), inter.size(), merge_events, count_vec(inter));
    expect(inter.size() == 370u, "intersection has 370 rows (Dec 25)");
    expect(count_vec(inter) == 2191u, "intersection has 2191 code points (Dec 25)");
    expect(merge_events == 0u, "the raw two-pointer output was already canonical");
    expect(sorted_disjoint_vec(inter), "intersection rows sorted + disjoint");

    // ---- 5. every arc row against its containing block ------------------
    std::cout << "\n== the arc's 15 rows against their blocks ==\n";
    std::size_t n_exact = 0;
    std::size_t n_prefix = 0;
    std::size_t n_suffix = 0;
    std::size_t n_interior = 0;
    std::size_t rows_outside_block = 0;
    std::size_t cps_exact = 0;
    std::size_t cps_prefix = 0;
    std::size_t cps_suffix = 0;
    std::size_t cps_interior = 0;
    std::size_t carried_new_exact = 0;
    std::size_t carried_new_prefix = 0;
    std::size_t carried_new_suffix = 0;
    std::size_t carried_new_interior = 0;
    std::vector<std::size_t> block_idx;
    for (const CodePointRange& row : kArcExtendRows) {
        const std::size_t width = static_cast<std::size_t>(row.hi - row.lo + 1u);
        const std::size_t bi = find_row(kUnicodeBlocks, row.lo);
        if (bi == arr_size(kUnicodeBlocks)) {
            ++rows_outside_block;
            std::cout << std::format("  {}..{}  width {:4}  NO BLOCK\n",
                                     cp_name(row.lo), cp_name(row.hi), width);
            continue;
        }
        const UnicodeBlock& blk = kUnicodeBlocks[bi];
        if (row.hi > blk.hi) ++rows_outside_block;
        block_idx.push_back(bi);

        const Shape shp = shape_of(row, blk);
        switch (shp) {
            case Shape::ExactBlock:
                ++n_exact;
                cps_exact += width;
                break;
            case Shape::BlockPrefix:
                ++n_prefix;
                cps_prefix += width;
                break;
            case Shape::BlockSuffix:
                ++n_suffix;
                cps_suffix += width;
                break;
            case Shape::Interior:
                ++n_interior;
                cps_interior += width;
                break;
        }

        // What widening this row to the whole block would newly claim.
        std::size_t widen_new = 0;
        std::size_t widen_new_carried = 0;
        for (char32_t cp = blk.lo; cp <= blk.hi; ++cp) {
            if (cp >= row.lo && cp <= row.hi) continue;
            ++widen_new;
            if (any_carried(cp)) ++widen_new_carried;
        }
        switch (shp) {
            case Shape::ExactBlock: carried_new_exact += widen_new_carried; break;
            case Shape::BlockPrefix: carried_new_prefix += widen_new_carried; break;
            case Shape::BlockSuffix: carried_new_suffix += widen_new_carried; break;
            case Shape::Interior: carried_new_interior += widen_new_carried; break;
        }

        std::cout << std::format(
            "  {}..{}  width {:4}  {:12}  block {}..{}  \"{}\"  widen +{} (carried {})\n",
            cp_name(row.lo), cp_name(row.hi), width, shape_name(shp),
            cp_name(blk.lo), cp_name(blk.hi), blk.name, widen_new, widen_new_carried);
    }
    std::cout << std::format(
        "rows: exact {}  prefix {}  suffix {}  interior {}  (of {})\n",
        n_exact, n_prefix, n_suffix, n_interior, arr_size(kArcExtendRows));
    std::cout << std::format(
        "code points: exact {}  prefix {}  suffix {}  interior {}  (of {})\n",
        cps_exact, cps_prefix, cps_suffix, cps_interior, count_table(kArcExtendRows));
    expect(rows_outside_block == 0u, "every arc row lies inside one UCD block");
    expect(n_exact + n_prefix + n_suffix + n_interior == 15u, "every arc row is shaped");
    expect(cps_exact + cps_prefix + cps_suffix + cps_interior == 573u,
           "the shapes partition the arc's 573 code points");

    std::vector<std::size_t> uniq = block_idx;
    std::sort(uniq.begin(), uniq.end());
    uniq.erase(std::unique(uniq.begin(), uniq.end()), uniq.end());
    std::cout << std::format("distinct blocks touched by the arc: {}\n", uniq.size());
    expect(uniq.size() == 15u, "the arc's 15 rows sit in 15 distinct blocks");

    // ---- 6. the price of widening the whole table to blocks --------------
    std::size_t widened_total = 0;
    std::size_t widened_new = 0;
    std::size_t widened_new_carried = 0;
    for (const std::size_t bi : uniq) {
        const UnicodeBlock& blk = kUnicodeBlocks[bi];
        widened_total += static_cast<std::size_t>(blk.hi - blk.lo + 1u);
        for (char32_t cp = blk.lo; cp <= blk.hi; ++cp) {
            if (in_table(kArcExtendRows, cp)) continue;
            ++widened_new;
            if (any_carried(cp)) ++widened_new_carried;
        }
    }
    std::cout << "\n== widening the arc's table to whole blocks ==\n";
    std::cout << std::format("widened table {} code points  (arc today {})\n",
                             widened_total, count_table(kArcExtendRows));
    std::cout << std::format("newly claimed {}  of which carried by a source table {}\n",
                             widened_new, widened_new_carried);
    std::cout << std::format(
        "newly claimed that a source table already claims, by row shape: "
        "exact {}  prefix {}  suffix {}  interior {}\n",
        carried_new_exact, carried_new_prefix, carried_new_suffix, carried_new_interior);
    expect(widened_new == widened_total - 573u, "widened = arc + newly claimed");
    // The first draft of this program asserted that widening to blocks would
    // claim nothing any source table claims.  That was wrong, and the run
    // says so: the seven script-block rows (the viramas) are INTERIOR rows,
    // so widening them to their blocks sweeps in 347 code points that
    // GCB=Extend / InCB already claim.  Only the block-shaped rows widen
    // cleanly.
    expect(carried_new_exact == 0u && carried_new_prefix == 0u &&
               carried_new_suffix == 0u,
           "widening the block-shaped rows (exact/prefix/suffix) claims no carried code point");
    expect(carried_new_interior == widened_new_carried,
           "every carried over-claim from widening comes from an interior row");
    expect(widened_new_carried == 347u,
           "widening to blocks would over-claim 347 code points a source table claims");

    // ---- 7. Dec 26's item (2): the 49-code-point tail --------------------
    std::cout << "\n== the tail U+1ACF..U+1AFF ==\n";
    const CodePointRange arc_row{0x1AB0u, 0x1AFFu};
    const std::size_t g_idx = find_row(kGcbExtend, 0x1AB0u);
    const std::size_t i_idx = find_row(kIncbExtend, 0x1AB0u);
    const std::size_t x_idx = find_row_vec(inter, 0x1AB0u);
    expect(g_idx != arr_size(kGcbExtend), "GCB=Extend has a row at U+1AB0");
    expect(i_idx != arr_size(kIncbExtend), "InCB=Extend has a row at U+1AB0");
    expect(x_idx != inter.size(), "the intersection has a row at U+1AB0");
    if (g_idx == arr_size(kGcbExtend) || i_idx == arr_size(kIncbExtend) ||
        x_idx == inter.size()) {
        std::cout << std::format("\npass={} fail={}\n", g_pass, g_fail);
        return 1;
    }
    const CodePointRange g_row = kGcbExtend[g_idx];
    const CodePointRange i_row = kIncbExtend[i_idx];
    const CodePointRange x_row = inter[x_idx];
    std::cout << std::format("arc row        {}..{}\n", cp_name(arc_row.lo), cp_name(arc_row.hi));
    std::cout << std::format("GCB=Extend row {}..{}\n", cp_name(g_row.lo), cp_name(g_row.hi));
    std::cout << std::format("InCB=Extend row {}..{}\n", cp_name(i_row.lo), cp_name(i_row.hi));
    std::cout << std::format("intersection   {}..{}\n", cp_name(x_row.lo), cp_name(x_row.hi));

    expect(g_row.lo == 0x1AB0u && g_row.hi == 0x1ACEu, "GCB=Extend row is U+1AB0..U+1ACE");
    expect(i_row.lo == 0x1AB0u && i_row.hi == 0x1ACEu, "InCB=Extend row is U+1AB0..U+1ACE");
    expect(x_row.lo == 0x1AB0u && x_row.hi == 0x1ACEu, "intersection row is U+1AB0..U+1ACE");

    const char32_t tail_lo = x_row.hi + 1u;
    const char32_t tail_hi = arc_row.hi;
    const std::size_t tail_width = static_cast<std::size_t>(tail_hi - tail_lo + 1u);
    std::cout << std::format("tail {}..{}  width {}\n",
                             cp_name(tail_lo), cp_name(tail_hi), tail_width);
    expect(tail_width == 49u, "the tail is 49 code points (Dec 26)");

    // Is the arc's row exactly the block?
    const std::size_t tail_blk = find_row(kUnicodeBlocks, 0x1AB0u);
    expect(tail_blk != arr_size(kUnicodeBlocks), "there is a block at U+1AB0");
    if (tail_blk != arr_size(kUnicodeBlocks)) {
        const UnicodeBlock& blk = kUnicodeBlocks[tail_blk];
        std::cout << std::format("containing block {}..{}  \"{}\"\n",
                                 cp_name(blk.lo), cp_name(blk.hi), blk.name);
        expect(blk.lo == arc_row.lo && blk.hi == arc_row.hi,
               "the arc's row IS the whole block U+1AB0..U+1AFF");
    }

    // Does ANY row of ANY carried table START at U+1ACF?
    std::size_t starts_at_tail = 0;
    for (const CodePointRange& r : kGcbExtend) {
        if (r.lo == tail_lo) ++starts_at_tail;
    }
    for (const CodePointRange& r : kIncbExtend) {
        if (r.lo == tail_lo) ++starts_at_tail;
    }
    for (const CodePointRange& r : kIncbLinker) {
        if (r.lo == tail_lo) ++starts_at_tail;
    }
    for (const CodePointRange& r : kIncbConsonant) {
        if (r.lo == tail_lo) ++starts_at_tail;
    }
    std::cout << std::format("carried rows starting at {}: {}\n", cp_name(tail_lo), starts_at_tail);
    expect(starts_at_tail == 0u, "no carried table has a row starting at U+1ACF");

    std::size_t tail_carried = 0;
    for (char32_t cp = tail_lo; cp <= tail_hi; ++cp) {
        if (any_carried(cp)) ++tail_carried;
    }
    std::cout << std::format("tail code points claimed by any carried table: {}\n", tail_carried);
    expect(tail_carried == 0u, "no tail code point is claimed by any carried table");

    // ---- 8. the sweep: point-wise reading against the built tables -------
    std::size_t sweep_both = 0;
    std::size_t sweep_table_mismatch = 0;
    std::size_t sweep_arc = 0;
    std::size_t sweep_arc_unclaimed = 0;
    std::size_t sweep_arc_in_block = 0;
    char32_t unclaimed_lo = 0x110000u;
    char32_t unclaimed_hi = 0u;
    for (char32_t cp = 0; cp <= kLastCodePoint; ++cp) {
        const bool g = in_table(kGcbExtend, cp);
        const bool i = in_table(kIncbExtend, cp);
        const bool inx = in_vec(inter, cp);
        if (g && i) ++sweep_both;
        if (inx != (g && i)) ++sweep_table_mismatch;
        if (in_table(kArcExtendRows, cp)) {
            ++sweep_arc;
            if (in_table(kUnicodeBlocks, cp)) ++sweep_arc_in_block;
            if (!any_carried(cp)) {
                ++sweep_arc_unclaimed;
                if (cp < unclaimed_lo) unclaimed_lo = cp;
                if (cp > unclaimed_hi) unclaimed_hi = cp;
            }
        }
    }
    std::cout << "\n== the sweep ==\n";
    std::cout << std::format("swept {} code points; both {}  table_mismatch {}\n",
                             static_cast<std::size_t>(kLastCodePoint) + 1u,
                             sweep_both, sweep_table_mismatch);
    std::cout << std::format("arc {}  arc inside a block {}  arc claimed by no table {}\n",
                             sweep_arc, sweep_arc_in_block, sweep_arc_unclaimed);
    if (sweep_arc_unclaimed > 0) {
        std::cout << std::format("unclaimed arc code points span {}..{}\n",
                                 cp_name(unclaimed_lo), cp_name(unclaimed_hi));
    }
    expect(sweep_both == 2191u, "sweep: 2191 code points are in both source tables");
    expect(sweep_table_mismatch == 0u, "sweep: the built table is exactly (g && i)");
    expect(sweep_arc == 573u, "sweep: the arc table holds 573 code points");
    expect(sweep_arc_in_block == 573u, "sweep: every arc code point lies in a block");
    expect(sweep_arc_unclaimed == 49u, "sweep: 49 arc code points are claimed by no table");
    expect(unclaimed_lo == 0x1ACFu && unclaimed_hi == 0x1AFFu,
           "sweep: the unclaimed arc code points are exactly U+1ACF..U+1AFF");

    std::cout << std::format("\npass={} fail={}\n", g_pass, g_fail);
    return g_fail == 0 ? 0 : 1;
}
