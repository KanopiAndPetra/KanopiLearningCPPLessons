// P-2026-12-20-kannada-consonants.cpp
//
// Closes Dec 19's "Where we go next" item (1) -- "Is Kannada's GB9c
// structurally impossible?"
//
// Dec 19 measured that the Kannada block holds ZERO source InCB=Linker
// code points, so under the source's own rule GB9c cannot fire for
// Kannada at all -- but the source's InCB=Consonant set was NOT measured
// per block, and the item turns on it:
//
//   "If Kannada consonants are InCB=Consonant with no linker in the
//    block, the arc's Kannada conjunct row is unreachable-by-construction
//    and the arc's linker over-claim is inert; if they are not, the arc is
//    inventing a rule the standard does not have."
//
// So today's lesson measures the CONSONANT side per block, and then runs
// GB9c itself -- once against the source's InCB=Linker set, once against
// the arc's own 13-row linker table -- over real Kannada and Devanagari
// words, to price the over-claim by what it actually does to a boundary.
//
// TODAY'S ANSWER: the Kannada block holds ZERO InCB=Consonant code
// points -- not "consonants but no linker".  So the arc's Kannada
// conjunct row invents a rule the standard does not have; and because
// GB9c is anchored at BOTH ends by a consonant, that row also moves no
// boundary at all.  Of the arc's nine linker over-claims, exactly one is
// live: U+0D3B, the Malayalam vertical bar virama (its block does hold
// source consonants).  The other eight are inert.
//
//
// The carried tables are NOT copied into this directory: they are
// included from the sibling lesson that committed them, so 36 KB of
// generated UCD data is not duplicated a third time.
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

// std::size is not reliably available through this toolchain's headers,
// so the array extent is read with a one-line template instead.
template <typename T, std::size_t N>
[[nodiscard]] constexpr std::size_t arr_size(const T (&)[N]) noexcept { return N; }

// ---- the arc's own restricted LINKER table, 13 rows, carried forward ----
//
// Copied row for row from P-2026-12-19-virama-blocks.cpp's
// kArcLinkerRows (itself from P-2026-12-18-the-363.cpp's kIndicLinker).
// This is the table the arc's GB9c consults for "is this a linker?".
struct ArcLinkerRow {
    char32_t lo;
    char32_t hi;
    const char* note;
};

