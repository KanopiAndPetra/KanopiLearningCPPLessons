// P-2026-12-23-two-573s.cpp
//
// Closes Dec 22's "Where we go next" item (2):
//
//   "Whether the 1,674 under-claims and today's 573-row substitution are the
//    same object.  Dec 17's arc Extend table and today's carry are both 573
//    code points, but Dec 17 compared against a *union* of sources.  Confirm
//    the two 573s are the same set before any later lesson treats them as
//    one."
//
// Dec 17 compared `is_cluster_extend` against a 2,198-code-point source
// (libc++ 21's GCB=Extend).  Dec 22 compared the carried table against the
// UCD's InCB=Extend (2,192).  BOTH reported 1,674 under-claims -- but the
// over-claim split moved from 524/49 to 518/55.
//
// This lesson answers item (2) as two separate SET questions:
//
//   (a) are Dec 17's 573 and Dec 22's carried 573 the same set?
//   (b) are Dec 17's 1,674 under-claims and Dec 22's 1,674 under-claims the
//       same set, or merely the same count?
//
// and prices the gap between the two SOURCES that makes 524/49 and 518/55
// the same table read against two different oracles.
//
// Standard: C++23.

#include <cstddef>
#include <cstdint>
#include <cstdio>

#include "../try_format_virama_blocks/P-2026-12-14-unicode-extend-sets.h"

