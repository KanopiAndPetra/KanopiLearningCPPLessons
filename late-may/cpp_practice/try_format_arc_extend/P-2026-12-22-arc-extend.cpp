// P-2026-12-22-arc-extend.cpp
//
// Closes Dec 21's "Where we go next" item (1) -- the LAST UNCARRIED
// PREDICATE -- and item (3), which names the one code point it can move:
//
//   item (1) -- "The arc's own InCB=Extend table is the last uncarried
//               predicate.  Every run today holds Extend at the source's.
//               For the 36 Kannada over-claims the linker is the arc-only
//               U+0CCD, so the arc's Extend table decides whether the
//               [Extend|Linker]* run can reach it at all.  Dec 20 measured
//               that the arc's Kannada Extend row is correct (GCB=Extend),
//               so the risk is bounded -- but it is unmeasured, and it is
//               the only predicate left that could move today's 37."
//
//   item (3) -- "U+0D3E is the interesting inert case.  It is inert only
//               because the SOURCE's Extend set contains it.  If the arc's
//               own Extend table does not contain U+0D3E, the arc's
//               complete model makes it live -- the one code point where
//               carrying the arc's Extend table changes the verdict."
//
// TODAY the arc's own Extend table is carried: `is_cluster_extend` from
// P-2026-12-17-the-1674.cpp, 15 clauses, 573 code points.  GB9c is now
// parameterised on THREE predicates, so the arc has a COMPLETE model for
// the first time:
//
//   SRC = (source consonant, source linker, source Extend)  -- the standard
//   ARC = (arc consonant,    arc linker,    arc Extend)     -- the arc, whole
//   MIX = (arc consonant,    arc linker,    source Extend)  -- Dec 21's model
//
// The arc has no InCB=Extend table at all; `is_cluster_extend` is a
// GCB-flavoured Extend and is the closest thing the arc carries.  That
// substitution is the honest caveat on every number below.
//
// Standard: C++23.

#include <cstddef>
#include <cstdint>
#include <cstdio>

#include "../try_format_virama_blocks/P-2026-12-14-unicode-extend-sets.h"

