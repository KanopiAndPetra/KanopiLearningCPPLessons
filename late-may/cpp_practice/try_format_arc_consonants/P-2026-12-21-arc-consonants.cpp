// P-2026-12-21-arc-consonants.cpp
//
// Closes Dec 20's "Where we go next" item (1) -- THE LOAD-BEARING UNKNOWN:
//
//   "Today's pricing holds the consonant predicate at the SOURCE's set,
//    because the arc's consonant table was not carried into this file.
//    That is exactly why 8 of 9 over-claims read as inert.  If the arc
//    carries its own consonant table that covers Kannada, Balinese,
//    Javanese, Zanabazar Square, Masaram Gondi or Gunjala Gondi, those
//    rows stop being inert and become eight more live divergences.
//    Carry the arc's consonant table next and re-run the pricer against
//    it -- this is the one measurement that can overturn today's
//    headline."
//
// The arc's consonant table is CARRIED today, row for row, from
// P-2026-11-24-extend-table.cpp's kIndicConsonant (30 rows), alongside
// its 13-row kIndicLinker.  Everything else is held where Dec 20 held it:
// the source predicates come from the carried UCD 16.0.0 header, and the
// InCB=Extend predicate is the SOURCE's in every run, so the only thing
// that moves between the two models is which consonant table and which
// linker table the rule consults.
//
// TODAY'S ANSWER: the headline is overturned, but only halfway.  The arc
// DOES carry Kannada consonants (36 of them, which no Unicode release
// lists), so under the arc's own tables the Kannada virama row U+0CCD is a
// LIVE divergence -- Dec 20's "inert" was an artifact of holding the
// consonant predicate at the source's.  But the arc's consonant table
// stops at Malayalam: Balinese, Javanese, Zanabazar Square, Masaram Gondi
// and Gunjala Gondi hold no arc consonant either, so 7 of the 9 linker
// over-claims stay inert.  1 live becomes 2 live, not 9.
//
// The consonant table then has its own price: 38 arc-only code points (36
// Kannada, 2 Malayalam), 37 of them live, and 3 source consonants the arc
// lacks, all three live in the opposite direction.  The single inert
// over-claim is U+0D3E, and the reason is structural rather than a
// property of the tables: the source's InCB=Extend set contains it, so
// GB9c's [Extend|Linker]* run consumes the left anchor and the rule finds
// no consonant.
//
// Standard: C++23.
// Flags:    -Wall -Wextra -Wpedantic -Werror -Wshadow -Wconversion
//           -Wsign-conversion   (strict build, zero warnings)
//           plus an ASan+UBSan build of the same source.

#include <cstddef>
#include <cstdint>
#include <cstdio>

#include "../try_format_virama_blocks/P-2026-12-14-unicode-extend-sets.h"
#include "../try_format_virama_blocks/P-2026-12-18-unicode-blocks.h"