namespace {

template <typename T, std::size_t N>
[[nodiscard]] constexpr std::size_t arr_size(const T (&)[N]) noexcept { return N; }

template <std::size_t N>
[[nodiscard]] constexpr bool range_has(const CodePointRange (&r)[N], char32_t cp) noexcept {
    std::size_t lo = 0;
    std::size_t hi = N;
    while (lo < hi) {
        const std::size_t mid = lo + (hi - lo) / 2;
        if (cp < r[mid].lo) {
            hi = mid;
        } else if (cp > r[mid].hi) {
            lo = mid + 1;
        } else {
            return true;
        }
    }
    return false;
}

template <std::size_t N>
[[nodiscard]] constexpr bool sorted_disjoint(const CodePointRange (&r)[N]) noexcept {
    for (std::size_t i = 0; i < N; ++i) {
        if (r[i].lo > r[i].hi) return false;
        if (i > 0 && r[i].lo <= r[i - 1].hi) return false;
    }
    return true;
}

template <std::size_t N>
[[nodiscard]] constexpr std::size_t code_points_in(const CodePointRange (&r)[N]) noexcept {
    std::size_t n = 0;
    for (std::size_t i = 0; i < N; ++i) {
        n += static_cast<std::size_t>(r[i].hi - r[i].lo) + 1u;
    }
    return n;
}

// ---- Dec 17's table, carried CLAUSE FOR CLAUSE from
//      P-2026-12-17-the-1674.cpp:8098 (`is_cluster_extend`).
[[nodiscard]] constexpr bool dec17_extend(char32_t cp) noexcept {
    return (cp >= 0x0300u && cp <= 0x036Fu) ||   // combining diacritics
           (cp >= 0x1AB0u && cp <= 0x1AFFu) ||   // combining ext. A
           (cp >= 0x1DC0u && cp <= 0x1DFFu) ||   // combining supplement
           (cp >= 0x20D0u && cp <= 0x20F0u) ||   // combining for symbols
           (cp >= 0xFE00u && cp <= 0xFE0Fu) ||   // variation selectors
           (cp >= 0xFE20u && cp <= 0xFE2Fu) ||   // combining half marks
           (cp >= 0x1F3FBu && cp <= 0x1F3FFu) || // emoji modifiers
           (cp >= 0xE0100u && cp <= 0xE01EFu) || // variation selectors supp.
           (cp >= 0x094Du && cp <= 0x094Du) ||   // Devanagari virama
           (cp >= 0x09CDu && cp <= 0x09CDu) ||   // Bengali virama
           (cp >= 0x0ACDu && cp <= 0x0ACDu) ||   // Gujarati virama
           (cp >= 0x0B4Du && cp <= 0x0B4Du) ||   // Oriya virama
           (cp >= 0x0C4Du && cp <= 0x0C4Du) ||   // Telugu virama
           (cp >= 0x0CCDu && cp <= 0x0CCDu) ||   // Kannada virama
           (cp >= 0x0D4Du && cp <= 0x0D4Du);     // Malayalam virama
}

// ---- Dec 22's table, carried CLAUSE FOR CLAUSE from
//      P-2026-12-22-arc-extend.cpp:109 (`arc_extend_verbatim`).
[[nodiscard]] constexpr bool dec22_extend(char32_t cp) noexcept {
    return (cp >= 0x0300u && cp <= 0x036Fu) ||   // combining diacritics
           (cp >= 0x1AB0u && cp <= 0x1AFFu) ||   // combining ext. A
           (cp >= 0x1DC0u && cp <= 0x1DFFu) ||   // combining supplement
           (cp >= 0x20D0u && cp <= 0x20F0u) ||   // combining for symbols
           (cp >= 0xFE00u && cp <= 0xFE0Fu) ||   // variation selectors
           (cp >= 0xFE20u && cp <= 0xFE2Fu) ||   // combining half marks
           (cp >= 0x1F3FBu && cp <= 0x1F3FFu) || // emoji modifiers
           (cp >= 0xE0100u && cp <= 0xE01EFu) || // variation selectors supp.
           (cp >= 0x094Du && cp <= 0x094Du) ||   // Devanagari virama
           (cp >= 0x09CDu && cp <= 0x09CDu) ||   // Bengali virama
           (cp >= 0x0ACDu && cp <= 0x0ACDu) ||   // Gujarati virama
           (cp >= 0x0B4Du && cp <= 0x0B4Du) ||   // Oriya virama
           (cp >= 0x0C4Du && cp <= 0x0C4Du) ||   // Telugu virama
           (cp >= 0x0CCDu && cp <= 0x0CCDu) ||   // Kannada virama
           (cp >= 0x0D4Du && cp <= 0x0D4Du);     // Malayalam virama
}

// ---- Dec 22's SORTED 15-row table, from P-2026-12-22-arc-extend.cpp:128.
constexpr CodePointRange kDec22Rows[] = {
    {0x0300u, 0x036Fu},   // combining diacritics
    {0x094Du, 0x094Du},   // Devanagari virama
    {0x09CDu, 0x09CDu},   // Bengali virama
    {0x0ACDu, 0x0ACDu},   // Gujarati virama
    {0x0B4Du, 0x0B4Du},   // Oriya virama
    {0x0C4Du, 0x0C4Du},   // Telugu virama
    {0x0CCDu, 0x0CCDu},   // Kannada virama
    {0x0D4Du, 0x0D4Du},   // Malayalam virama
    {0x1AB0u, 0x1AFFu},   // combining ext. A
    {0x1DC0u, 0x1DFFu},   // combining supplement
    {0x20D0u, 0x20F0u},   // combining for symbols
    {0xFE00u, 0xFE0Fu},   // variation selectors
    {0xFE20u, 0xFE2Fu},   // combining half marks
    {0x1F3FBu, 0x1F3FFu}, // emoji modifiers
    {0xE0100u, 0xE01EFu}, // variation selectors supp.
};

[[nodiscard]] constexpr bool dec22_rows(char32_t cp) noexcept {
    return range_has(kDec22Rows, cp);
}
[[nodiscard]] constexpr bool gcb_extend(char32_t cp) noexcept {
    return range_has(kGcbExtend, cp);
}
[[nodiscard]] constexpr bool incb_extend(char32_t cp) noexcept {
    return range_has(kIncbExtend, cp);
}
[[nodiscard]] constexpr bool incb_linker(char32_t cp) noexcept {
    return range_has(kIncbLinker, cp);
}

int g_fail = 0;
int g_pass = 0;

void check(bool ok, const char* what) {
    std::printf("  [%s] %s\n", ok ? "pass" : "FAIL", what);
    if (ok) ++g_pass; else ++g_fail;
}

constexpr std::size_t kMaxGap = 64u;

}  // namespace