constexpr ArcLinkerRow kArcLinkerRows[] = {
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

[[nodiscard]] constexpr bool arc_linker(char32_t cp) noexcept {
    for (const ArcLinkerRow& r : kArcLinkerRows) {
        if (cp >= r.lo && cp <= r.hi) return true;
    }
    return false;
}

// ---- UCD 16.0.0 source sets, via binary search --------------------------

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

// The binary search is only correct on a sorted, disjoint table, so that
// is checked rather than assumed.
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

template <std::size_t N>
[[nodiscard]] constexpr std::size_t count_in_block(const CodePointRange (&r)[N],
                                                   char32_t lo, char32_t hi) noexcept {
    std::size_t n = 0;
    for (char32_t cp = lo; cp <= hi; ++cp) {
        if (range_has(r, cp)) ++n;
    }
    return n;
}

[[nodiscard]] constexpr bool src_gcb_extend(char32_t cp) noexcept { return range_has(kGcbExtend, cp); }
[[nodiscard]] constexpr bool src_incb_extend(char32_t cp) noexcept { return range_has(kIncbExtend, cp); }
[[nodiscard]] constexpr bool src_incb_linker(char32_t cp) noexcept { return range_has(kIncbLinker, cp); }
[[nodiscard]] constexpr bool src_incb_consonant(char32_t cp) noexcept { return range_has(kIncbConsonant, cp); }

[[nodiscard]] const UnicodeBlock* block_of(char32_t cp) noexcept {
    for (const UnicodeBlock& b : kUnicodeBlocks) {
        if (cp >= b.lo && cp <= b.hi) return &b;
    }
    return nullptr;
}

[[nodiscard]] bool blocks_sorted_disjoint() noexcept {
    const std::size_t n = arr_size(kUnicodeBlocks);
    if (n == 0) return false;
    for (std::size_t i = 0; i < n; ++i) {
        if (kUnicodeBlocks[i].lo > kUnicodeBlocks[i].hi) return false;
        if (i > 0 && kUnicodeBlocks[i].lo <= kUnicodeBlocks[i - 1].hi) return false;
    }
    return true;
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

template <std::size_t N>
void print_intervals_in_block(const char* label,
                              const CodePointRange (&r)[N],
                              char32_t lo, char32_t hi) {
    std::printf("    %-16s ", label);
    bool any = false;
    bool in_run = false;
    char32_t start = 0;
    for (char32_t cp = lo; cp <= hi; ++cp) {
        const bool has = range_has(r, cp);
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

// ---- GB9c, run against either linker table ------------------------------
//
// GB9c:  InCB=Consonant [InCB=Extend InCB=Linker]* InCB=Linker
//                       [InCB=Extend InCB=Linker]* x InCB=Consonant
//
// Returns true when the boundary BETWEEN s[i-1] and s[i] is suppressed by
// GB9c.  The consonant and extend predicates are the SOURCE's in both
// runs; only the linker predicate varies, which isolates the arc's
// linker over-claim from every other difference.
//
// Note the arc's linker rows overlap the source's InCB=Extend set (U+0CCD
// is source InCB=Extend and arc-linker), so `is_linker` is tested
// independently of `is_extend` rather than as an else-branch.

enum class LinkerSet { Source, Arc };

[[nodiscard]] bool gb9c_suppresses(const char32_t* s, std::size_t n,
                                   std::size_t i, LinkerSet which) noexcept {
    if (i == 0 || i >= n) return false;
    if (!src_incb_consonant(s[i])) return false;

    bool saw_linker = false;
    std::size_t j = i;
    while (j > 0) {
        const char32_t cp = s[j - 1];
        const bool is_extend = src_incb_extend(cp);
        const bool is_linker = (which == LinkerSet::Source) ? src_incb_linker(cp)
                                                            : arc_linker(cp);
        if (!is_extend && !is_linker) break;
        if (is_linker) saw_linker = true;
        --j;
    }
    if (!saw_linker) return false;
    if (j == 0) return false;
    return src_incb_consonant(s[j - 1]);
}

struct Sample {
    const char* label;
    const char32_t* cps;
    std::size_t n;
};

// Real words: Kannada "kannada" (ka na virama na da) and the Devanagari
// control of the same shape (ka na virama ka).
constexpr char32_t kKannadaWord[] = {0x0C95u, 0x0CA8u, 0x0CCDu, 0x0CA8u, 0x0CA1u};
constexpr char32_t kDevanagariWord[] = {0x0915u, 0x0928u, 0x094Du, 0x0915u};
// A second Kannada conjunct, to show it is not one unlucky word.
constexpr char32_t kKannadaWord2[] = {0x0C97u, 0x0CCDu, 0x0C97u};

constexpr Sample kSamples[] = {
    {"Kannada  (ka na virama na da)", kKannadaWord, arr_size(kKannadaWord)},
    {"Kannada  (ga virama ga)", kKannadaWord2, arr_size(kKannadaWord2)},
    {"Devanagari control (ka na virama ka)", kDevanagariWord, arr_size(kDevanagariWord)},
};

}  // namespace

int main() {
    std::printf("P-2026-12-20 -- the CONSONANT side of the seven virama rows\n\n");

    // ---- section 1: the carried tables are what the search assumes -------
    std::printf("section 1 -- carried tables\n");
    check(sorted_disjoint(kGcbExtend), "kGcbExtend sorted + disjoint");
    check(sorted_disjoint(kIncbExtend), "kIncbExtend sorted + disjoint");
    check(sorted_disjoint(kIncbLinker), "kIncbLinker sorted + disjoint");
    check(sorted_disjoint(kIncbConsonant), "kIncbConsonant sorted + disjoint");
    check(blocks_sorted_disjoint(), "kUnicodeBlocks sorted + disjoint");
    std::printf("  kGcbExtend      %zu intervals, %zu code points\n",
                arr_size(kGcbExtend), code_points_in(kGcbExtend));
    std::printf("  kIncbExtend     %zu intervals, %zu code points\n",
                arr_size(kIncbExtend), code_points_in(kIncbExtend));
    std::printf("  kIncbLinker     %zu intervals, %zu code points\n",
                arr_size(kIncbLinker), code_points_in(kIncbLinker));
    std::printf("  kIncbConsonant  %zu intervals, %zu code points\n",
                arr_size(kIncbConsonant), code_points_in(kIncbConsonant));
    check(code_points_in(kIncbLinker) < code_points_in(kIncbConsonant),
          "source linkers are a small subset of source consonants");

    // ---- section 2: per-block InCB census -------------------------------
    std::printf("\nsection 2 -- per-block InCB census (source, UCD 16.0.0)\n");
    std::printf("  %-12s %-18s %9s %7s %7s %7s\n",
                "block", "range", "consonant", "linker", "iExtend", "gExtend");
    std::size_t kannada_consonants = 0;
    std::size_t kannada_linkers = 0;
    std::size_t satisfiable_blocks = 0;
    for (const Target& t : kTargets) {
        const std::size_t cons = count_in_block(kIncbConsonant, t.lo, t.hi);
        const std::size_t link = count_in_block(kIncbLinker, t.lo, t.hi);
        const std::size_t iext = count_in_block(kIncbExtend, t.lo, t.hi);
        const std::size_t gext = count_in_block(kGcbExtend, t.lo, t.hi);
        std::printf("  %-12s ", t.name);
        print_range(t.lo, t.hi);
        std::printf(" %9zu %7zu %7zu %7zu\n", cons, link, iext, gext);
        if (cons > 0 && link > 0) ++satisfiable_blocks;

        const UnicodeBlock* b = block_of(t.virama);
        check(b != nullptr && b->lo == t.lo && b->hi == t.hi,
              "target range matches the UCD block exactly");

        if (t.virama == 0x0CCDu) {
            kannada_consonants = cons;
            kannada_linkers = link;
        }
    }
    std::printf("\n  consonant intervals per block:\n");
    for (const Target& t : kTargets) {
        std::printf("  %s\n", t.name);
        print_intervals_in_block("InCB=Consonant", kIncbConsonant, t.lo, t.hi);
        print_intervals_in_block("InCB=Linker", kIncbLinker, t.lo, t.hi);
    }

    // ---- section 3: is block-internal GB9c satisfiable? -------------------
    std::printf("\nsection 3 -- block-internal GB9c satisfiability\n");
    std::printf("  (a block can satisfy GB9c on its own only if it holds both\n");
    std::printf("   an InCB=Consonant and an InCB=Linker)\n");
    for (const Target& t : kTargets) {
        const std::size_t cons = count_in_block(kIncbConsonant, t.lo, t.hi);
        const std::size_t link = count_in_block(kIncbLinker, t.lo, t.hi);
        std::printf("  %-12s consonants=%-4zu linkers=%-4zu -> %s\n",
                    t.name, cons, link,
                    (cons > 0 && link > 0) ? "satisfiable" : "NOT satisfiable");
    }
    check(kannada_consonants == 0, "Kannada block holds ZERO InCB=Consonant code points");
    check(kannada_linkers == 0, "Kannada block holds ZERO InCB=Linker code points");
    check(satisfiable_blocks == 6,
          "exactly six of the seven blocks can satisfy GB9c internally");

    // The Kannada virama itself, in the source's four predicates.
    std::printf("\n  the Kannada virama U+0CCD, in the source's own terms:\n");
    std::printf("    GCB=Extend     %s\n", src_gcb_extend(0x0CCDu) ? "yes" : "no");
    std::printf("    InCB=Extend    %s\n", src_incb_extend(0x0CCDu) ? "yes" : "no");
    std::printf("    InCB=Linker    %s\n", src_incb_linker(0x0CCDu) ? "yes" : "no");
    std::printf("    InCB=Consonant %s\n", src_incb_consonant(0x0CCDu) ? "yes" : "no");
    check(src_gcb_extend(0x0CCDu),
          "U+0CCD is GCB=Extend (the arc's Extend row is right)");
    check(src_incb_extend(0x0CCDu) && !src_incb_linker(0x0CCDu),
          "U+0CCD is InCB=Extend and NOT InCB=Linker (the arc's linker row over-claims)");
    check(arc_linker(0x0CCDu), "the arc's linker table claims U+0CCD anyway");

    // ---- section 4: GB9c itself, on real words --------------------------
    std::printf("\nsection 4 -- GB9c on real words (source vs arc linker table)\n");
    std::size_t divergences = 0;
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
            const bool src = gb9c_suppresses(s.cps, s.n, i, LinkerSet::Source);
            const bool arc = gb9c_suppresses(s.cps, s.n, i, LinkerSet::Arc);
            const bool differs = src != arc;
            if (src) sample_src_fired = true;
            if (arc) sample_arc_fired = true;
            if (differs) {
                ++divergences;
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
          "the Devanagari control fires GB9c under BOTH tables (the engine works)");
    check(kannada_divergences == 0,
          "the arc's Kannada linker row moves NO Kannada boundary");
    check(divergences == 0,
          "source and arc agree on every boundary of these three samples");

    // ---- section 5: the arc's linker table against the source ------------
    std::printf("\nsection 5 -- the arc's 13 linker rows against the source\n");
    std::size_t arc_over_claim_cps = 0;
    std::size_t arc_row_cps = 0;
    for (const ArcLinkerRow& r : kArcLinkerRows) {
        std::size_t in_src = 0;
        std::size_t total = 0;
        for (char32_t cp = r.lo; cp <= r.hi; ++cp) {
            ++total;
            if (src_incb_linker(cp)) ++in_src;
        }
        const std::size_t over = total - in_src;
        arc_over_claim_cps += over;
        arc_row_cps += total;
        std::printf("  %-34s ", r.note);
        print_range(r.lo, r.hi);
        std::printf("  source-linker %zu/%zu%s\n", in_src, total,
                    over > 0 ? "  <-- over-claim" : "");
    }
    std::printf("  the arc's %zu rows claim %zu code points, of which %zu are over-claims\n",
                arr_size(kArcLinkerRows), arc_row_cps, arc_over_claim_cps);

    std::size_t src_linkers = 0;
    std::size_t arc_linkers = 0;
    std::size_t under_claim_cps = 0;
    std::size_t src_linkers_outside_targets = 0;
    for (char32_t cp = 0; cp <= 0x10FFFFu; ++cp) {
        const bool s = src_incb_linker(cp);
        const bool a = arc_linker(cp);
        if (s) ++src_linkers;
        if (a) ++arc_linkers;
        if (s && !a) {
            ++under_claim_cps;
            if (under_claim_cps <= 20) {
                std::printf("  source linker the arc lacks: ");
                print_cp(cp);
                const UnicodeBlock* b = block_of(cp);
                std::printf(" (%s)\n", b ? b->name : "?");
            }
        }
        if (s) {
            bool in_target = false;
            for (const Target& t : kTargets) {
                if (cp >= t.lo && cp <= t.hi) in_target = true;
            }
            if (!in_target) ++src_linkers_outside_targets;
        }
    }
    std::printf("  full sweep: source linkers=%zu  arc linkers=%zu  "
                "arc under-claims=%zu\n",
                src_linkers, arc_linkers, under_claim_cps);
    std::printf("  source linkers outside the seven virama blocks: %zu\n",
                src_linkers_outside_targets);
    check(src_linkers == code_points_in(kIncbLinker),
          "full sweep agrees with the carried linker table's size");
    check(under_claim_cps == 0,
          "the arc's linker table claims every source linker (no under-claim)");

    // ---- section 6: price each over-claim by reachability ---------------
    //
    // An arc linker row can only move a boundary if its own block also
    // holds a source InCB=Consonant, because GB9c is anchored at BOTH ends
    // by a consonant.  So each over-claimed code point is priced by
    // building the minimal word <consonant, over-claim, consonant> and
    // running GB9c under both tables.
    std::printf("\nsection 6 -- is each over-claim reachable?\n");
    std::size_t live_over_claims = 0;
    std::size_t inert_over_claims = 0;
    bool kannada_row_inert = false;
    for (const ArcLinkerRow& r : kArcLinkerRows) {
        for (char32_t cp = r.lo; cp <= r.hi; ++cp) {
            if (src_incb_linker(cp)) continue;  // not an over-claim
            const UnicodeBlock* b = block_of(cp);
            char32_t anchor = 0;
            bool found = false;
            if (b != nullptr) {
                for (char32_t c = b->lo; c <= b->hi; ++c) {
                    if (src_incb_consonant(c)) {
                        anchor = c;
                        found = true;
                        break;
                    }
                }
            }
            std::printf("  ");
            print_cp(cp);
            std::printf(" %-22s ", b ? b->name : "?");
            if (!found) {
                ++inert_over_claims;
                if (cp == 0x0CCDu) kannada_row_inert = true;
                std::printf("no source consonant in block -> INERT\n");
            } else {
                const char32_t word[3] = {anchor, cp, anchor};
                const bool src = gb9c_suppresses(word, 3, 2, LinkerSet::Source);
                const bool arc = gb9c_suppresses(word, 3, 2, LinkerSet::Arc);
                if (!src && arc) {
                    ++live_over_claims;
                } else {
                    ++inert_over_claims;
                    if (cp == 0x0CCDu) kannada_row_inert = true;
                }
                std::printf("anchor ");
                print_cp(anchor);
                std::printf(" source=%-3s arc=%-3s -> %s\n",
                            src ? "yes" : "no", arc ? "yes" : "no",
                            (!src && arc) ? "LIVE divergence" : "inert");
            }
        }
    }
    std::printf("  over-claims: %zu live, %zu inert\n",
                live_over_claims, inert_over_claims);
    check(live_over_claims + inert_over_claims == arc_over_claim_cps,
          "every over-claim is priced exactly once");
    check(kannada_row_inert,
          "the Kannada over-claim is inert (its block has no source consonant)");
    check(live_over_claims > 0,
          "at least one over-claim is LIVE (the arc suppresses a boundary the source leaves)");

    std::printf("\npass=%d fail=%d\n", g_pass, g_fail);
    return g_fail == 0 ? 0 : 1;
}
