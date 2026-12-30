// P-2026-12-30-comment-truth.cpp -- Day 203: applying Dec 24's corrected comment.
//
// Dec 24 proposed a corrected comment for the generated header and left it
// unapplied, with a one-commit job spelled out.  Dec 25 armed a tripwire that
// asserted the under-specified sentence was STILL present.  Today applies the
// change to all eleven artifacts (6 headers + 5 generators) and then:
//
//   1. re-derives, from the carried tables alone, every number the new
//      comment asserts -- so the comment is not trusted, it is checked;
//   2. proves the eleven artifacts agree with each other;
//   3. confirms the tripwire's subject sentence is gone from every copy;
//   4. confirms the generator's filter still computes what it computed before.
//
// The point of the day: a comment that makes a factual claim is a testable
// artifact.  Applying it without measuring it would have traded one
// under-specified sentence for one unchecked one.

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

namespace fs = std::filesystem;

// ---- test harness ---------------------------------------------------------

static int g_pass = 0;
static int g_fail = 0;

static void expect(bool ok, std::string_view what) {
    if (ok) {
        ++g_pass;
        std::cout << std::format("  ok   {}\n", what);
    } else {
        ++g_fail;
        std::cout << std::format("  FAIL {}\n", what);
    }
}

// ---- membership over the carried range tables -----------------------------

template <std::size_t N>
[[nodiscard]] constexpr bool in_table(const CodePointRange (&t)[N], char32_t cp) noexcept {
    std::size_t lo = 0;
    std::size_t hi = N;
    while (lo < hi) {
        const std::size_t mid = lo + (hi - lo) / 2;
        if (cp < t[mid].lo)      hi = mid;
        else if (cp > t[mid].hi) lo = mid + 1;
        else                     return true;
    }
    return false;
}

template <std::size_t N>
[[nodiscard]] std::vector<char32_t> materialise(const CodePointRange (&t)[N]) {
    std::vector<char32_t> out;
    for (const CodePointRange& r : t) {
        for (char32_t cp = r.lo; cp <= r.hi; ++cp) {
            out.push_back(cp);
        }
    }
    return out;
}

template <std::size_t N>
[[nodiscard]] constexpr bool sorted_and_disjoint(const CodePointRange (&t)[N]) noexcept {
    for (std::size_t i = 1; i < N; ++i) {
        if (t[i - 1].hi >= t[i].lo) {
            return false;  // overlap or adjacency-collision
        }
    }
    return true;
}

// relative path for display, so the log is readable
[[nodiscard]] std::string e_relative(const fs::path& p) {
    const fs::path name = p.filename();
    return name.string() + " (in " + p.parent_path().filename().string() + ")";
}





// ---- the generator's own emitted text -------------------------------------

// The generator stores the header as a list of Python string literals.  This
// resolves one such literal the way Python would, so the generator's emitted
// bytes can be compared with the header on disk without running it (it
// fetches the UCD over the network, which a lesson must not do).
//
// The escape characters are named by their numeric code so that this file
// needs no backslash char literals of its own.
[[nodiscard]] std::string resolve_python_string_literal(std::string_view lit) {
    constexpr char kBackslash = 92;
    constexpr char kDoubleQuote = 34;
    constexpr char kNewline = 10;
    std::string out;
    out.reserve(lit.size());
    std::size_t i = 0;
    while (i < lit.size()) {
        const char c = lit[i];
        if (c == kBackslash && i + 1 < lit.size()) {
            const char n = lit[i + 1];
            if (n == kBackslash) {
                out.push_back(kBackslash);
                i += 2;
                continue;
            }
            if (n == kDoubleQuote) {
                out.push_back(kDoubleQuote);
                i += 2;
                continue;
            }
            if (n == kNewline) {
                out.push_back(kNewline);
                i += 2;
                continue;
            }
        }
        out.push_back(c);
        ++i;
    }
    return out;
}

