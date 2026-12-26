// ---------------------------------------------------------------------------
// P-2026-12-26 -- THE ARC'S 573 AGAINST THE INTERSECTION
//
// Dec 25 built GCB=Extend n InCB=Extend as a range table (370 rows, 2,191
// code points) and closed with "Where we go next" item (2):
//
//   "Is it also row-wise a subset of the arc's own 573-row table?  That has
//    never been priced, and today's row-classification machinery is the tool
//    for it."
//
// The question as written cannot answer yes, and the reason is a wording slip
// worth naming: the arc's table is 573 CODE POINTS in 15 ROWS, and 2,191 is
// not a subset of 573.  So today prices the relation row-wise in BOTH
// directions, which is the question the machinery can actually answer:
//
//   - each of the arc's 15 rows against the intersection
//     (whole / partial / disjoint, and how many of its code points survive);
//   - each of the intersection's 370 rows against the arc table.
//
// The intersection is REBUILT here rather than carried, so the two lessons
// cannot drift: the same two-pointer walk must reproduce 370 rows / 2,191
// code points / 0 merge events before any arc row is priced against it.
//
// Standard: C++23.
// ---------------------------------------------------------------------------

#include "../try_format_virama_blocks/P-2026-12-14-unicode-extend-sets.h"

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

// ---- range helpers -------------------------------------------------------

template <std::size_t N>
[[nodiscard]] constexpr bool in_table(const CodePointRange (&t)[N],
                                      char32_t cp) noexcept {
    std::size_t lo = 0;
    std::size_t hi = N;
    while (lo < hi) {
        const std::size_t mid = lo + (hi - lo) / 2;
        if (cp < t[mid].lo) {
            hi = mid;
        } else if (cp > t[mid].hi) {
            lo = mid + 1;
        } else {
            return true;
        }
    }
    return false;
}

[[nodiscard]] bool in_vec(const std::vector<CodePointRange>& t, char32_t cp) noexcept {
    std::size_t lo = 0;
    std::size_t hi = t.size();
    while (lo < hi) {
        const std::size_t mid = lo + (hi - lo) / 2;
        if (cp < t[mid].lo) {
            hi = mid;
        } else if (cp > t[mid].hi) {
            lo = mid + 1;
        } else {
            return true;
        }
    }
    return false;
}

template <std::size_t N>
[[nodiscard]] constexpr bool sorted_disjoint(const CodePointRange (&t)[N]) noexcept {
    for (std::size_t k = 0; k < N; ++k) {
        if (t[k].lo > t[k].hi) return false;
        if (k > 0 && t[k].lo <= t[k - 1].hi) return false;
    }
    return true;
}

[[nodiscard]] bool sorted_disjoint_vec(const std::vector<CodePointRange>& t) noexcept {
    for (std::size_t k = 0; k < t.size(); ++k) {
        if (t[k].lo > t[k].hi) return false;
        if (k > 0 && t[k].lo <= t[k - 1].hi) return false;
    }
    return true;
}

template <std::size_t N>
[[nodiscard]] constexpr std::size_t count_table(const CodePointRange (&t)[N]) noexcept {
    std::size_t total = 0;
    for (std::size_t k = 0; k < N; ++k) {
        total += static_cast<std::size_t>(t[k].hi - t[k].lo + 1u);
    }
    return total;
}

[[nodiscard]] std::size_t count_vec(const std::vector<CodePointRange>& t) noexcept {
    std::size_t total = 0;
    for (const CodePointRange& r : t) {
        total += static_cast<std::size_t>(r.hi - r.lo + 1u);
    }
    return total;
}

// Does some row of t equal r exactly?  Rows are sorted + disjoint, so a
// binary search on lo decides it.
template <std::size_t N>
[[nodiscard]] constexpr bool has_whole_row(const CodePointRange (&t)[N],
                                           CodePointRange r) noexcept {
    std::size_t lo = 0;
    std::size_t hi = N;
    while (lo < hi) {
        const std::size_t mid = lo + (hi - lo) / 2;
        if (r.lo < t[mid].lo) {
            hi = mid;
        } else if (r.lo > t[mid].lo) {
            lo = mid + 1;
        } else {
            return t[mid].hi == r.hi;
        }
    }
    return false;
}

[[nodiscard]] bool has_whole_row_vec(const std::vector<CodePointRange>& t,
                                     CodePointRange r) noexcept {
    std::size_t lo = 0;
    std::size_t hi = t.size();
    while (lo < hi) {
        const std::size_t mid = lo + (hi - lo) / 2;
        if (r.lo < t[mid].lo) {
            hi = mid;
        } else if (r.lo > t[mid].lo) {
            lo = mid + 1;
        } else {
            return t[mid].hi == r.hi;
        }
    }
    return false;
}