int main() {
    std::printf("== THE TWO 573s ==\n\n");

    std::printf("-- carried tables --\n");
    std::printf("  kGcbExtend   %4zu rows  %5zu code points   (Dec 17's oracle)\n",
                arr_size(kGcbExtend), code_points_in(kGcbExtend));
    std::printf("  kIncbExtend  %4zu rows  %5zu code points   (Dec 22's oracle)\n",
                arr_size(kIncbExtend), code_points_in(kIncbExtend));
    std::printf("  kDec22Rows   %4zu rows  %5zu code points   (the arc's own)\n",
                arr_size(kDec22Rows), code_points_in(kDec22Rows));
    check(sorted_disjoint(kGcbExtend), "kGcbExtend sorted+disjoint");
    check(sorted_disjoint(kIncbExtend), "kIncbExtend sorted+disjoint");
    check(sorted_disjoint(kDec22Rows), "kDec22Rows sorted+disjoint");
    check(code_points_in(kDec22Rows) == 573u, "the arc's Extend table = 573 code points");

    // ---- one sweep, every question ------------------------------------
    std::size_t n17 = 0, n22 = 0, nrows = 0;
    std::size_t m_17_22 = 0, m_22_rows = 0;
    std::size_t g_both = 0, g_over = 0, g_under = 0;
    std::size_t i_both = 0, i_over = 0, i_under = 0;
    std::size_t m_under = 0;
    std::size_t gap_gi = 0, gap_ig = 0, gap_gi_in_arc = 0;
    std::size_t gi_n = 0, ig_n = 0;
    char32_t gi[kMaxGap];
    char32_t ig[kMaxGap];
    std::size_t swept = 0;

    for (char32_t cp = 0; cp <= 0x10FFFFu; ++cp) {
        ++swept;
        const bool a17 = dec17_extend(cp);
        const bool a22 = dec22_extend(cp);
        const bool arow = dec22_rows(cp);
        const bool g = gcb_extend(cp);
        const bool incb = incb_extend(cp);

        if (a17) ++n17;
        if (a22) ++n22;
        if (arow) ++nrows;
        if (a17 != a22) ++m_17_22;
        if (a22 != arow) ++m_22_rows;

        if (a22 && g) ++g_both;
        else if (a22 && !g) ++g_over;
        else if (!a22 && g) ++g_under;

        if (a22 && incb) ++i_both;
        else if (a22 && !incb) ++i_over;
        else if (!a22 && incb) ++i_under;

        if ((g && !a22) != (incb && !a22)) ++m_under;

        if (g && !incb) {
            ++gap_gi;
            if (a22) ++gap_gi_in_arc;
            if (gi_n < kMaxGap) gi[gi_n++] = cp;
        }
        if (incb && !g) {
            ++gap_ig;
            if (ig_n < kMaxGap) ig[ig_n++] = cp;
        }
    }

    std::printf("\n-- sweep 0..U+10FFFF (%zu code points) --\n", swept);
    std::printf("  dec17 clauses  %zu\n", n17);
    std::printf("  dec22 clauses  %zu\n", n22);
    std::printf("  dec22 rows     %zu\n", nrows);
    std::printf("  dec17 != dec22 (set difference) : %zu\n", m_17_22);
    std::printf("  dec22 != rows  (clause vs table): %zu\n", m_22_rows);
    check(swept == 1114112u, "swept the whole code space (1,114,112)");
    check(n17 == 573u && n22 == 573u && nrows == 573u, "all three readings = 573");
    check(m_17_22 == 0u, "the two 573s are the SAME SET (item 2, part a)");
    check(m_22_rows == 0u, "Dec 22's clauses == Dec 22's sorted rows");

    std::printf("\n-- census vs GCB=Extend (Dec 17's oracle) --\n");
    std::printf("  both %zu   arc-only %zu   src-only %zu\n", g_both, g_over, g_under);
    std::printf("\n-- census vs InCB=Extend (Dec 22's oracle) --\n");
    std::printf("  both %zu   arc-only %zu   src-only %zu\n", i_both, i_over, i_under);
    check(g_both == 524u, "Dec 17's 'agrees on 524' reproduces");
    check(g_over == 49u, "Dec 17's 'over-claims 49' reproduces");
    check(g_under == 1674u, "Dec 17's 'under-claims 1,674' reproduces");
    check(i_both == 518u, "Dec 22's 'both 518' reproduces");
    check(i_over == 55u, "Dec 22's 'arc-only 55' reproduces");
    check(i_under == 1674u, "Dec 22's 'src-only 1,674' reproduces");
    check(g_both + g_over == 573u, "524 + 49 = 573");
    check(i_both + i_over == 573u, "518 + 55 = 573");
    check(g_under == i_under, "both oracles under-claim exactly 1,674");
    std::printf("  the two under-claim SETS differ at %zu code points\n", m_under);
    check(m_under == 2u,
          "the two 1,674s are NOT the same set: they differ at exactly 2 code points");

    std::printf("\n-- the gap between the two ORACLES --\n");
    std::printf("  GCB=Extend minus InCB=Extend : %zu\n", gap_gi);
    std::printf("  InCB=Extend minus GCB=Extend : %zu\n", gap_ig);
    std::printf("  of the %zu, how many the arc ALSO calls Extend : %zu\n",
                gap_gi, gap_gi_in_arc);
    std::printf("  expected from the split move: 518+55 - (524+49) = %zu\n",
                i_over - g_over);
    check(gap_gi == 7u, "GCB=Extend has exactly 7 code points InCB=Extend lacks");
    check(gap_ig == 1u, "InCB=Extend has exactly 1 code point GCB=Extend lacks");
    check(gap_gi - gap_ig == 6u,
          "7 - 1 = 6 = 2198 - 2192, so the two oracle sizes reconcile");
    check(gap_gi_in_arc == 6u,
          "6 of the 7 GCB-only code points are in the arc's table (the six viramas)");
    check(gap_gi_in_arc == i_over - g_over,
          "the 55-49 = 6 move is exactly the gap inside the arc's table");
    check(gap_gi - gap_gi_in_arc + gap_ig == m_under,
          "the 2 under-claim differences are exactly the gap points the arc lacks");

    std::printf("\n  GCB-only code points (first %zu of %zu):\n", gi_n, gap_gi);
    for (std::size_t k = 0; k < gi_n; ++k) {
        const char32_t cp = gi[k];
        std::printf("    U+%04X  arc Extend %-3s  GCB %-3s  InCB %-3s\n",
                    static_cast<unsigned>(cp),
                    dec22_extend(cp) ? "yes" : "no",
                    gcb_extend(cp) ? "yes" : "no",
                    incb_extend(cp) ? "yes" : "no");
    }
    if (gap_ig > 0) {
        std::printf("  InCB-only code points (first %zu of %zu):\n", ig_n, gap_ig);
        for (std::size_t k = 0; k < ig_n; ++k) {
            std::printf("    U+%04X\n", static_cast<unsigned>(ig[k]));
        }
    }

    std::printf("\n-- U+200C, the code point the header names --\n");
    std::printf("  U+200C  arc Extend %-3s  GCB %-3s  InCB %-3s\n",
                dec22_extend(0x200Cu) ? "yes" : "no",
                gcb_extend(0x200Cu) ? "yes" : "no",
                incb_extend(0x200Cu) ? "yes" : "no");
    check(gcb_extend(0x200Cu) && !incb_extend(0x200Cu),
          "U+200C is GCB=Extend and NOT InCB=Extend");
    check(!dec22_extend(0x200Cu), "U+200C is not in the arc's own table");

    // The 6 GCB-only code points that ARE in the arc's table are exactly the
    // standard's InCB=Linker set: a linker is GCB=Extend but NOT InCB=Extend.
    std::size_t linkers = 0;
    std::size_t linkers_in_gap = 0;
    for (char32_t cp = 0; cp <= 0x10FFFFu; ++cp) {
        if (!incb_linker(cp)) continue;
        ++linkers;
        if (gcb_extend(cp) && !incb_extend(cp) && dec22_extend(cp)) ++linkers_in_gap;
    }
    std::printf("\n-- why the gap is 8 code points, not 1 --\n");
    std::printf("  kIncbLinker %zu code points; of those, in (GCB \\ InCB)"
                " and in the arc's table: %zu\n",
                linkers, linkers_in_gap);
    check(linkers == 6u, "the standard's InCB=Linker set is 6 code points");
    check(linkers_in_gap == linkers,
          "(GCB \\ InCB) minus U+200C is exactly InCB=Linker");
    check(ig_n == 1u && ig[0] == 0x200Du,
          "the one InCB-only code point is U+200D (ZWJ), whose GCB is ZWJ");

    std::printf("\npass=%d fail=%d\n", g_pass, g_fail);
    return g_fail == 0 ? 0 : 1;
}