namespace {

template <typename T, std::size_t N>
[[nodiscard]] constexpr std::size_t arr_size(const T (&)[N]) noexcept { return N; }

// ---- the arc's own tables, carried row for row -----------------------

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

// The arc's OWN Extend table, carried CLAUSE FOR CLAUSE from
// `is_cluster_extend` in P-2026-12-17-the-1674.cpp.  The clause ORDER in
// the original differs from numeric order (the seven viramas are written
// last); the SET is identical, and main() verifies that over the whole
// code space.
[[nodiscard]] constexpr bool arc_extend_verbatim(char32_t cp) noexcept {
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

// The same 15 clauses, sorted, so the table can be swept and checked.
constexpr CodePointRange kArcExtendRows[] = {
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

// ---- range helpers ----------------------------------------------------

template <std::size_t N>
[[nodiscard]] constexpr bool arc_has(const ArcRow (&rows)[N], char32_t cp) noexcept {
    for (const ArcRow& r : rows) {
        if (cp >= r.lo && cp <= r.hi) return true;
    }
    return false;
}

template <std::size_t N>
[[nodiscard]] constexpr bool arc_rows_sorted_disjoint(const ArcRow (&rows)[N]) noexcept {
    for (std::size_t i = 0; i < N; ++i) {
        if (rows[i].lo > rows[i].hi) return false;
        if (i > 0 && rows[i].lo <= rows[i - 1].hi) return false;
    }
    return true;
}

template <std::size_t N>
[[nodiscard]] constexpr std::size_t arc_code_points(const ArcRow (&rows)[N]) noexcept {
    std::size_t n = 0;
    for (std::size_t i = 0; i < N; ++i) {
        n += static_cast<std::size_t>(rows[i].hi - rows[i].lo) + 1u;
    }
    return n;
}

template <std::size_t N>
[[nodiscard]] constexpr bool range_has(const CodePointRange (&r)[N],
                                       char32_t cp) noexcept {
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

[[nodiscard]] constexpr bool arc_consonant(char32_t cp) noexcept {
    return arc_has(kArcConsonantRows, cp);
}
[[nodiscard]] constexpr bool arc_linker(char32_t cp) noexcept {
    return arc_has(kArcLinkerRows, cp);
}
[[nodiscard]] constexpr bool arc_extend(char32_t cp) noexcept {
    return range_has(kArcExtendRows, cp);
}
[[nodiscard]] constexpr bool src_incb_extend(char32_t cp) noexcept {
    return range_has(kIncbExtend, cp);
}
[[nodiscard]] constexpr bool src_incb_linker(char32_t cp) noexcept {
    return range_has(kIncbLinker, cp);
}
[[nodiscard]] constexpr bool src_incb_consonant(char32_t cp) noexcept {
    return range_has(kIncbConsonant, cp);
}

// ---- blocks ------------------------------------------------------------

struct Block {
    char32_t lo;
    char32_t hi;
    const char* name;
};

// The seven Indic blocks Dec 19/20/21 priced, with Dec 21's own ranges.
constexpr Block kIndicBlocks[] = {
    {0x0900u, 0x097Fu, "Devanagari"},
    {0x0980u, 0x09FFu, "Bengali"},
    {0x0A80u, 0x0AFFu, "Gujarati"},
    {0x0B00u, 0x0B7Fu, "Oriya"},
    {0x0C00u, 0x0C7Fu, "Telugu"},
    {0x0C80u, 0x0CFFu, "Kannada"},
    {0x0D00u, 0x0D7Fu, "Malayalam"},
};

// The blocks holding the nine arc-only linkers (Dec 21's over-claim list).
constexpr Block kLinkerBlocks[] = {
    {0x0C80u, 0x0CFFu, "Kannada"},
    {0x0D00u, 0x0D7Fu, "Malayalam"},
    {0x1B00u, 0x1B7Fu, "Balinese"},
    {0xA980u, 0xA9DFu, "Javanese"},
    {0x11A00u, 0x11A4Fu, "Zanabazar Square"},
    {0x11D00u, 0x11D5Fu, "Masaram Gondi"},
    {0x11D60u, 0x11DAFu, "Gunjala Gondi"},
};

constexpr char32_t kArcOnlyLinkers[] = {
    0x0CCDu, 0x0D3Bu, 0x1B44u, 0xA9C0u, 0x11A34u, 0x11A35u, 0x11D44u, 0x11D45u, 0x11D97u,
};

[[nodiscard]] const Block* linker_block_of(char32_t cp) noexcept {
    for (const Block& b : kLinkerBlocks) {
        if (cp >= b.lo && cp <= b.hi) return &b;
    }
    return nullptr;
}

// ---- GB9c, parameterised on THREE predicates ---------------------------
//
// GB9c:  InCB=Consonant [InCB=Extend InCB=Linker]* InCB=Linker
//                       [InCB=Extend InCB=Linker]* x InCB=Consonant
//
// Returns true when the boundary BETWEEN s[i-1] and s[i] is suppressed.

enum class Set { Source, Arc };

[[nodiscard]] bool cons_of(char32_t cp, Set w) noexcept {
    return w == Set::Source ? src_incb_consonant(cp) : arc_consonant(cp);
}
[[nodiscard]] bool link_of(char32_t cp, Set w) noexcept {
    return w == Set::Source ? src_incb_linker(cp) : arc_linker(cp);
}
[[nodiscard]] bool ext_of(char32_t cp, Set w) noexcept {
    return w == Set::Source ? src_incb_extend(cp) : arc_extend(cp);
}

struct Model {
    Set cons;
    Set link;
    Set ext;
    const char* name;
};

[[nodiscard]] bool gb9c(const char32_t* s, std::size_t n, std::size_t i,
                        const Model& m) noexcept {
    if (i == 0 || i >= n) return false;
    if (!cons_of(s[i], m.cons)) return false;

    bool saw_linker = false;
    std::size_t j = i;
    while (j > 0) {
        const char32_t cp = s[j - 1];
        const bool is_extend = ext_of(cp, m.ext);
        const bool is_linker = link_of(cp, m.link);
        if (!is_extend && !is_linker) break;
        if (is_linker) saw_linker = true;
        --j;
    }
    if (!saw_linker) return false;
    if (j == 0) return false;   // the U+0D3E case lands here under the source's Extend
    return cons_of(s[j - 1], m.cons);
}

// price the boundary before the LAST code point of the word
[[nodiscard]] bool price(const char32_t* s, std::size_t n, const Model& m) noexcept {
    return gb9c(s, n, n - 1, m);
}

// ---- pickers -----------------------------------------------------------

[[nodiscard]] bool first_cons_in_block(char32_t lo, char32_t hi, Set w, char32_t& out) noexcept {
    for (char32_t cp = lo; cp <= hi; ++cp) {
        if (cons_of(cp, w)) { out = cp; return true; }
    }
    return false;
}

[[nodiscard]] bool first_link_in_block(char32_t lo, char32_t hi, Set w, char32_t& out) noexcept {
    for (char32_t cp = lo; cp <= hi; ++cp) {
        if (link_of(cp, w)) { out = cp; return true; }
    }
    return false;
}

// A code point the SOURCE calls InCB=Extend and the ARC's own Extend table
// does not -- the bridge that only the source's Extend can walk.
[[nodiscard]] bool first_bridge_in_block(char32_t lo, char32_t hi, char32_t& out) noexcept {
    for (char32_t cp = lo; cp <= hi; ++cp) {
        if (src_incb_extend(cp) && !arc_extend(cp) && !arc_linker(cp) &&
            !arc_consonant(cp) && !src_incb_consonant(cp)) {
            out = cp;
            return true;
        }
    }
    return false;
}

// ---- reporting ---------------------------------------------------------

int g_pass = 0;
int g_fail = 0;

void check(bool ok, const char* what) {
    if (ok) {
        ++g_pass;
    } else {
        ++g_fail;
    }
    std::printf("  [%s] %s\n", ok ? "PASS" : "FAIL", what);
}

[[nodiscard]] const char* yn(bool b) noexcept { return b ? "yes" : "no "; }

void print_cp(char32_t cp) {
    std::printf("U+%04X", static_cast<unsigned>(cp));
}

}  // namespace

int main() {
    const Model kSrcModel{Set::Source, Set::Source, Set::Source, "SRC"};
    const Model kArcModel{Set::Arc, Set::Arc, Set::Arc, "ARC"};
    const Model kMixModel{Set::Arc, Set::Arc, Set::Source, "MIX"};

    // ---- 1. table integrity -------------------------------------------
    std::printf("== table integrity ==\n");
    check(arc_rows_sorted_disjoint(kArcConsonantRows), "arc consonant rows sorted+disjoint");
    check(arc_rows_sorted_disjoint(kArcLinkerRows), "arc linker rows sorted+disjoint");
    check(sorted_disjoint(kArcExtendRows), "arc Extend rows sorted+disjoint");
    check(sorted_disjoint(kIncbExtend), "source InCB=Extend sorted+disjoint");
    check(sorted_disjoint(kIncbLinker), "source InCB=Linker sorted+disjoint");
    check(sorted_disjoint(kIncbConsonant), "source InCB=Consonant sorted+disjoint");

    std::printf("  arc consonant rows   : %zu rows, %zu code points\n",
                arr_size(kArcConsonantRows), arc_code_points(kArcConsonantRows));
    std::printf("  arc linker rows      : %zu rows, %zu code points\n",
                arr_size(kArcLinkerRows), arc_code_points(kArcLinkerRows));
    std::printf("  arc Extend rows      : %zu rows, %zu code points\n",
                arr_size(kArcExtendRows), code_points_in(kArcExtendRows));
    std::printf("  src InCB=Consonant   : %zu intervals, %zu code points\n",
                arr_size(kIncbConsonant), code_points_in(kIncbConsonant));
    std::printf("  src InCB=Linker      : %zu intervals, %zu code points\n",
                arr_size(kIncbLinker), code_points_in(kIncbLinker));
    std::printf("  src InCB=Extend      : %zu intervals, %zu code points\n",
                arr_size(kIncbExtend), code_points_in(kIncbExtend));

    check(arc_code_points(kArcConsonantRows) == 275u, "arc consonant table = 275 code points");
    check(arc_code_points(kArcLinkerRows) == 15u, "arc linker table = 15 code points");
    check(code_points_in(kArcExtendRows) == 573u, "arc Extend table = 573 code points");
    check(code_points_in(kIncbConsonant) == 240u, "source consonant table = 240 code points");
    check(code_points_in(kIncbLinker) == 6u, "source linker table = 6 code points");

    // ---- 2. the verbatim carry is the same SET as the sorted table -----
    std::size_t verbatim_mismatch = 0;
    std::size_t src_ext_total = 0;
    std::size_t arc_ext_total = 0;
    std::size_t ext_both = 0;
    std::size_t ext_arc_only = 0;
    std::size_t ext_src_only = 0;
    for (char32_t cp = 0; cp <= 0x10FFFFu; ++cp) {
        const bool v = arc_extend_verbatim(cp);
        const bool t = arc_extend(cp);
        if (v != t) ++verbatim_mismatch;
        const bool s = src_incb_extend(cp);
        if (v) ++arc_ext_total;
        if (s) ++src_ext_total;
        if (s && v) ++ext_both;
        if (v && !s) ++ext_arc_only;
        if (s && !v) ++ext_src_only;
    }
    std::printf("\n== the arc's own Extend table vs the source's InCB=Extend ==\n");
    std::printf("  verbatim clauses == sorted table over 0..U+10FFFF : mismatches %zu\n",
                verbatim_mismatch);
    check(verbatim_mismatch == 0u, "verbatim clause carry == sorted table (full sweep)");
    std::printf("  arc Extend  (sweep)   : %zu\n", arc_ext_total);
    std::printf("  src InCB=Extend       : %zu\n", src_ext_total);
    std::printf("  both                  : %zu\n", ext_both);
    std::printf("  arc-only (over-claim) : %zu\n", ext_arc_only);
    std::printf("  src-only (under-claim): %zu\n", ext_src_only);
    check(arc_ext_total == 573u, "arc Extend sweep = 573");

    // ---- 3. the two code points the chain names ------------------------
    std::printf("\n== the two named code points ==\n");
    std::printf("  U+0D3E  src InCB=Extend %s   arc Extend %s\n",
                yn(src_incb_extend(0x0D3Eu)), yn(arc_extend(0x0D3Eu)));
    std::printf("  U+0CCD  src InCB=Extend %s   arc Extend %s   arc linker %s\n",
                yn(src_incb_extend(0x0CCDu)), yn(arc_extend(0x0CCDu)), yn(arc_linker(0x0CCDu)));
    std::printf("  U+200C  src InCB=Extend %s   arc Extend %s  (the ZWNJ of Dec 17)\n",
                yn(src_incb_extend(0x200Cu)), yn(arc_extend(0x200Cu)));
    check(src_incb_extend(0x0D3Eu), "U+0D3E is in the source's InCB=Extend (Dec 21's premise)");
    check(!arc_extend(0x0D3Eu), "U+0D3E is NOT in the arc's own Extend table");
    check(arc_extend(0x0CCDu), "U+0CCD is in the arc's own Extend table");

    // ---- 4. the nine linker over-claims --------------------------------
    std::printf("\n== linker over-claims (arc linker, source not) ==\n");
    int link_live_arc = 0;
    int link_inert_arc = 0;
    int link_live_mix = 0;
    std::size_t link_priced = 0;
    for (const char32_t linker : kArcOnlyLinkers) {
        if (src_incb_linker(linker)) continue;
        ++link_priced;
        const Block* b = linker_block_of(linker);
        if (b == nullptr) continue;
        char32_t anchor = 0;
        if (!first_cons_in_block(b->lo, b->hi, Set::Arc, anchor)) {
            std::printf("  ");
            print_cp(linker);
            std::printf(" %-20s no ARC consonant in block -> INERT (unchanged)\n", b->name);
            ++link_inert_arc;
            continue;
        }
        const char32_t word[3] = {anchor, linker, anchor};
        const bool s = price(word, 3, kSrcModel);
        const bool a = price(word, 3, kArcModel);
        const bool x = price(word, 3, kMixModel);
        std::printf("  ");
        print_cp(linker);
        std::printf(" %-20s arc anchor ", b->name);
        print_cp(anchor);
        std::printf("  SRC=%s ARC=%s MIX=%s -> %s\n", yn(s), yn(a), yn(x),
                    (s != a) ? "LIVE divergence" : "inert");
        if (s != a) ++link_live_arc; else ++link_inert_arc;
        if (s != x) ++link_live_mix;
    }
    std::printf("  linker over-claims: %zu priced, %d live (ARC), %d inert (ARC); "
                "%d live under Dec 21's MIX\n",
                link_priced, link_live_arc, link_inert_arc, link_live_mix);
    check(link_priced == 9u, "9 linker over-claims priced exactly once");
    check(link_live_arc == 2, "linker over-claims under the arc's COMPLETE model: 2 live");
    check(link_inert_arc == 7, "linker over-claims under the arc's COMPLETE model: 7 inert");
    check(link_live_mix == link_live_arc,
          "carrying the arc's Extend table does not move the linker verdict");

    // ---- 5. the consonant over-claims, minimal words --------------------
    std::printf("\n== consonant over-claims, minimal word <cp, linker, cp> ==\n");
    int cons_live_arc = 0;
    int cons_inert_arc = 0;
    int cons_live_mix = 0;
    int cons_inert_mix = 0;
    std::size_t cons_priced = 0;
    std::size_t cons_src_linker = 0;
    std::size_t cons_arc_linker = 0;
    std::size_t kannada_over = 0;
    for (const Block& b : kIndicBlocks) {
        for (char32_t cp = b.lo; cp <= b.hi; ++cp) {
            if (!arc_consonant(cp) || src_incb_consonant(cp)) continue;
            ++cons_priced;
            if (b.lo == 0x0C80u) ++kannada_over;

            char32_t linker = 0;
            bool have = false;
            bool src_link = false;
            if (first_link_in_block(b.lo, b.hi, Set::Source, linker)) {
                have = true;
                src_link = true;
                ++cons_src_linker;
            } else if (first_link_in_block(b.lo, b.hi, Set::Arc, linker)) {
                have = true;
                ++cons_arc_linker;
            }
            if (!have) continue;

            const char32_t word[3] = {cp, linker, cp};
            const bool s = price(word, 3, kSrcModel);
            const bool a = price(word, 3, kArcModel);
            const bool x = price(word, 3, kMixModel);
            if (s != a) ++cons_live_arc; else ++cons_inert_arc;
            if (s != x) ++cons_live_mix; else ++cons_inert_mix;
            if (s != a || cp == 0x0D3Eu || cp == 0x0C95u) {
                std::printf("  ");
                print_cp(cp);
                std::printf(" %-12s linker ", b.name);
                print_cp(linker);
                std::printf(" (%s)  SRC=%s ARC=%s MIX=%s -> %s\n",
                            src_link ? "source" : "arc-only", yn(s), yn(a), yn(x),
                            (s != a) ? "LIVE" : "inert");
            }
        }
    }
    std::printf("  consonant over-claims: %zu priced, %d live (ARC), %d inert (ARC); "
                "%d live / %d inert under MIX\n",
                cons_priced, cons_live_arc, cons_inert_arc, cons_live_mix, cons_inert_mix);
    std::printf("  priced with a source linker: %zu, with an arc-only linker: %zu\n",
                cons_src_linker, cons_arc_linker);
    std::printf("  Kannada arc-only consonants: %zu\n", kannada_over);
    check(cons_priced == 38u, "38 consonant over-claims priced exactly once");
    check(kannada_over == 36u, "36 of the 38 are Kannada");
    check(cons_live_arc == 38, "ALL 38 live under the arc's COMPLETE model");
    check(cons_inert_arc == 0, "0 inert under the arc's COMPLETE model");
    check(cons_live_mix == 37 && cons_inert_mix == 1,
          "Dec 21's MIX still reads 37 live / 1 inert (the carried model reproduces it)");

    // ---- 6. the same 38, bridged by a code point only the source walks --
    std::printf("\n== consonant over-claims, BRIDGED word <cp, linker, X, cp> ==\n");
    std::printf("   X = a source InCB=Extend code point the arc's own Extend table lacks\n");
    int bridge_live_arc = 0;
    int bridge_inert_arc = 0;
    int bridge_live_mix = 0;
    std::size_t bridge_priced = 0;
    std::size_t bridge_missing = 0;
    char32_t first_bridge = 0;
    bool have_first_bridge = false;
    for (const Block& b : kIndicBlocks) {
        char32_t bridge = 0;
        const bool have_bridge = first_bridge_in_block(b.lo, b.hi, bridge);
        for (char32_t cp = b.lo; cp <= b.hi; ++cp) {
            if (!arc_consonant(cp) || src_incb_consonant(cp)) continue;
            if (!have_bridge) { ++bridge_missing; continue; }
            char32_t linker = 0;
            if (!first_link_in_block(b.lo, b.hi, Set::Source, linker)) {
                if (!first_link_in_block(b.lo, b.hi, Set::Arc, linker)) { ++bridge_missing; continue; }
            }
            ++bridge_priced;
            if (!have_first_bridge) { first_bridge = bridge; have_first_bridge = true; }
            const char32_t word[4] = {cp, linker, bridge, cp};
            const bool s = price(word, 4, kSrcModel);
            const bool a = price(word, 4, kArcModel);
            const bool x = price(word, 4, kMixModel);
            if (s != a) ++bridge_live_arc; else ++bridge_inert_arc;
            if (s != x) ++bridge_live_mix;
            if (cp == 0x0C95u || cp == 0x0D04u || cp == 0x0D3Eu) {
                std::printf("  ");
                print_cp(cp);
                std::printf(" %-12s linker ", b.name);
                print_cp(linker);
                std::printf(" bridge ");
                print_cp(bridge);
                std::printf("  SRC=%s ARC=%s MIX=%s -> %s\n", yn(s), yn(a), yn(x),
                            (s != a) ? "LIVE" : "inert");
            }
        }
    }
    if (have_first_bridge) {
        std::printf("  first bridge in the Kannada block: ");
        print_cp(first_bridge);
        std::printf("  src Extend %s  arc Extend %s\n",
                    yn(src_incb_extend(first_bridge)), yn(arc_extend(first_bridge)));
    }
    std::printf("  bridged over-claims: %zu priced, %d live (ARC), %d inert (ARC); "
                "%d live under MIX; %zu unpriceable\n",
                bridge_priced, bridge_live_arc, bridge_inert_arc, bridge_live_mix, bridge_missing);
    check(bridge_priced == 38u, "all 38 over-claims have a bridge in their own block");
    check(bridge_live_arc == 0 && bridge_inert_arc == 38,
          "under the arc's COMPLETE model every bridged over-claim is INERT");
    check(bridge_live_mix == 37,
          "under Dec 21's MIX 37 of 38 bridged over-claims are LIVE (U+0D3E inert again)");
    check(src_incb_extend(0x0D3Eu) && !arc_extend(0x0D3Eu),
          "the one bridged MIX-inert row is U+0D3E: the source's Extend eats the left anchor");

    // ---- 7. the three under-claims -------------------------------------
    std::printf("\n== consonant under-claims (source consonant, arc not) ==\n");
    int under_live_arc = 0;
    int under_inert_arc = 0;
    std::size_t under_priced = 0;
    for (const Block& b : kIndicBlocks) {
        for (char32_t cp = b.lo; cp <= b.hi; ++cp) {
            if (!src_incb_consonant(cp) || arc_consonant(cp)) continue;
            ++under_priced;
            char32_t linker = 0;
            if (!first_link_in_block(b.lo, b.hi, Set::Source, linker)) { --under_priced; continue; }
            const char32_t word[3] = {cp, linker, cp};
            const bool s = price(word, 3, kSrcModel);
            const bool a = price(word, 3, kArcModel);
            const bool x = price(word, 3, kMixModel);
            std::printf("  ");
            print_cp(cp);
            std::printf(" %-12s linker ", b.name);
            print_cp(linker);
            std::printf("  SRC=%s ARC=%s MIX=%s -> %s\n", yn(s), yn(a), yn(x),
                        (s != a) ? "LIVE (arc fails to suppress)" : "inert");
            if (s != a) ++under_live_arc; else ++under_inert_arc;
        }
    }
    std::printf("  consonant under-claims: %zu priced, %d live (ARC), %d inert (ARC)\n",
                under_priced, under_live_arc, under_inert_arc);
    check(under_priced == 3u, "3 consonant under-claims priced exactly once");
    check(under_live_arc == 3, "all 3 under-claims live in the opposite direction");

    // ---- 8. real words --------------------------------------------------
    std::printf("\n== real words, all three models ==\n");
    struct Sample {
        const char32_t* s;
        std::size_t n;
        const char* label;
    };
    const char32_t kannada_word[] = {0x0C95u, 0x0CA8u, 0x0CCDu, 0x0CA8u, 0x0CA1u};
    const char32_t kannada_word2[] = {0x0C97u, 0x0CCDu, 0x0C97u};
    // bridged with the code point the pricer actually found in the Kannada
    // block: U+0C81, which the source calls InCB=Extend and the arc's own
    // Extend table does not.
    const char32_t kannada_bridged[] = {0x0C95u, 0x0CCDu, 0x0C81u, 0x0C95u};
    const char32_t devanagari_word[] = {0x0915u, 0x0928u, 0x094Du, 0x0915u};
    const Sample samples[] = {
        {kannada_word, 5, "Kannada  (ka na virama na da)"},
        {kannada_word2, 3, "Kannada  (ga virama ga)"},
        {kannada_bridged, 4, "Kannada  (ka virama CANDRABINDU ka)  <- bridged"},
        {devanagari_word, 4, "Devanagari control (ka na virama ka)"},
    };
    for (const Sample& sm : samples) {
        std::printf("  %s\n    code points:", sm.label);
        for (std::size_t k = 0; k < sm.n; ++k) {
            std::printf(" ");
            print_cp(sm.s[k]);
        }
        std::printf("\n");
        for (std::size_t i = 1; i < sm.n; ++i) {
            const bool s = gb9c(sm.s, sm.n, i, kSrcModel);
            const bool a = gb9c(sm.s, sm.n, i, kArcModel);
            const bool x = gb9c(sm.s, sm.n, i, kMixModel);
            std::printf("    [%zu] boundary before ", i);
            print_cp(sm.s[i]);
            std::printf(": SRC=%s ARC=%s MIX=%s%s\n", yn(s), yn(a), yn(x),
                        (s != a) ? "  <-- DIVERGES (complete models)" : "");
        }
    }
    // the Devanagari control must fire under all three models
    check(gb9c(devanagari_word, 4, 3, kSrcModel) && gb9c(devanagari_word, 4, 3, kArcModel) &&
              gb9c(devanagari_word, 4, 3, kMixModel),
          "the Devanagari control fires GB9c under all three models");
    // the bridged Kannada word is the new result: MIX suppresses, ARC does not
    check(gb9c(kannada_bridged, 4, 3, kMixModel) && !gb9c(kannada_bridged, 4, 3, kArcModel) &&
              !gb9c(kannada_bridged, 4, 3, kSrcModel),
          "bridged Kannada word: MIX suppresses, both COMPLETE models do not");

    // ---- 9. the price of carrying Extend -------------------------------
    std::printf("\n== what carrying the arc's Extend table cost ==\n");
    std::printf("  consonant over-claims, minimal words : MIX %d live -> ARC %d live\n",
                cons_live_mix, cons_live_arc);
    std::printf("  consonant over-claims, bridged words : MIX %d live -> ARC %d live\n",
                bridge_live_mix, bridge_live_arc);
    std::printf("  linker over-claims                   : MIX %d live -> ARC %d live\n",
                link_live_mix, link_live_arc);
    check(cons_live_arc - cons_live_mix == 1,
          "exactly ONE minimal-word verdict moves: U+0D3E, inert -> live (item 3 CONFIRMED)");
    check(bridge_live_mix - bridge_live_arc == 37,
          "and 37 bridged-word verdicts move the other way: live -> inert");

    std::printf("\npass=%d fail=%d\n", g_pass, g_fail);
    return g_fail == 0 ? 0 : 1;
}