// Pull the hdr list's string literals out of the generator source.
[[nodiscard]] std::vector<std::string> generator_emitted_lines(std::string_view src) {
    constexpr char kBackslash = 92;
    constexpr char kDoubleQuote = 34;
    constexpr char kNewline = 10;
    constexpr char kSpace = 32;
    constexpr char kTab = 9;
    const std::string_view anchor = "hdr = [";
    const std::size_t start = src.find(anchor);
    std::vector<std::string> lines;
    if (start == std::string_view::npos) {
        return lines;
    }
    std::size_t i = start + anchor.size();
    while (i < src.size()) {
        while (i < src.size() && (src[i] == kSpace || src[i] == kTab)) {
            ++i;
        }
        if (i < src.size() && src[i] == kDoubleQuote) {
            const std::size_t lit_start = i;
            ++i;
            while (i < src.size()) {
                if (src[i] == kBackslash) {
                    i += 2;
                    continue;
                }
                if (src[i] == kDoubleQuote) {
                    break;
                }
                ++i;
            }
            if (i >= src.size()) {
                break;
            }
            const std::string_view lit = src.substr(lit_start + 1, i - lit_start - 1);
            lines.push_back(resolve_python_string_literal(lit));
            ++i;
            if (i < src.size() && src[i] == kDoubleQuote) {
                ++i;
            }
            continue;
        }
        while (i < src.size() && src[i] != kNewline) {
            ++i;
        }
        ++i;
    }
    return lines;
}

// ---- artifact reading -----------------------------------------------------

struct Found {
    bool present = false;
    std::size_t line = 0;
};

[[nodiscard]] std::string read_text(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    if (!in) {
        return {};
    }
    std::string out;
    in.seekg(0, std::ios::end);
    const std::streamoff n = in.tellg();
    in.seekg(0, std::ios::beg);
    out.resize(static_cast<std::size_t>(n < 0 ? 0 : n));
    if (!out.empty()) {
        in.read(out.data(), static_cast<std::streamsize>(out.size()));
    }
    return out;
}

[[nodiscard]] Found find_fragment(std::string_view text, std::string_view needle) {
    Found f;
    std::size_t pos = text.find(needle);
    if (pos == std::string_view::npos) {
        return f;
    }
    f.present = true;
    f.line = 1;
    for (std::size_t i = 0; i < pos; ++i) {
        if (text[i] == '\n') {
            ++f.line;
        }
    }
    return f;
}

[[nodiscard]] std::size_t count_occurrences(std::string_view text, std::string_view needle) {
    std::size_t n = 0;
    std::size_t pos = text.find(needle);
    while (pos != std::string_view::npos) {
        ++n;
        pos = text.find(needle, pos + needle.size());
    }
    return n;
}

// ---- the comment under test ----------------------------------------------
//
// This is the exact text Dec 24 proposed and today applies.  It is written
// out here as data so the program can check the artifacts against it rather
// than against a loose recollection of it.

static constexpr std::string_view kOldSentence =
    "//   is exactly one code point: U+200C.";

static constexpr std::string_view kNewComment =
    "//   -- InCB=Extend, NOT the Grapheme_Cluster_Break property that is\n"
    "//   also called \"Extend\".  The two sets are NOT nested, and their\n"
    "//   symmetric difference is 8 code points:\n"
    "//     GCB=Extend \\ InCB=Extend = 7 -- the six InCB=Linker code\n"
    "//       points (U+094D U+09CD U+0ACD U+0B4D U+0C4D U+0D4D) plus\n"
    "//       U+200C ZERO WIDTH NON-JOINER;\n"
    "//     InCB=Extend \\ GCB=Extend = 1 -- U+200D ZERO WIDTH JOINER,\n"
    "//       whose Grapheme_Cluster_Break is ZWJ, not Extend.\n"
    "//   Excluding InCB=Linker, the difference is exactly one code\n"
    "//   point: U+200C.";