namespace {

template <typename T, std::size_t N>
[[nodiscard]] constexpr std::size_t arr_size(const T (&)[N]) noexcept { return N; }

// ---- the ARC's own two tables, carried row for row ---------------------
//
// From P-2026-11-24-extend-table.cpp: kIndicConsonant (31 rows) and
// kIndicLinker (13 rows).  Nov 23's census already showed the consonant
// table is not a restriction of libc++'s; today prices what that costs.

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

[[nodiscard]] constexpr bool arc_consonant(char32_t cp) noexcept {
    return arc_has(kArcConsonantRows, cp);
}
[[nodiscard]] constexpr bool arc_linker(char32_t cp) noexcept {
    return arc_has(kArcLinkerRows, cp);
}

// ---- UCD 16.0.0 source sets, via binary search -------------------------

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
    if (N == 0) return true;
    if (r[0].lo > r[0].hi) return false;
    for (std::size_t i = 1; i < N; ++i) {
        if (r[i].lo > r[i].hi) return false;
        if (r[i].lo <= r[i - 1].hi) return false;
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

[[nodiscard]] constexpr bool src_incb_extend(char32_t cp) noexcept { return range_has(kIncbExtend, cp); }
[[nodiscard]] constexpr bool src_incb_linker(char32_t cp) noexcept { return range_has(kIncbLinker, cp); }
[[nodiscard]] constexpr bool src_incb_consonant(char32_t cp) noexcept { return range_has(kIncbConsonant, cp); }

[[nodiscard]] bool arc_only_consonant(char32_t cp) noexcept {
    return arc_consonant(cp) && !src_incb_consonant(cp);
}
[[nodiscard]] bool src_only_consonant(char32_t cp) noexcept {
    return src_incb_consonant(cp) && !arc_consonant(cp);
}

using CpPred = bool (*)(char32_t);

[[nodiscard]] std::size_t count_pred(CpPred pred, char32_t lo, char32_t hi) noexcept {
    std::size_t n = 0;
    for (char32_t cp = lo; cp <= hi; ++cp) {
        if (pred(cp)) ++n;
    }
    return n;
}

[[nodiscard]] const UnicodeBlock* block_of(char32_t cp) noexcept {
    for (const UnicodeBlock& b : kUnicodeBlocks) {
        if (cp >= b.lo && cp <= b.hi) return &b;
    }
    return nullptr;
}

// ---- the seven virama rows and their blocks -----------------------------

struct Target {
    char32_t lo;
    char32_t hi;
    char32_t virama;
    const char* name;
};

constexpr Target kTargets[] = {
    {0x0900u, 0x097Fu, 0x094Du, "Devanagari"},
    {0x0980u, 0x09FFu, 0x09CDu, "Bengali"},
    {0x0A80u, 0x0AFFu, 0x0ACDu, "Gujarati"},
    {0x0B00u, 0x0B7Fu, 0x0B4Du, "Oriya"},
    {0x0C00u, 0x0C7Fu, 0x0C4Du, "Telugu"},
    {0x0C80u, 0x0CFFu, 0x0CCDu, "Kannada"},
    {0x0D00u, 0x0D7Fu, 0x0D4Du, "Malayalam"},
};

// ---- GB9c, run against either consonant table and either linker table ---
//
// GB9c:  InCB=Consonant [InCB=Extend InCB=Linker]* InCB=Linker
//                       [InCB=Extend InCB=Linker]* x InCB=Consonant
//
// Returns true when the boundary BETWEEN s[i-1] and s[i] is suppressed.
// The InCB=Extend predicate is the SOURCE's in every run -- the arc's own
// Extend table is a 363-interval object of its own (Dec 17/18) and is not
// carried here, so today's models differ ONLY in consonant and linker.

enum class ConsSet { Source, Arc };
enum class LinkSet { Source, Arc };

[[nodiscard]] bool cons_of(char32_t cp, ConsSet which) noexcept {
    return (which == ConsSet::Source) ? src_incb_consonant(cp) : arc_consonant(cp);
}
[[nodiscard]] bool link_of(char32_t cp, LinkSet which) noexcept {
    return (which == LinkSet::Source) ? src_incb_linker(cp) : arc_linker(cp);
}

[[nodiscard]] bool gb9c(const char32_t* s, std::size_t n, std::size_t i,
                        ConsSet cons, LinkSet link) noexcept {
    if (i == 0 || i >= n) return false;
    if (!cons_of(s[i], cons)) return false;

    bool saw_linker = false;
    std::size_t j = i;
    while (j > 0) {
        const char32_t cp = s[j - 1];
        const bool is_extend = src_incb_extend(cp);
        const bool is_linker = link_of(cp, link);
        if (!is_extend && !is_linker) break;
        if (is_linker) saw_linker = true;
        --j;
    }
    if (!saw_linker) return false;
    if (j == 0) return false;
    return cons_of(s[j - 1], cons);
}

// The first member of a set inside a block -- the anchor the pricer uses.
[[nodiscard]] bool first_cons_in_block(char32_t lo, char32_t hi, ConsSet which,
                                       char32_t& out) noexcept {
    for (char32_t cp = lo; cp <= hi; ++cp) {
        if (cons_of(cp, which)) {
            out = cp;
            return true;
        }
    }
    return false;
}

[[nodiscard]] bool first_link_in_block(char32_t lo, char32_t hi, LinkSet which,
                                       char32_t& out) noexcept {
    for (char32_t cp = lo; cp <= hi; ++cp) {
        if (link_of(cp, which)) {
            out = cp;
            return true;
        }
    }
    return false;
}

// ---- printing helpers ---------------------------------------------------

void print_cp(char32_t cp) {
    std::printf("U+%04X", static_cast<unsigned>(cp));
}

void print_range(char32_t lo, char32_t hi) {
    if (lo == hi) {
        print_cp(lo);
    } else {
        print_cp(lo);
        std::printf("..");
        print_cp(hi);
    }
}

void print_intervals(const char* label, CpPred pred, char32_t lo, char32_t hi) {
    std::printf("    %-16s ", label);
    bool any = false;
    bool in_run = false;
    char32_t start = 0;
    for (char32_t cp = lo; cp <= hi; ++cp) {
        const bool has = pred(cp);
        if (has && !in_run) {
            start = cp;
            in_run = true;
        } else if (!has && in_run) {
            if (any) std::printf(" ");
            print_range(start, cp - 1u);
            any = true;
            in_run = false;
        }
    }
    if (in_run) {
        if (any) std::printf(" ");
        print_range(start, hi);
        any = true;
    }
    if (!any) std::printf("(none)");
    std::printf("\n");
}

// ---- pass/fail harness --------------------------------------------------

int g_pass = 0;
int g_fail = 0;

void check(bool ok, const char* what) {
    if (ok) {
        ++g_pass;
    } else {
        ++g_fail;
    }
    std::printf("  [%s] %s\n", ok ? " ok " : "FAIL", what);
}

struct Sample {
    const char* label;
    const char32_t* cps;
    std::size_t n;
};

constexpr char32_t kKannadaWord[] = {0x0C95u, 0x0CA8u, 0x0CCDu, 0x0CA8u, 0x0CA1u};
constexpr char32_t kKannadaWord2[] = {0x0C97u, 0x0CCDu, 0x0C97u};
constexpr char32_t kDevanagariWord[] = {0x0915u, 0x0928u, 0x094Du, 0x0915u};

constexpr Sample kSamples[] = {
    {"Kannada  (ka na virama na da)", kKannadaWord, arr_size(kKannadaWord)},
    {"Kannada  (ga virama ga)", kKannadaWord2, arr_size(kKannadaWord2)},
    {"Devanagari control (ka na virama ka)", kDevanagariWord, arr_size(kDevanagariWord)},
};

}  // namespace

int main() {
    std::printf("P-2026-12-21 -- the ARC's own consonant table, and what it costs\n\n");

    // ---- section 1: the tables are what the searches assume -------------
    std::printf("section 1 -- carried tables and the arc's rows\n");
    check(sorted_disjoint(kGcbExtend), "kGcbExtend sorted + disjoint");
    check(sorted_disjoint(kIncbExtend), "kIncbExtend sorted + disjoint");
    check(sorted_disjoint(kIncbLinker), "kIncbLinker sorted + disjoint");
    check(sorted_disjoint(kIncbConsonant), "kIncbConsonant sorted + disjoint");
    check(arc_rows_sorted_disjoint(kArcConsonantRows),
          "the arc's 30 consonant rows sorted + disjoint");
    check(arc_rows_sorted_disjoint(kArcLinkerRows),
          "the arc's 13 linker rows sorted + disjoint");
    std::printf("  source InCB=Consonant  %2zu intervals, %zu code points\n",
                arr_size(kIncbConsonant), code_points_in(kIncbConsonant));
    std::printf("  source InCB=Linker     %2zu intervals, %zu code points\n",
                arr_size(kIncbLinker), code_points_in(kIncbLinker));
    std::printf("  arc    consonant rows  %2zu rows,      %zu code points\n",
                arr_size(kArcConsonantRows), arc_code_points(kArcConsonantRows));
    std::printf("  arc    linker rows     %2zu rows,      %zu code points\n",
                arr_size(kArcLinkerRows), arc_code_points(kArcLinkerRows));

    // ---- section 2: per-block consonant census ---------------------------
    std::printf("\nsection 2 -- per-block consonant census (source vs arc)\n");
    std::printf("  %-12s %-18s %6s %6s %9s %9s\n",
                "block", "range", "src", "arc", "arc-only", "src-only");
    std::size_t kannada_arc_cons = 0;
    std::size_t kannada_src_cons = 0;
    for (const Target& t : kTargets) {
        const std::size_t s = count_pred(src_incb_consonant, t.lo, t.hi);
        const std::size_t a = count_pred(arc_consonant, t.lo, t.hi);
        const std::size_t ao = count_pred(arc_only_consonant, t.lo, t.hi);
        const std::size_t so = count_pred(src_only_consonant, t.lo, t.hi);
        std::printf("  %-12s ", t.name);
        print_range(t.lo, t.hi);
        std::printf(" %6zu %6zu %9zu %9zu\n", s, a, ao, so);
        if (t.virama == 0x0CCDu) {
            kannada_arc_cons = a;
            kannada_src_cons = s;
        }
    }
    std::printf("\n  the arc's Kannada rows, against the source:\n");
    print_intervals("arc consonant", arc_consonant, 0x0C80u, 0x0CFFu);
    print_intervals("arc-only", arc_only_consonant, 0x0C80u, 0x0CFFu);
    print_intervals("source cons", src_incb_consonant, 0x0C80u, 0x0CFFu);
    check(kannada_src_cons == 0, "Kannada still holds ZERO source InCB=Consonant code points");
    check(kannada_arc_cons > 0, "the arc's consonant table DOES cover Kannada");

    // ---- section 3: full sweep of the arc's consonant table --------------
    std::printf("\nsection 3 -- full sweep, arc consonant table vs source\n");
    std::size_t src_cons_total = 0;
    std::size_t arc_cons_total = 0;
    std::size_t cons_over = 0;
    std::size_t cons_under = 0;
    std::size_t arc_outside_targets = 0;
    for (char32_t cp = 0; cp <= 0x10FFFFu; ++cp) {
        const bool s = src_incb_consonant(cp);
        const bool a = arc_consonant(cp);
        if (s) ++src_cons_total;
        if (a) {
            ++arc_cons_total;
            bool in_target = false;
            for (const Target& t : kTargets) {
                if (cp >= t.lo && cp <= t.hi) in_target = true;
            }
            if (!in_target) ++arc_outside_targets;
        }
        if (a && !s) ++cons_over;
        if (s && !a) {
            ++cons_under;
            if (cons_under <= 20) {
                const UnicodeBlock* b = block_of(cp);
                std::printf("  source consonant the arc LACKS: ");
                print_cp(cp);
                std::printf(" (%s)\n", b ? b->name : "?");
            }
        }
    }
    std::printf("  source consonants=%zu  arc consonants=%zu  "
                "arc-only(over)=%zu  source-only(under)=%zu\n",
                src_cons_total, arc_cons_total, cons_over, cons_under);
    std::printf("  arc consonant code points outside the seven Indic blocks: %zu\n",
                arc_outside_targets);
    check(src_cons_total == code_points_in(kIncbConsonant),
          "full sweep agrees with the carried source consonant table's size");
    check(arc_cons_total == arc_code_points(kArcConsonantRows),
          "full sweep agrees with the arc's 30 rows");
    check(arc_outside_targets == 0,
          "the arc's consonant table lives entirely inside the seven Indic blocks");
    check(arc_cons_total - src_cons_total == cons_over - cons_under,
          "the two totals reconcile through the over/under counts");
    check(cons_over == 38, "the arc over-claims 38 consonant code points");
    check(cons_under == 3, "the arc under-claims 3 consonant code points");
    check(kannada_arc_cons == 36,
          "36 of the 38 are Kannada (U+0C95..U+0CB9 plus the length mark U+0CDE)");

    // ---- section 4: the nine linker over-claims, re-priced ---------------
    //
    // Dec 20 priced these with the consonant predicate held at the SOURCE's
    // and got 1 live / 8 inert.  Today the anchor is drawn from the ARC's
    // own consonant table, and both models run their own pair of tables.
    std::printf("\nsection 4 -- the nine linker over-claims, priced under the ARC's consonants\n");
    std::size_t linker_live = 0;
    std::size_t linker_inert = 0;
    bool kannada_row_live = false;
    for (const ArcRow& r : kArcLinkerRows) {
        for (char32_t cp = r.lo; cp <= r.hi; ++cp) {
            if (src_incb_linker(cp)) continue;  // not an over-claim
            const UnicodeBlock* b = block_of(cp);
            char32_t anchor = 0;
            const bool found =
                (b != nullptr) && first_cons_in_block(b->lo, b->hi, ConsSet::Arc, anchor);
            std::printf("  ");
            print_cp(cp);
            std::printf(" %-22s ", b ? b->name : "?");
            if (!found) {
                ++linker_inert;
                std::printf("no ARC consonant in block -> INERT (unchanged)\n");
                continue;
            }
            const char32_t word[3] = {anchor, cp, anchor};
            const bool s = gb9c(word, 3, 2, ConsSet::Source, LinkSet::Source);
            const bool a = gb9c(word, 3, 2, ConsSet::Arc, LinkSet::Arc);
            const bool live = (!s && a);
            if (live) {
                ++linker_live;
                if (cp == 0x0CCDu) kannada_row_live = true;
            } else {
                ++linker_inert;
            }
            std::printf("arc anchor ");
            print_cp(anchor);
            std::printf(" source=%-3s arc=%-3s -> %s\n",
                        s ? "yes" : "no", a ? "yes" : "no",
                        live ? "LIVE divergence" : "inert");
        }
    }
    std::printf("  linker over-claims: %zu live, %zu inert\n", linker_live, linker_inert);
    check(linker_live + linker_inert == 9,
          "all nine linker over-claims priced exactly once");
    check(linker_live == 2,
          "exactly two linker over-claims are LIVE under the arc's own tables");
    check(kannada_row_live,
          "the Kannada row U+0CCD is LIVE -- Dec 20's 'inert' does not survive");
    check(linker_inert == 7,
          "the other seven stay inert: the arc has no consonant in those blocks either");

    // ---- section 5: the arc's consonant over-claims, priced --------------
    //
    // A consonant over-claim can only move a boundary if a linker sits
    // between two of it, so each one is priced on <cp, linker, cp> with the
    // linker drawn from the over-claim's own block: a SOURCE linker if the
    // block has one, otherwise the arc's own linker.
    std::printf("\nsection 5 -- the arc's consonant over-claims, priced\n");
    std::size_t cons_live = 0;
    std::size_t cons_inert = 0;
    std::size_t cons_unpriceable = 0;
    std::size_t priced_with_src_linker = 0;
    std::size_t priced_with_arc_linker = 0;
    char32_t inert_cons = 0;
    for (const ArcRow& r : kArcConsonantRows) {
        for (char32_t cp = r.lo; cp <= r.hi; ++cp) {
            if (src_incb_consonant(cp)) continue;  // not an over-claim
            const UnicodeBlock* b = block_of(cp);
            char32_t linker = 0;
            bool have = false;
            bool src_linker = false;
            if (b != nullptr) {
                if (first_link_in_block(b->lo, b->hi, LinkSet::Source, linker)) {
                    have = true;
                    src_linker = true;
                } else if (first_link_in_block(b->lo, b->hi, LinkSet::Arc, linker)) {
                    have = true;
                }
            }
            std::printf("  ");
            print_cp(cp);
            std::printf(" %-22s ", b ? b->name : "?");
            if (!have) {
                ++cons_unpriceable;
                std::printf("no linker in block -> UNPRICEABLE\n");
                continue;
            }
            if (src_linker) {
                ++priced_with_src_linker;
            } else {
                ++priced_with_arc_linker;
            }
            const char32_t word[3] = {cp, linker, cp};
            const bool s = gb9c(word, 3, 2, ConsSet::Source, LinkSet::Source);
            const bool a = gb9c(word, 3, 2, ConsSet::Arc, LinkSet::Arc);
            const bool live = (s != a);
            if (live) {
                ++cons_live;
            } else {
                ++cons_inert;
                inert_cons = cp;
            }
            std::printf("linker ");
            print_cp(linker);
            std::printf(" (%s) source=%-3s arc=%-3s -> %s",
                        src_linker ? "source" : "arc-only",
                        s ? "yes" : "no", a ? "yes" : "no",
                        live ? "LIVE divergence" : "inert");
            if (!live) {
                std::printf("  [code point is source InCB=Extend: %s]",
                            src_incb_extend(cp) ? "yes" : "no");
            }
            std::printf("\n");
        }
    }
    std::printf("  consonant over-claims: %zu live, %zu inert, %zu unpriceable\n",
                cons_live, cons_inert, cons_unpriceable);
    std::printf("  priced with a source linker: %zu, with an arc-only linker: %zu\n",
                priced_with_src_linker, priced_with_arc_linker);
    check(cons_live + cons_inert + cons_unpriceable == cons_over,
          "every consonant over-claim is priced exactly once");
    check(cons_unpriceable == 0, "every consonant over-claim has a linker in its own block");
    check(cons_live == 37 && cons_inert == 1,
          "37 of the 38 consonant over-claims are live; exactly one is inert");
    check(inert_cons == 0x0D3Eu && src_incb_extend(0x0D3Eu),
          "the inert one is U+0D3E: the source's InCB=Extend set contains it, so the "
          "[Extend|Linker]* run eats the left anchor and GB9c finds no consonant");

    // ---- section 6: the three under-claims, priced the other way ---------
    std::printf("\nsection 6 -- source consonants the arc LACKS, priced\n");
    std::size_t under_live = 0;
    std::size_t under_inert = 0;
    std::size_t under_unpriceable = 0;
    for (const CodePointRange& r : kIncbConsonant) {
        for (char32_t cp = r.lo; cp <= r.hi; ++cp) {
            if (arc_consonant(cp)) continue;  // not an under-claim
            const UnicodeBlock* b = block_of(cp);
            char32_t linker = 0;
            const bool have =
                (b != nullptr) && first_link_in_block(b->lo, b->hi, LinkSet::Source, linker);
            std::printf("  ");
            print_cp(cp);
            std::printf(" %-22s ", b ? b->name : "?");
            if (!have) {
                ++under_unpriceable;
                std::printf("no source linker in block -> UNPRICEABLE\n");
                continue;
            }
            const char32_t word[3] = {cp, linker, cp};
            const bool s = gb9c(word, 3, 2, ConsSet::Source, LinkSet::Source);
            const bool a = gb9c(word, 3, 2, ConsSet::Arc, LinkSet::Arc);
            const bool live = (s && !a);
            if (live) {
                ++under_live;
            } else {
                ++under_inert;
            }
            std::printf("linker ");
            print_cp(linker);
            std::printf(" source=%-3s arc=%-3s -> %s\n",
                        s ? "yes" : "no", a ? "yes" : "no",
                        live ? "LIVE (arc fails to suppress)" : "inert");
        }
    }
    std::printf("  consonant under-claims: %zu live, %zu inert, %zu unpriceable\n",
                under_live, under_inert, under_unpriceable);
    check(under_live + under_inert + under_unpriceable == cons_under,
          "every consonant under-claim is priced exactly once");
    check(under_live == 3, "all 3 under-claims are live, in the opposite direction");

    // ---- section 7: real words, both complete models ---------------------
    std::printf("\nsection 7 -- GB9c on real words (source/source vs arc/arc)\n");
    std::size_t word_divergences = 0;
    std::size_t kannada_divergences = 0;
    bool control_src_fired = false;
    bool control_arc_fired = false;
    for (const Sample& s : kSamples) {
        std::printf("  %s:", s.label);
        for (std::size_t i = 0; i < s.n; ++i) {
            std::printf(" ");
            print_cp(s.cps[i]);
        }
        std::printf("\n");
        bool sample_src_fired = false;
        bool sample_arc_fired = false;
        for (std::size_t i = 1; i < s.n; ++i) {
            const bool src = gb9c(s.cps, s.n, i, ConsSet::Source, LinkSet::Source);
            const bool arc = gb9c(s.cps, s.n, i, ConsSet::Arc, LinkSet::Arc);
            if (src) sample_src_fired = true;
            if (arc) sample_arc_fired = true;
            const bool differs = (src != arc);
            if (differs) {
                ++word_divergences;
                if (s.cps[0] >= 0x0C80u && s.cps[0] <= 0x0CFFu) ++kannada_divergences;
            }
            std::printf("    [%zu] boundary before ", i);
            print_cp(s.cps[i]);
            std::printf(": source=%-3s arc=%-3s %s\n",
                        src ? "yes" : "no", arc ? "yes" : "no",
                        differs ? "<-- DIVERGES" : "");
        }
        if (s.cps[0] == 0x0915u) {
            control_src_fired = sample_src_fired;
            control_arc_fired = sample_arc_fired;
        }
    }
    check(control_src_fired && control_arc_fired,
          "the Devanagari control fires GB9c under BOTH models (the engine works)");
    check(kannada_divergences > 0,
          "under the arc's own tables the Kannada words DO diverge from the source");

    // ---- section 8: the ledger ------------------------------------------
    std::printf("\nsection 8 -- the ledger\n");
    std::printf("  linker over-claims      : %zu live, %zu inert (Dec 20: 1 live, 8 inert)\n",
                linker_live, linker_inert);
    std::printf("  consonant over-claims   : %zu live, %zu inert\n", cons_live, cons_inert);
    std::printf("  consonant under-claims  : %zu live, %zu inert\n", under_live, under_inert);
    std::printf("  real-word divergences   : %zu (%zu Kannada)\n",
                word_divergences, kannada_divergences);
    check(word_divergences == kannada_divergences,
          "every real-word divergence is Kannada -- the Devanagari control agrees");

    std::printf("\npass=%d fail=%d\n", g_pass, g_fail);
    return g_fail == 0 ? 0 : 1;
}