// ---- the intersection, rebuilt from the carried tables --------------------

// Two-pointer walk: advance whichever row ends first.  A row that ends
// before the other table's current row can never meet a later row of that
// table, because both tables are sorted and disjoint.
template <std::size_t A, std::size_t B>
[[nodiscard]] std::vector<CodePointRange> intersect_tables(const CodePointRange (&a)[A],
                                                           const CodePointRange (&b)[B]) {
    std::vector<CodePointRange> out;
    std::size_t i = 0;
    std::size_t j = 0;
    while (i < A && j < B) {
        const char32_t lo = std::max(a[i].lo, b[j].lo);
        const char32_t hi = std::min(a[i].hi, b[j].hi);
        if (lo <= hi) out.push_back(CodePointRange{lo, hi});
        if (a[i].hi < b[j].hi) {
            ++i;
        } else {
            ++j;
        }
    }
    return out;
}

// Canonicalise: two fragments that touch are one contiguous run, one row.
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

enum class Cls { Whole, Partial, Disjoint };

[[nodiscard]] const char* cls_name(Cls c) noexcept {
    switch (c) {
        case Cls::Whole: return "whole";
        case Cls::Partial: return "partial";
        case Cls::Disjoint: return "disjoint";
    }
    return "?";
}

[[nodiscard]] Cls classify(std::size_t inside, std::size_t width) noexcept {
    if (inside == 0) return Cls::Disjoint;
    if (inside == width) return Cls::Whole;
    return Cls::Partial;
}

}  // namespace

