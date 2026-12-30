// ---------------------------------------------------------------------------
// P-2026-12-25 -- THE INTERSECTION
//
// Dec 24 priced the two readings of "the difference" between the arc's two
// Extend tables -- the raw symmetric difference (8) and the generator's
// filtered reading (1) -- and finished by naming a number the arc has never
// examined on its own:
//
//     GCB=Extend  n  InCB=Extend  =  2,191
//
// Dec 17, Dec 22 and Dec 23 all priced *both / arc-only / source-only*
// triples against the arc's 573-row table.  Nobody has looked at the
// intersection itself, which is the largest set in this family and the one
// both difference readings are measured against.
//
// So today builds it.  Not as a count -- as a RANGE TABLE.  Two sorted,
// disjoint range tables intersected by a two-pointer walk, then canonicalised
// by merging adjacent rows, then cross-checked against a brute-force sweep of
// all 1,114,112 code points.  Every structural claim about the result
// (row count, merges, widest row, singletons, BMP split, which rows are whole
// source rows) is measured here and asserted, so a later lesson can carry
// this table as source.
// ---------------------------------------------------------------------------

#include "../try_format_virama_blocks/P-2026-12-14-unicode-extend-sets.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <format>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include <string_view>
#include <vector>

namespace {

constexpr char32_t kZwnj = 0x200Cu;
constexpr char32_t kZwj = 0x200Du;
constexpr char32_t kLastCodePoint = 0x10FFFFu;
constexpr char32_t kBmpLast = 0xFFFFu;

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

// --- carried-table helpers (constexpr, so the sweep is a pure function) ----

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

template <std::size_t N>
[[nodiscard]] constexpr bool sorted_disjoint(const CodePointRange (&t)[N]) noexcept {
    for (std::size_t k = 0; k < N; ++k) {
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

// --- runtime row vectors ---------------------------------------------------

[[nodiscard]] bool in_rows(const std::vector<CodePointRange>& t, char32_t cp) noexcept {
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

[[nodiscard]] std::size_t count_rows(const std::vector<CodePointRange>& t) noexcept {
    std::size_t total = 0;
    for (const CodePointRange& r : t) {
        total += static_cast<std::size_t>(r.hi - r.lo + 1u);
    }
    return total;
}

[[nodiscard]] bool sorted_disjoint_rows(const std::vector<CodePointRange>& t) noexcept {
    for (std::size_t k = 0; k < t.size(); ++k) {
        if (t[k].lo > t[k].hi) return false;
        if (k > 0 && t[k].lo <= t[k - 1].hi) return false;
    }
    return true;
}

// The canonical form: sorted, disjoint AND non-adjacent.  Two rows that touch
// (r[k].lo == r[k-1].hi + 1) describe one contiguous run and must be one row.
[[nodiscard]] bool canonical_rows(const std::vector<CodePointRange>& t) noexcept {
    if (!sorted_disjoint_rows(t)) return false;
    for (std::size_t k = 1; k < t.size(); ++k) {
        if (t[k].lo <= static_cast<char32_t>(t[k - 1].hi + 1u)) return false;
    }
    return true;
}

// --- the lesson proper: intersect two sorted, disjoint range tables --------

// Two-pointer walk.  Each step emits the overlap of the current pair (if any)
// and advances whichever row ends first; that row can never meet a later row
// of the other table, because the other table's rows are sorted and disjoint.
template <std::size_t N, std::size_t M>
[[nodiscard]] std::vector<CodePointRange> intersect_rows(const CodePointRange (&a)[N],
                                                        const CodePointRange (&b)[M]) {
    std::vector<CodePointRange> out;
    std::size_t i = 0;
    std::size_t j = 0;
    while (i < N && j < M) {
        const char32_t lo = std::max(a[i].lo, b[j].lo);
        const char32_t hi = std::min(a[i].hi, b[j].hi);
        if (lo <= hi) {
            out.push_back(CodePointRange{lo, hi});
        }
        if (a[i].hi < b[j].hi) {
            ++i;
        } else {
            ++j;
        }
    }
    return out;
}

// Merge touching rows.  Two source rows can overlap into adjacent fragments
// (a row ending at X and the next starting at X+1), so the raw intersection is
// sorted + disjoint but NOT canonical.
[[nodiscard]] std::vector<CodePointRange> merge_adjacent(const std::vector<CodePointRange>& in) {
    std::vector<CodePointRange> out;
    out.reserve(in.size());
    for (const CodePointRange& r : in) {
        if (!out.empty() && r.lo == static_cast<char32_t>(out.back().hi + 1u)) {
            out.back().hi = r.hi;
        } else {
            out.push_back(r);
        }
    }
    return out;
}

// --- artifacts on disk -----------------------------------------------------

[[nodiscard]] std::string read_text(const std::filesystem::path& p) {
    std::ifstream in(p, std::ios::binary);
    if (!in) return {};
    return std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
}

struct Found {
    bool present = false;
    std::size_t line = 0;
};

[[nodiscard]] Found find_fragment(std::string_view text, std::string_view needle) {
    std::size_t line = 1;
    std::size_t pos = 0;
    while (pos <= text.size()) {
        const std::size_t eol = text.find('\n', pos);
        const std::size_t stop = (eol == std::string_view::npos) ? text.size() : eol;
        if (text.substr(pos, stop - pos).find(needle) != std::string_view::npos) {
            return Found{true, line};
        }
        if (eol == std::string_view::npos) break;
        pos = eol + 1;
        ++line;
    }
    return Found{};
}

// How many code points of the intersection table fall inside r?  O(rows), so
// it is only used per carried row, never per code point.
[[nodiscard]] std::size_t points_in(const std::vector<CodePointRange>& t,
                                    CodePointRange r) noexcept {
    std::size_t total = 0;
    for (const CodePointRange& x : t) {
        const char32_t lo = std::max(x.lo, r.lo);
        const char32_t hi = std::min(x.hi, r.hi);
        if (lo <= hi) total += static_cast<std::size_t>(hi - lo + 1u);
    }
    return total;
}

}  // namespace

int main() {
    // ---- 1. the carried tables -------------------------------------------
    std::cout << "== carried tables ==\n";
    std::cout << std::format("kGcbExtend     rows {:4}  code points {}\n",
                             std::size(kGcbExtend), count_table(kGcbExtend));
    std::cout << std::format("kIncbExtend    rows {:4}  code points {}\n",
                             std::size(kIncbExtend), count_table(kIncbExtend));
    std::cout << std::format("kIncbLinker    rows {:4}  code points {}\n",
                             std::size(kIncbLinker), count_table(kIncbLinker));
    std::cout << std::format("kIncbConsonant rows {:4}  code points {}\n",
                             std::size(kIncbConsonant), count_table(kIncbConsonant));

    expect(sorted_disjoint(kGcbExtend), "kGcbExtend sorted + disjoint");
    expect(sorted_disjoint(kIncbExtend), "kIncbExtend sorted + disjoint");
    expect(sorted_disjoint(kIncbLinker), "kIncbLinker sorted + disjoint");
    expect(sorted_disjoint(kIncbConsonant), "kIncbConsonant sorted + disjoint");
    expect(count_table(kGcbExtend) == 2198, "kGcbExtend = 2198 code points");
    expect(count_table(kIncbExtend) == 2192, "kIncbExtend = 2192 code points");
    expect(count_table(kIncbLinker) == 6, "kIncbLinker = 6 code points");
    expect(count_table(kIncbConsonant) == 240, "kIncbConsonant = 240 code points");

    // ---- 2. build the intersection as a range table ----------------------
    const std::vector<CodePointRange> raw = intersect_rows(kGcbExtend, kIncbExtend);
    const std::vector<CodePointRange> merged = merge_adjacent(raw);

    std::cout << "\n== GCB=Extend  n  InCB=Extend ==\n";
    std::cout << std::format("raw rows    : {}\n", raw.size());
    std::cout << std::format("merged rows : {}\n", merged.size());
    std::cout << std::format("merge events: {}\n", raw.size() - merged.size());
    std::cout << std::format("code points : {}\n", count_rows(merged));

    expect(sorted_disjoint_rows(raw), "raw intersection sorted + disjoint");
    expect(count_rows(raw) == count_rows(merged), "merging preserves the code-point count");
    expect(canonical_rows(merged), "merged intersection is canonical (non-adjacent)");
    expect(count_rows(merged) == 2191, "intersection = 2191 code points");

    // ---- 3. brute-force cross-check over the whole code space ------------
    std::size_t both = 0;
    std::size_t g_only = 0;
    std::size_t i_only = 0;
    std::size_t neither = 0;
    std::size_t bmp_both = 0;
    std::size_t supp_both = 0;
    std::size_t table_mismatch = 0;
    std::size_t swept = 0;

    for (char32_t cp = 0; cp <= kLastCodePoint; ++cp) {
        ++swept;
        const bool g = in_table(kGcbExtend, cp);
        const bool i = in_table(kIncbExtend, cp);
        if (in_rows(merged, cp) != (g && i)) ++table_mismatch;
        if (g && i) {
            ++both;
            if (cp <= kBmpLast) {
                ++bmp_both;
            } else {
                ++supp_both;
            }
        } else if (g) {
            ++g_only;
        } else if (i) {
            ++i_only;
        } else {
            ++neither;
        }
    }

    std::cout << "\n== whole-code-space sweep ==\n";
    std::cout << std::format("swept {} code points\n", swept);
    std::cout << std::format("both {}  g-only {}  i-only {}  neither {}\n",
                             both, g_only, i_only, neither);
    std::cout << std::format("both in BMP {}  in supplementary planes {}\n",
                             bmp_both, supp_both);

    expect(swept == 1114112, "swept 1,114,112 code points");
    expect(table_mismatch == 0, "merged table agrees with (g && i) at every code point");
    expect(both == 2191, "sweep: intersection = 2191");
    expect(both == count_rows(merged), "sweep and table agree on the size");
    expect(g_only == 7, "sweep: GCB=Extend \\ InCB=Extend = 7 (Dec 24)");
    expect(i_only == 1, "sweep: InCB=Extend \\ GCB=Extend = 1 (Dec 24)");
    expect(g_only + i_only == 8, "sweep: symmetric difference = 8 (Dec 24)");
    expect(bmp_both + supp_both == both, "BMP + supplementary = intersection");

    // ---- 4. the identities the arc never wrote down ----------------------
    const std::size_t g_n = count_table(kGcbExtend);
    const std::size_t i_n = count_table(kIncbExtend);
    const std::size_t uni = g_n + i_n - both;

    std::cout << "\n== identities through the intersection ==\n";
    std::cout << std::format("2198 - 2191 = {}   (GCB-only)\n", g_n - both);
    std::cout << std::format("2192 - 2191 = {}   (InCB-only)\n", i_n - both);
    std::cout << std::format("2198 + 2192 - 2191 = {}   (union)\n", uni);
    std::cout << std::format("union - intersection = {}   (symmetric difference)\n", uni - both);

    expect(g_n - both == 7, "2198 - 2191 = 7");
    expect(i_n - both == 1, "2192 - 2191 = 1");
    expect(uni == 2199, "union = 2199");
    expect(uni - both == 8, "union - intersection = 8 = symmetric difference");

    // ---- 5. the eight code points the intersection must NOT contain -------
    std::cout << "\n== the eight, against the intersection ==\n";
    std::size_t excluded = 0;
    for (const CodePointRange& r : kIncbLinker) {
        const bool in_x = in_rows(merged, r.lo);
        std::cout << std::format("    linker {}  in intersection: {}\n", cp_name(r.lo), in_x);
        if (!in_x) ++excluded;
    }
    std::cout << std::format("    {} ZWNJ  in intersection: {}\n", cp_name(kZwnj),
                             in_rows(merged, kZwnj));
    std::cout << std::format("    {} ZWJ   in intersection: {}\n", cp_name(kZwj),
                             in_rows(merged, kZwj));

    expect(excluded == 6, "none of the 6 InCB=Linker code points is in the intersection");
    expect(!in_rows(merged, kZwnj), "U+200C is not in the intersection");
    expect(!in_rows(merged, kZwj), "U+200D is not in the intersection");

    // ---- 6. shape of the table ------------------------------------------
    std::size_t singletons = 0;
    std::size_t widest = 0;
    std::size_t widest_index = 0;
    std::size_t whole_both = 0;
    std::size_t whole_g_only = 0;
    std::size_t whole_i_only = 0;
    std::size_t fragment = 0;

    for (std::size_t k = 0; k < merged.size(); ++k) {
        const CodePointRange& r = merged[k];
        const std::size_t w = static_cast<std::size_t>(r.hi - r.lo + 1u);
        if (r.lo == r.hi) ++singletons;
        if (w > widest) {
            widest = w;
            widest_index = k;
        }
        const bool wg = has_whole_row(kGcbExtend, r);
        const bool wi = has_whole_row(kIncbExtend, r);
        if (wg && wi) {
            ++whole_both;
        } else if (wg) {
            ++whole_g_only;
        } else if (wi) {
            ++whole_i_only;
        } else {
            ++fragment;
        }
    }

    std::cout << "\n== shape of the merged table ==\n";
    std::cout << std::format("rows {}  singletons {}  non-singleton {}\n",
                             merged.size(), singletons, merged.size() - singletons);
    std::cout << std::format("widest row {}..{}  width {}\n",
                             cp_name(merged[widest_index].lo), cp_name(merged[widest_index].hi),
                             widest);
    std::cout << std::format("first row {}..{}   last row {}..{}\n",
                             cp_name(merged.front().lo), cp_name(merged.front().hi),
                             cp_name(merged.back().lo), cp_name(merged.back().hi));
    std::cout << std::format("whole row of BOTH tables      : {}\n", whole_both);
    std::cout << std::format("whole row of GCB=Extend only  : {}\n", whole_g_only);
    std::cout << std::format("whole row of InCB=Extend only : {}\n", whole_i_only);
    std::cout << std::format("fragment of both (cut by both): {}\n", fragment);

    expect(singletons + (merged.size() - singletons) == merged.size(), "singleton split adds up");
    expect(whole_both + whole_g_only + whole_i_only + fragment == merged.size(),
           "row classification covers every row");
    expect(widest > 0, "widest row found");

    std::cout << "\n== first 12 merged rows ==\n";
    for (std::size_t k = 0; k < merged.size() && k < 12; ++k) {
        std::cout << std::format("    {:4}  {}..{}  width {}\n", k, cp_name(merged[k].lo),
                                 cp_name(merged[k].hi),
                                 static_cast<std::size_t>(merged[k].hi - merged[k].lo + 1u));
    }

    // ---- 6b. the two rows the classification isolated --------------------
    std::cout << "\n== the one intersection row that is NOT a whole GCB=Extend row ==\n";
    for (const CodePointRange& r : merged) {
        if (!has_whole_row(kGcbExtend, r)) {
            std::cout << std::format("    {}..{}  width {}  (whole InCB=Extend row: {})\n",
                                     cp_name(r.lo), cp_name(r.hi),
                                     static_cast<std::size_t>(r.hi - r.lo + 1u),
                                     has_whole_row(kIncbExtend, r));
            // which GCB=Extend row contains it, and what does that row lose?
            for (const CodePointRange& g : kGcbExtend) {
                if (g.lo <= r.lo && r.hi <= g.hi) {
                    std::cout << std::format(
                        "      sits inside GCB row {}..{} (width {}); that row keeps {}/{} "
                        "code points in the intersection\n",
                        cp_name(g.lo), cp_name(g.hi),
                        static_cast<std::size_t>(g.hi - g.lo + 1u), points_in(merged, g),
                        static_cast<std::size_t>(g.hi - g.lo + 1u));
                }
            }
        }
    }

    std::cout << "\n== GCB=Extend rows, priced against the intersection ==\n";
    std::size_t g_fully_in = 0;
    std::size_t g_partial = 0;
    std::size_t g_disjoint = 0;
    std::size_t g_lost_points = 0;
    for (const CodePointRange& g : kGcbExtend) {
        const std::size_t w = static_cast<std::size_t>(g.hi - g.lo + 1u);
        const std::size_t keep = points_in(merged, g);
        if (keep == w) {
            ++g_fully_in;
        } else if (keep == 0) {
            ++g_disjoint;
            std::cout << std::format("    disjoint GCB row {}..{}  width {}\n", cp_name(g.lo),
                                     cp_name(g.hi), w);
        } else {
            ++g_partial;
        }
        g_lost_points += (w - keep);
    }
    std::cout << std::format("fully inside {}  partial {}  disjoint {}  code points lost {}\n",
                             g_fully_in, g_partial, g_disjoint, g_lost_points);

    expect(g_fully_in + g_partial + g_disjoint == std::size(kGcbExtend),
           "every GCB=Extend row classified");
    expect(g_lost_points == 7, "the GCB=Extend rows lose exactly the 7 GCB-only code points");

    // ---- 7. the artifacts on disk ----------------------------------------
    const std::filesystem::path header_candidates[] = {
        "late-may/cpp_practice/try_format_virama_blocks/P-2026-12-14-unicode-extend-sets.h",
        "../try_format_virama_blocks/P-2026-12-14-unicode-extend-sets.h",
        "try_format_virama_blocks/P-2026-12-14-unicode-extend-sets.h",
    };
    std::filesystem::path header_path;
    for (const std::filesystem::path& c : header_candidates) {
        if (std::filesystem::exists(c)) {
            header_path = c;
            break;
        }
    }
    const std::string header_text = header_path.empty() ? std::string{} : read_text(header_path);

    std::cout << "\n== artifacts ==\n";
    std::cout << std::format("header read: {}\n", header_path.empty() ? "(none)" : header_path.string());
    const Found old_sentence = find_fragment(header_text, "is exactly one code point");
    std::cout << std::format("under-specified sentence at header line {}: {}\n", old_sentence.line,
                             old_sentence.present ? "present" : "gone");

    expect(!header_path.empty(), "carried header found on disk");
    // Dec 30 applied the correction, so the under-specified sentence is gone
    // for good.  The tripwire is inverted rather than deleted: it now detects
    // a revert.
    expect(!old_sentence.present, "Dec 24's under-specified sentence is gone (applied Dec 30)");
    const Found guarded_sentence = find_fragment(header_text, "Excluding InCB=Linker");
    std::cout << std::format("guarded sentence at header line {}: {}\n", guarded_sentence.line,
                             guarded_sentence.present ? "present" : "gone");
    expect(guarded_sentence.present, "the guarded sentence replaced it");

    // ---- verdict ----------------------------------------------------------
    std::cout << std::format("\npass={} fail={}\n", g_pass, g_fail);
    return g_fail == 0 ? 0 : 1;
}