int main() {
    std::cout << "== P-2026-12-30 -- the corrected comment, measured ==\n\n";

    // ---- 1. the tables are sound before anything is asserted about them ----

    std::cout << "== carried tables ==\n";
    expect(sorted_and_disjoint(kGcbExtend), "kGcbExtend sorted and disjoint");
    expect(sorted_and_disjoint(kIncbExtend), "kIncbExtend sorted and disjoint");
    expect(sorted_and_disjoint(kIncbLinker), "kIncbLinker sorted and disjoint");
    expect(sorted_and_disjoint(kIncbConsonant), "kIncbConsonant sorted and disjoint");

    const std::vector<char32_t> g = materialise(kGcbExtend);
    const std::vector<char32_t> i = materialise(kIncbExtend);
    const std::vector<char32_t> l = materialise(kIncbLinker);
    const std::vector<char32_t> c = materialise(kIncbConsonant);

    std::cout << std::format("  GCB=Extend {}  InCB=Extend {}  InCB=Linker {}  InCB=Consonant {}\n",
                              g.size(), i.size(), l.size(), c.size());

    // ---- 2. re-derive EVERY number the new comment asserts ----------------

    std::cout << "\n== the comment's claims, re-derived ==\n";

    const std::vector<char32_t> g_only{};
    std::vector<char32_t> g_only_v;
    std::vector<char32_t> i_only_v;
    std::size_t both = 0;

    for (char32_t cp = 0; cp <= 0x10FFFF; ++cp) {
        const bool in_g = in_table(kGcbExtend, cp);
        const bool in_i = in_table(kIncbExtend, cp);
        if (in_g && in_i) {
            ++both;
        }
        if (in_g && !in_i) {
            g_only_v.push_back(cp);
        }
        if (in_i && !in_g) {
            i_only_v.push_back(cp);
        }
    }

    expect(g.size() == 2198u, "GCB=Extend is 2198");
    expect(i.size() == 2192u, "InCB=Extend is 2192");
    expect(l.size() == 6u, "InCB=Linker is 6");
    expect(both == 2191u, "GCB=Extend n InCB=Extend is 2191");

    // claim: symmetric difference is 8
    expect(g_only_v.size() + i_only_v.size() == 8u, "symmetric difference is 8");

    // claim: GCB=Extend \\ InCB=Extend = 7
    expect(g_only_v.size() == 7u, "GCB=Extend \\ InCB=Extend is 7");

    // claim: those 7 are the six linkers plus U+200C, by name
    const std::vector<char32_t> expected_g_only{
        0x094Du, 0x09CDu, 0x0ACDu, 0x0B4Du, 0x0C4Du, 0x0D4Du, 0x200Cu};
    expect(g_only_v == expected_g_only,
           "the 7 are U+094D U+09CD U+0ACD U+0B4D U+0C4D U+0D4D U+200C");

    // claim: InCB=Extend \\ GCB=Extend = 1, namely U+200D
    expect(i_only_v.size() == 1u, "InCB=Extend \\ GCB=Extend is 1");
    expect(i_only_v == std::vector<char32_t>{0x200Du},
           "that one is U+200D ZERO WIDTH JOINER");

    // claim: excluding InCB=Linker, the difference is exactly U+200C
    std::vector<char32_t> filtered;
    std::set_difference(g_only_v.begin(), g_only_v.end(), l.begin(), l.end(),
                        std::back_inserter(filtered));
    expect(filtered == std::vector<char32_t>{0x200Cu},
           "GCB=Extend \\ InCB=Extend \\ InCB=Linker is exactly U+200C");

    // the comment's reasoning depends on all six linkers being in GCB=Extend
    // and none of them being in InCB=Extend.
    bool all_linkers_in_g = true;
    bool no_linker_in_i = true;
    for (const char32_t cp : l) {
        if (!in_table(kGcbExtend, cp)) {
            all_linkers_in_g = false;
        }
        if (in_table(kIncbExtend, cp)) {
            no_linker_in_i = false;
        }
    }
    expect(all_linkers_in_g, "all six linkers are GCB=Extend");
    expect(no_linker_in_i, "no linker is InCB=Extend");

    // the comment names U+200D's GCB as ZWJ, not Extend.  We cannot read
    // GCB=ZWJ from these four tables, but we CAN check the consequence that
    // the comment relies on: U+200D is absent from GCB=Extend.
    expect(!in_table(kGcbExtend, 0x200Du),
           "U+200D is not in GCB=Extend (its GCB is ZWJ)");

    // and the six named linkers are exactly the linker table
    expect(expected_g_only.size() == l.size() + 1u,
           "the six linkers plus U+200C account for all 7");
    std::vector<char32_t> linkers_sorted = l;
    std::sort(linkers_sorted.begin(), linkers_sorted.end());
    expect(std::includes(g_only_v.begin(), g_only_v.end(),
                          linkers_sorted.begin(), linkers_sorted.end()),
           "the named six are the arc's six linkers");

    std::cout << "\n  the comment's numbers:\n";
    std::cout << std::format("    symmetric difference : {}\n", g_only_v.size() + i_only_v.size());
    std::cout << std::format("    GCB=Extend \\ InCB=Extend : {}  (six linkers + U+200C)\n", g_only_v.size());
    std::cout << std::format("    InCB=Extend \\ GCB=Extend : {}  (U+200D)\n", i_only_v.size());
    std::cout << std::format("    filtered residue       : {}\n", filtered.size());
    std::cout << std::format("    2198 - 2191 = {},  2192 - 2191 = {},  2198 - 2192 = {}\n",
                              g.size() - both, i.size() - both, g.size() - i.size());

    // ---- 3. the artifacts on disk ------------------------------------------

    // Resolve the practice root from this file's own location, so the program
    // finds the artifacts no matter what directory it is run from.
    fs::path root = fs::path(__FILE__).parent_path().parent_path();
    if (!fs::exists(root / "try_format_virama_blocks")) {
        root = fs::current_path().parent_path();
    }
    std::vector<fs::path> headers;
    std::vector<fs::path> generators;
    for (const fs::directory_entry& e : fs::directory_iterator(root)) {
        if (!e.is_directory()) {
            continue;
        }
        const fs::path h = e.path() / "P-2026-12-14-unicode-extend-sets.h";
        const fs::path gpy = e.path() / "P-2026-12-14-generate-sets.py";
        if (fs::exists(h)) {
            headers.push_back(h);
        }
        if (fs::exists(gpy)) {
            generators.push_back(gpy);
        }
    }
    std::sort(headers.begin(), headers.end());
    std::sort(generators.begin(), generators.end());

    std::cout << "\n== artifacts ==\n";
    std::cout << std::format("  headers found: {}, generators found: {}\n",
                              headers.size(), generators.size());
    expect(headers.size() == 6u, "six header copies");
    expect(generators.size() == 5u, "five generator copies");

    // every header must carry the new comment and must NOT carry the old
    // sentence.
    std::size_t headers_with_new = 0;
    std::size_t headers_with_old = 0;
    std::string first_header_text;
    for (const fs::path& h : headers) {
        const std::string text = read_text(h);
        if (text.empty()) {
            std::cout << std::format("  FAIL could not read {}\n", h.string());
            ++g_fail;
            continue;
        }
        if (first_header_text.empty()) {
            first_header_text = text;
        } else {
            expect(text == first_header_text, "header copy is byte-identical to the first");
        }
        if (text.find(kNewComment) != std::string::npos) {
            ++headers_with_new;
        }
        if (text.find(kOldSentence) != std::string::npos) {
            ++headers_with_old;
        }
        const Found old_at = find_fragment(text, "is exactly one code point");
        std::cout << std::format("    {:<74} old@{} new@{}\n",
                                  e_relative(h), old_at.line,
                                  find_fragment(text, "symmetric difference is 8 code points").line);
    }
    expect(headers_with_new == headers.size(), "every header carries the corrected comment");
    expect(headers_with_old == 0u, "no header carries the old under-specified sentence");

    // every generator must carry the new comment text and still carry the
    // filter whose result the old comment described.
    std::size_t gens_with_new = 0;
    std::size_t gens_with_filter = 0;
    std::size_t gens_with_old = 0;
    std::string first_gen_text;
    for (const fs::path& gp : generators) {
        const std::string text = read_text(gp);
        if (text.empty()) {
            std::cout << std::format("  FAIL could not read {}\n", gp.string());
            ++g_fail;
            continue;
        }
        if (first_gen_text.empty()) {
            first_gen_text = text;
        } else {
            expect(text == first_gen_text, "generator copy is byte-identical to the first");
        }
        // The generator stores the comment as ESCAPED PYTHON STRING LITERALS,
        // so it can never be compared against the rendered header text.  What
        // can be checked directly is that the generator carries the same
        // CLAIM -- every number and every named code point -- because those
        // are literal in both forms.
        if (text.find("symmetric difference is 8 code points") != std::string::npos &&
            text.find("U+094D U+09CD U+0ACD U+0B4D U+0C4D U+0D4D") != std::string::npos &&
            text.find("U+200C ZERO WIDTH NON-JOINER") != std::string::npos &&
            text.find("U+200D ZERO WIDTH JOINER") != std::string::npos &&
            text.find("InCB=Extend = 7") != std::string::npos &&
            text.find("GCB=Extend = 1") != std::string::npos) {
            ++gens_with_new;
        }
        if (text.find(kOldSentence) != std::string::npos) {
            ++gens_with_old;
        }
        if (text.find("gcb_extend - incb_extend - incb_linker") != std::string::npos) {
            ++gens_with_filter;
        }
    }
    expect(gens_with_new == generators.size(), "every generator emits the corrected comment");
    expect(gens_with_old == 0u, "no generator emits the old under-specified sentence");
    expect(gens_with_filter == generators.size(),
           "every generator still computes the filtered difference");

    // THE STRONGEST CHECK: the generator's emitted lines, with Python's string
    // escapes resolved, must equal the header on disk line for line over the
    // prose region.  If they diverge, the next regeneration would silently
    // undo today's edit.
    {
        const std::vector<std::string> emitted = generator_emitted_lines(first_gen_text);
        std::vector<std::string> disk_lines;
        {
            constexpr char kNewline = 10;
            std::string cur;
            for (const char ch : first_header_text) {
                if (ch == kNewline) {
                    disk_lines.push_back(cur);
                    cur.clear();
                } else {
                    cur.push_back(ch);
                }
            }
            if (!cur.empty()) {
                disk_lines.push_back(cur);
            }
        }
        std::cout << std::format("  generator emitted {} lines; header has {} lines\n",
                                  emitted.size(), disk_lines.size());
        expect(!emitted.empty(), "the generator's hdr list was read");

        // Locate the prose region in both: from the "WHY TWO TABLES" marker to
        // the "#pragma once" line.
        const std::string_view marker = "// WHY TWO TABLES";
        const std::string_view tail = "#pragma once";
        auto slice = [&](const std::vector<std::string>& v) {
            std::vector<std::string> out;
            bool inside = false;
            for (const std::string& l : v) {
                if (!inside) {
                    if (l.find(marker) != std::string::npos) {
                        inside = true;
                    } else {
                        continue;
                    }
                }
                out.push_back(l);
                if (l.find(tail) != std::string::npos) {
                    break;
                }
            }
            return out;
        };
        const std::vector<std::string> e_slice = slice(emitted);
        const std::vector<std::string> d_slice = slice(disk_lines);
        std::cout << std::format("  prose slice: generator {} lines, header {} lines\n",
                                  e_slice.size(), d_slice.size());
        expect(e_slice == d_slice,
               "the generator would re-emit this header's prose byte for byte");
        if (e_slice != d_slice) {
            const std::size_t n = std::min(e_slice.size(), d_slice.size());
            for (std::size_t idx = 0; idx < n; ++idx) {
                if (e_slice[idx] != d_slice[idx]) {
                    std::cout << std::format("    line {}: generator {}\n", idx, e_slice[idx]);
                    std::cout << std::format("    line {}: header    {}\n", idx, d_slice[idx]);
                    std::cout << std::format("    line {}: header    {}\n", idx, d_slice[idx]);
                    break;
                }
            }
        }
    }

    // ---- 4. the tripwire's subject is gone --------------------------------

    std::cout << "\n== tripwire ==\n";
    // The OLD sentence -- "is exactly one code point: U+200C." -- asserted
    // that the two sets differ by exactly one code point.  That claim was
    // wrong (it is 8) and it is the thing Dec 25's tripwire armed.  It must
    // be gone from every artifact.
    const std::size_t old_sentence_in_header =
        count_occurrences(first_header_text, "is exactly one code point: U+200C.");
    const std::size_t old_sentence_in_generator =
        count_occurrences(first_gen_text, "is exactly one code point: U+200C.");
    expect(old_sentence_in_header == 0u,
           "the old under-specified sentence is gone from the header");
    expect(old_sentence_in_generator == 0u,
           "the old under-specified sentence is gone from the generator");

    // The old sentence claimed the two SETS differ by exactly one code point.
    // The new comment makes a DIFFERENT and CORRECT claim: that EXCLUDING
    // InCB=Linker, the difference is exactly one code point.  That claim
    // is wrapped across two comment lines in the header, so it is matched
    // by its two halves rather than by a string with a newline in it.
    const std::size_t filtered_head_in_header =
        count_occurrences(first_header_text, "the difference is exactly one code");
    const std::size_t filtered_tail_in_header =
        count_occurrences(first_header_text, "point: U+200C.");
    const std::size_t filtered_head_in_generator =
        count_occurrences(first_gen_text, "the difference is exactly one code");
    expect(filtered_head_in_header == 1u,
           "the surviving filtered claim appears once in the header");
    expect(filtered_tail_in_header == 1u,
           "the surviving filtered claim tail appears once in the header");
    expect(filtered_head_in_generator == 1u,
           "the surviving filtered claim appears once in the generator");

    // The OLD sentence said the two sets differ by exactly one code point.
    // The NEW comment says the difference is exactly one code point ONLY
    // under the "Excluding InCB=Linker" guard.  So the phrase must appear
    // once -- and it must be the guarded one.  Counting the phrase alone
    // cannot distinguish the two, because both contain the same words;
    // what distinguishes them is the guard.
    const std::size_t guarded_in_header =
        count_occurrences(first_header_text,
                          "Excluding InCB=Linker, the difference is exactly one code");
    expect(guarded_in_header == 1u,
           "the only surviving one-code claim is the guarded one");

    // The UNGUARDED old form was: the two sets differ, and the difference
    // is exactly one code point.  It must be absent from every artifact.
    const std::size_t old_form_in_header =
        count_occurrences(first_header_text, "the two sets differ, and the difference");
    const std::size_t old_form_in_generator =
        count_occurrences(first_gen_text, "the two sets differ, and the difference");
    expect(old_form_in_header == 0u,
           "the old unguarded two-sets-differ claim is gone from the header");
    expect(old_form_in_generator == 0u,
           "the old unguarded two-sets-differ claim is gone from the generator");


    // ---- 5. the generator's own logic is untouched -------------------------

    std::cout << "\n== generator logic ==\n";
    expect(first_gen_text.find("EXPECT_D = [0x200C]") != std::string::npos,
           "EXPECT_D is still [0x200C]");
    expect(first_gen_text.find("EXPECT_GCB_EXTEND = 2198") != std::string::npos,
           "EXPECT_GCB_EXTEND is still 2198");
    expect(first_gen_text.find("EXPECT_INCB_EXTEND = 2192") != std::string::npos,
           "EXPECT_INCB_EXTEND is still 2192");
    expect(first_gen_text.find("EXPECT_INCB_LINKER = 6") != std::string::npos,
           "EXPECT_INCB_LINKER is still 6");

    // ---- verdict ------------------------------------------------------------

    std::cout << std::format("\npass={} fail={}\n", g_pass, g_fail);
    return g_fail == 0 ? 0 : 1;
}