int main() {
    // ---- 1. the carried tables are what Dec 25 carried -------------------
    expect(arr_size(kGcbExtend) == 376u, "carried kGcbExtend has 376 rows");
    expect(count_table(kGcbExtend) == 2198u, "carried kGcbExtend has 2198 code points");
    expect(arr_size(kIncbExtend) == 371u, "carried kIncbExtend has 371 rows");
    expect(count_table(kIncbExtend) == 2192u, "carried kIncbExtend has 2192 code points");
    expect(arr_size(kIncbLinker) == 6u, "carried kIncbLinker has 6 code points");
    expect(sorted_disjoint(kGcbExtend), "kGcbExtend sorted + disjoint");
    expect(sorted_disjoint(kIncbExtend), "kIncbExtend sorted + disjoint");

    // ---- 2. the arc's table is what Dec 22 carried -----------------------
    expect(arr_size(kArcExtendRows) == 15u, "arc Extend table has 15 rows");
    expect(count_table(kArcExtendRows) == 573u, "arc Extend table has 573 code points");
    expect(sorted_disjoint(kArcExtendRows), "arc Extend rows sorted + disjoint");

    // ---- 3. rebuild the intersection ------------------------------------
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

    // ---- 4. the arc's 15 rows, priced against the intersection ----------
    std::cout << "\n== the arc's 15 rows priced against the intersection ==\n";
    std::size_t arc_whole = 0;
    std::size_t arc_partial = 0;
    std::size_t arc_disjoint = 0;
    std::size_t arc_inside = 0;
    std::size_t arc_outside = 0;
    std::size_t arc_rows_equal_to_inter_rows = 0;
    for (const CodePointRange& row : kArcExtendRows) {
        const std::size_t width = static_cast<std::size_t>(row.hi - row.lo + 1u);
        std::size_t inside = 0;
        for (char32_t cp = row.lo; cp <= row.hi; ++cp) {
            if (in_vec(inter, cp)) ++inside;
        }
        const Cls cls = classify(inside, width);
        const bool exact = has_whole_row_vec(inter, row);
        if (cls == Cls::Whole) {
            ++arc_whole;
        } else if (cls == Cls::Partial) {
            ++arc_partial;
        } else {
            ++arc_disjoint;
        }
        arc_inside += inside;
        arc_outside += width - inside;
        if (exact) ++arc_rows_equal_to_inter_rows;
        std::cout << std::format("  {}..{}  width {:4}  inside {:4}  {:8}  exact intersection row: {}\n",
                                 cp_name(row.lo), cp_name(row.hi), width, inside,
                                 cls_name(cls), exact ? "yes" : "no");
    }
    std::cout << std::format("arc rows: whole {}  partial {}  disjoint {}  (of {})\n",
                             arc_whole, arc_partial, arc_disjoint, arr_size(kArcExtendRows));
    std::cout << std::format("arc code points: inside {}  outside {}  (of {})\n",
                             arc_inside, arc_outside, count_table(kArcExtendRows));
    std::cout << std::format("arc rows that ARE intersection rows: {}\n",
                             arc_rows_equal_to_inter_rows);
    expect(arc_whole + arc_partial + arc_disjoint == 15u, "every arc row is classified");
    expect(arc_inside + arc_outside == 573u, "arc inside + outside = 573");
    expect(arc_inside <= count_vec(inter), "the arc cannot contribute more than the intersection holds");

    // ---- 5. the intersection's rows, priced against the arc table -------
    std::cout << "\n== the intersection's rows priced against the arc table ==\n";
    std::size_t inter_whole = 0;
    std::size_t inter_partial = 0;
    std::size_t inter_disjoint = 0;
    std::size_t inter_in_arc = 0;
    std::size_t inter_rows_equal_to_arc_rows = 0;
    for (const CodePointRange& row : inter) {
        const std::size_t width = static_cast<std::size_t>(row.hi - row.lo + 1u);
        std::size_t inside = 0;
        for (char32_t cp = row.lo; cp <= row.hi; ++cp) {
            if (in_table(kArcExtendRows, cp)) ++inside;
        }
        const Cls cls = classify(inside, width);
        const bool exact = has_whole_row(kArcExtendRows, row);
        if (cls == Cls::Whole) {
            ++inter_whole;
        } else if (cls == Cls::Partial) {
            ++inter_partial;
        } else {
            ++inter_disjoint;
        }
        inter_in_arc += inside;
        if (exact) ++inter_rows_equal_to_arc_rows;
        if (inside > 0) {
            std::cout << std::format("  {}..{}  width {:4}  in arc {:4}  {:8}  exact arc row: {}\n",
                                     cp_name(row.lo), cp_name(row.hi), width, inside,
                                     cls_name(cls), exact ? "yes" : "no");
        }
    }
    std::cout << std::format("intersection rows: whole {}  partial {}  disjoint {}  (of {})\n",
                             inter_whole, inter_partial, inter_disjoint, inter.size());
    std::cout << std::format("intersection rows that ARE arc rows: {}\n",
                             inter_rows_equal_to_arc_rows);
    std::cout << std::format("intersection code points inside the arc table: {}\n", inter_in_arc);
    expect(inter_whole + inter_partial + inter_disjoint == inter.size(),
           "every intersection row is classified");
    expect(inter_in_arc == arc_inside,
           "both directions price the same code points (inter_in_arc == arc_inside)");

    // ---- 6. the sweep: point-wise reading against the built tables ------
    std::size_t sweep_both = 0;
    std::size_t sweep_table_mismatch = 0;
    std::size_t sweep_arc_inside = 0;
    std::size_t arc_out_g_only = 0;
    std::size_t arc_out_i_only = 0;
    std::size_t arc_out_neither = 0;
    for (char32_t cp = 0; cp <= kLastCodePoint; ++cp) {
        const bool g = in_table(kGcbExtend, cp);
        const bool i = in_table(kIncbExtend, cp);
        const bool inx = in_vec(inter, cp);
        if (g && i) ++sweep_both;
        if (inx != (g && i)) ++sweep_table_mismatch;
        if (in_table(kArcExtendRows, cp)) {
            if (inx) {
                ++sweep_arc_inside;
            } else if (g && !i) {
                ++arc_out_g_only;
            } else if (i && !g) {
                ++arc_out_i_only;
            } else if (!g && !i) {
                ++arc_out_neither;
            }
        }
    }
    std::cout << "\n== the sweep ==\n";
    std::cout << std::format("swept {} code points; both {}  table_mismatch {}\n",
                             static_cast<std::size_t>(kLastCodePoint) + 1u,
                             sweep_both, sweep_table_mismatch);
    std::cout << std::format("arc inside (point-wise) {}\n", sweep_arc_inside);
    std::cout << std::format("arc outside, priced by source: GCB-only {}  InCB-only {}  neither {}\n",
                             arc_out_g_only, arc_out_i_only, arc_out_neither);
    expect(sweep_both == 2191u, "sweep: 2191 code points are in both source tables");
    expect(sweep_table_mismatch == 0u, "sweep: the built table is exactly (g && i)");
    expect(sweep_arc_inside == arc_inside, "sweep: arc-inside agrees with the row-wise count");
    expect(arc_out_g_only + arc_out_i_only + arc_out_neither == arc_outside,
           "every arc code point outside the intersection is priced exactly once");

    std::cout << std::format("\npass={} fail={}\n", g_pass, g_fail);
    return g_fail == 0 ? 0 : 1;
}
