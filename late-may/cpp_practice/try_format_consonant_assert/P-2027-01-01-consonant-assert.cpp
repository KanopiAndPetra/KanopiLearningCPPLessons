// P-2027-01-01 — PRICING THE FIFTH ASSERTION: DOES libc++ 21's OWN InCB=Consonant
// TABLE AGREE WITH THE CARRIED kIncbConsonant (240 CODE POINTS)?
//
// Dec 31's notes (commit 128fa9c) left item (2) open:
//
//   "New: kIncbConsonant (240 code points) is unasserted. The generator pins
//    GCB=Extend, InCB=Extend, InCB=Linker and D against libc++ 21 and says
//    nothing about the consonant table. A fifth assertion would make the header
//    as trustworthy for consonants as for the other three -- but only if
//    libc++ 21's own consonant count can be measured the way the other four were."
//
// This lesson measures it. libc++ 21 keeps its Indic_Conjunct_Break table in
// <__format/indic_conjunct_break_table.h> behind a constexpr lookup:
//
//   std::__indic_conjunct_break::__get_property(char32_t) -> __property
//
// That is an INTERNAL libc++ header, so the measurement is pinned to this
// standard library -- which is exactly the pinning the generator already
// argues for in prose. The apparatus is validated by reproducing the two
// InCB counts the generator already pins (Extend 2192, Linker 6); only then is
// the Consonant comparison trusted.
//
// Standard: C++23.  Flags: -Wall -Wextra -Wpedantic -Werror -Wshadow
//                         -Wconversion -Wsign-conversion
// Build and run from the repository root:
//   clang++ -std=c++23 -O1 -g -Wall -Wextra -Wpedantic -Werror -Wshadow \
//       -Wconversion -Wsign-conversion \
//       -o /tmp/p0101_strict \
//       late-may/cpp_practice/try_format_consonant_assert/P-2027-01-01-consonant-assert.cpp
//   /tmp/p0101_strict [practice-root]
//
// The program is read-only: it never writes into the working tree.

#include <__format/indic_conjunct_break_table.h>

#include <algorithm>
#include <array>
#include <charconv>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <format>
#include <fstream>
#include <iterator>
#include <sstream>
#include <string>
#include <string_view>
#include <system_error>
#include <vector>

namespace fs = std::filesystem;

namespace {

using Cp = std::uint32_t;
using Prop = std::__indic_conjunct_break::__property;

constexpr Cp kMaxCodePoint = 0x10FFFF;
constexpr Cp kIndicLo      = 0x0900;
constexpr Cp kIndicHi      = 0x0D7F;
constexpr Cp kKannadaLo    = 0x0C80;
constexpr Cp kKannadaHi    = 0x0CFF;

constexpr std::array<std::string_view, 6> kHeaderDirs = {
    "try_format_conjunct_zwnj", "try_format_rule_repaired", "try_format_the_1674",
    "try_format_the_363",       "try_format_the_49",        "try_format_virama_blocks"};
constexpr std::string_view kHeaderName    = "P-2026-12-14-unicode-extend-sets.h";
constexpr std::string_view kGeneratorName = "P-2026-12-14-generate-sets.py";
constexpr std::string_view kGeneratorDir  = "try_format_the_49";

int g_pass = 0;
int g_fail = 0;

void expect(bool cond, const std::string& what) {
    std::printf("  %s %s\n", cond ? "ok  " : "FAIL", what.c_str());
    if (cond) ++g_pass;
    else ++g_fail;
}

bool read_file(const fs::path& p, std::string& out) {
    std::ifstream in(p, std::ios::binary);
    if (!in) return false;
    std::ostringstream ss;
    ss << in.rdbuf();
    out = ss.str();
    return true;
}

// The body of `inline constexpr CodePointRange <name>[] = { ... };`
std::string_view array_body(std::string_view text, std::string_view name) {
    const std::string key = std::format("inline constexpr CodePointRange {}[] = {{", name);
    const auto b = text.find(key);
    if (b == std::string_view::npos) return {};
    const auto start = b + key.size();
    const auto end   = text.find("};", start);
    if (end == std::string_view::npos) return {};
    return text.substr(start, end - start);
}

// `{0x0915u, 0x0939u},` -> {0x0915, 0x0939}.  std::from_chars does not accept a
// "0x" prefix, so the prefix is skipped by hand and base 16 does the rest; it
// stops at the `u` suffix on its own.
bool parse_ranges(std::string_view body, std::vector<std::array<Cp, 2>>& out) {
    std::size_t i = 0;
    while (true) {
        const auto open = body.find('{', i);
        if (open == std::string_view::npos) break;
        const auto close = body.find('}', open);
        if (close == std::string_view::npos) return false;

        const std::string_view item = body.substr(open + 1, close - open - 1);
        std::array<Cp, 2> v{};
        std::size_t p = 0;
        for (std::size_t k = 0; k < v.size(); ++k) {
            // Separators before each literal: whitespace, a comma, and the `u`
            // suffix left behind by the previous literal.  `u` is not a hex
            // digit, so skipping it here cannot eat part of a number.
            while (p < item.size() &&
                   (item[p] == ' ' || item[p] == ',' || item[p] == '\t' ||
                    item[p] == '\n' || item[p] == '\r' || item[p] == 'u' || item[p] == 'U')) {
                ++p;
            }
            if (p + 1 < item.size() && item[p] == '0' && (item[p + 1] == 'x' || item[p + 1] == 'X')) {
                p += 2;
            }
            const char* first = item.data() + p;
            const char* last  = item.data() + item.size();
            const auto res    = std::from_chars(first, last, v[k], 16);
            if (res.ec != std::errc{}) return false;
            p = static_cast<std::size_t>(res.ptr - item.data());
        }
        out.push_back(v);
        i = close + 1;
    }
    return !out.empty();
}

bool parse_table(std::string_view text, std::string_view name, std::vector<Cp>& out) {
    const std::string_view body = array_body(text, name);
    if (body.empty()) return false;

    std::vector<std::array<Cp, 2>> ranges;
    if (!parse_ranges(body, ranges)) return false;

    out.clear();
    for (const auto& r : ranges) {
        if (r[1] < r[0] || r[1] > kMaxCodePoint) return false;
        for (Cp cp = r[0]; cp <= r[1]; ++cp) out.push_back(cp);
    }
    return true;
}

bool strictly_increasing(const std::vector<Cp>& v) {
    return std::is_sorted(v.begin(), v.end()) &&
           std::adjacent_find(v.begin(), v.end()) == v.end();
}

struct Measured {
    std::vector<Cp> consonant;
    std::vector<Cp> extend;
    std::vector<Cp> linker;
    std::size_t none = 0;
};

Measured measure_libcxx() {
    Measured m;
    for (Cp cp = 0; cp <= kMaxCodePoint; ++cp) {
        switch (std::__indic_conjunct_break::__get_property(static_cast<char32_t>(cp))) {
            case Prop::__Consonant: m.consonant.push_back(cp); break;
            case Prop::__Extend:    m.extend.push_back(cp);    break;
            case Prop::__Linker:    m.linker.push_back(cp);    break;
            case Prop::__none:      ++m.none;                  break;
        }
    }
    return m;
}

struct SetDiff {
    std::vector<Cp> only_carried;
    std::vector<Cp> only_measured;
    bool equal() const { return only_carried.empty() && only_measured.empty(); }
};

SetDiff diff_sets(const std::vector<Cp>& carried, const std::vector<Cp>& measured) {
    SetDiff d;
    std::set_difference(carried.begin(), carried.end(), measured.begin(), measured.end(),
                        std::back_inserter(d.only_carried));
    std::set_difference(measured.begin(), measured.end(), carried.begin(), carried.end(),
                        std::back_inserter(d.only_measured));
    return d;
}

void print_cps(std::string_view label, const std::vector<Cp>& v, std::size_t max = 24) {
    std::printf("  %.*s (%zu):", static_cast<int>(label.size()), label.data(), v.size());
    std::size_t n = 0;
    for (const Cp cp : v) {
        if (n++ == max) {
            std::printf(" ...");
            break;
        }
        std::printf(" U+%04X", cp);
    }
    std::printf("\n");
}

std::size_t count_in(const std::vector<Cp>& v, Cp lo, Cp hi) {
    std::size_t n = 0;
    for (const Cp cp : v) {
        if (cp >= lo && cp <= hi) ++n;
    }
    return n;
}

// A constexpr sweep over the Indic blocks.  The lookup is constexpr, so the
// claim "libc++ 21 names these code points as InCB=Consonant" is checked by the
// compiler, not only at run time.
constexpr std::size_t count_consonants_in(Cp lo, Cp hi) {
    std::size_t n = 0;
    for (Cp cp = lo; cp <= hi; ++cp) {
        if (std::__indic_conjunct_break::__get_property(static_cast<char32_t>(cp)) ==
            Prop::__Consonant) {
            ++n;
        }
    }
    return n;
}

constexpr std::size_t kCompileTimeIndicConsonants = count_consonants_in(kIndicLo, kIndicHi);

static_assert(std::__indic_conjunct_break::__get_property(static_cast<char32_t>(0x0915)) ==
                  Prop::__Consonant,
              "U+0915 DEVANAGARI LETTER KA must be InCB=Consonant in libc++ 21");
static_assert(std::__indic_conjunct_break::__get_property(static_cast<char32_t>(0x094D)) ==
                  Prop::__Linker,
              "U+094D DEVANAGARI SIGN VIRAMA must be InCB=Linker in libc++ 21");
static_assert(std::__indic_conjunct_break::__get_property(static_cast<char32_t>(0x0041)) ==
                  Prop::__none,
              "U+0041 LATIN CAPITAL LETTER A must have no InCB property");
static_assert(kCompileTimeIndicConsonants > 0,
              "the constexpr sweep must find consonants in U+0900..U+0D7F");

} // namespace

int main(int argc, char** argv) {
    const fs::path root = (argc > 1) ? fs::path(argv[1]) : fs::path("late-may/cpp_practice");
    std::printf("practice root: %s\n", fs::absolute(root).string().c_str());

    // ---------------------------------------------------------------- 0 -----
    std::printf("\n-- 0. preconditions --\n");
    std::vector<std::string> copies;
    for (const std::string_view dir : kHeaderDirs) {
        std::string text;
        const bool ok = read_file(root / dir / kHeaderName, text);
        expect(ok, std::format("header present in {}", dir));
        if (ok) copies.push_back(std::move(text));
    }
    expect(copies.size() == kHeaderDirs.size(), "all six header copies are readable");
    if (copies.empty()) {
        std::printf("\npass=%d fail=%d\n", g_pass, g_fail);
        return 1;
    }

    bool all_same = true;
    for (std::size_t i = 1; i < copies.size(); ++i) {
        if (copies[i] != copies[0]) all_same = false;
    }
    expect(all_same, "all six header copies are byte-identical");

    std::string generator;
    const bool gen_ok = read_file(root / kGeneratorDir / kGeneratorName, generator);
    expect(gen_ok, "generator source readable");
    if (gen_ok) {
        expect(generator.find("EXPECT_INCB_LINKER") != std::string::npos,
               "the generator pins InCB=Linker");
        expect(generator.find("EXPECT_INCB_CONSONANT") == std::string::npos,
               "the generator pins NOTHING for InCB=Consonant (Dec 31's open item 2)");
    }

    const std::string& header = copies[0];

    // ---------------------------------------------------------------- 1 -----
    std::printf("\n-- 1. the carried tables, parsed out of the header text --\n");
    std::vector<Cp> carried_cons;
    std::vector<Cp> carried_ext;
    std::vector<Cp> carried_lnk;
    const bool p_cons = parse_table(header, "kIncbConsonant", carried_cons);
    const bool p_ext  = parse_table(header, "kIncbExtend", carried_ext);
    const bool p_lnk  = parse_table(header, "kIncbLinker", carried_lnk);
    expect(p_cons && p_ext && p_lnk, "all three InCB tables parsed");
    if (!(p_cons && p_ext && p_lnk)) {
        std::printf("\npass=%d fail=%d\n", g_pass, g_fail);
        return 1;
    }
    expect(carried_cons.size() == 240,
           std::format("carried kIncbConsonant is 240 code points (got {})", carried_cons.size()));
    expect(carried_ext.size() == 2192,
           std::format("carried kIncbExtend is 2192 code points (got {})", carried_ext.size()));
    expect(carried_lnk.size() == 6,
           std::format("carried kIncbLinker is 6 code points (got {})", carried_lnk.size()));
    expect(strictly_increasing(carried_cons) && strictly_increasing(carried_ext) &&
               strictly_increasing(carried_lnk),
           "all three carried sets are strictly increasing (sorted, no overlaps)");

    // ---------------------------------------------------------------- 2 -----
    std::printf("\n-- 2. libc++ 21's own InCB table, measured over U+0000..U+10FFFF --\n");
    const Measured m = measure_libcxx();
    std::printf("  libc++ 21: Consonant=%zu Extend=%zu Linker=%zu none=%zu\n",
                m.consonant.size(), m.extend.size(), m.linker.size(), m.none);

    // ---------------------------------------------------------------- 3 -----
    std::printf("\n-- 3. apparatus validation: do the two counts the generator already pins reproduce? --\n");
    expect(m.extend.size() == 2192,
           std::format("measured InCB=Extend is 2192 (got {})", m.extend.size()));
    expect(m.linker.size() == 6,
           std::format("measured InCB=Linker is 6 (got {})", m.linker.size()));

    const SetDiff d_ext = diff_sets(carried_ext, m.extend);
    expect(d_ext.equal(),
           std::format("carried kIncbExtend equals libc++'s Extend set (only-carried {}, only-libc++ {})",
                       d_ext.only_carried.size(), d_ext.only_measured.size()));
    const SetDiff d_lnk = diff_sets(carried_lnk, m.linker);
    expect(d_lnk.equal(),
           std::format("carried kIncbLinker equals libc++'s Linker set (only-carried {}, only-libc++ {})",
                       d_lnk.only_carried.size(), d_lnk.only_measured.size()));

    // ---------------------------------------------------------------- 4 -----
    std::printf("\n-- 4. the new claim: carried kIncbConsonant vs libc++'s Consonant set --\n");
    const SetDiff d_con = diff_sets(carried_cons, m.consonant);
    std::printf("  carried kIncbConsonant = %zu   libc++ 21 Consonant = %zu\n",
                carried_cons.size(), m.consonant.size());
    if (!d_con.only_carried.empty()) print_cps("carried but NOT in libc++", d_con.only_carried);
    if (!d_con.only_measured.empty()) print_cps("in libc++ but NOT carried", d_con.only_measured);
    expect(d_con.equal(),
           std::format("carried kIncbConsonant equals libc++ 21's own Consonant set (only-carried {}, only-libc++ {})",
                       d_con.only_carried.size(), d_con.only_measured.size()));

    // ---------------------------------------------------------------- 5 -----
    std::printf("\n-- 5. compile-time vs run-time agreement over U+0900..U+0D7F --\n");
    const std::size_t runtime_indic = count_in(m.consonant, kIndicLo, kIndicHi);
    const std::size_t carried_indic = count_in(carried_cons, kIndicLo, kIndicHi);
    std::printf("  constexpr sweep = %zu   run-time sweep = %zu   carried in range = %zu\n",
                kCompileTimeIndicConsonants, runtime_indic, carried_indic);
    expect(runtime_indic == kCompileTimeIndicConsonants,
           "the constexpr count equals the run-time count over the same range");
    expect(carried_indic == kCompileTimeIndicConsonants,
           "the carried table names the same number of consonants in that range");
    expect(carried_cons.back() <= kIndicHi,
           std::format("the whole carried consonant table lives inside U+0900..U+0D7F (max U+{:04X})",
                       carried_cons.back()));

    // ---------------------------------------------------------------- 6 -----
    std::printf("\n-- 6. mutation control: can this comparison fail? --\n");
    std::vector<Cp> mutated = carried_cons;
    const Cp dropped        = mutated.back();
    mutated.pop_back();
    const SetDiff d_mut = diff_sets(mutated, m.consonant);
    expect(!d_mut.equal(), "dropping one carried code point makes the comparison fail");
    expect(d_mut.only_measured.size() == 1 && d_mut.only_measured.front() == dropped,
           std::format("the control reports exactly the dropped code point U+{:04X}", dropped));

    // ---------------------------------------------------------------- 7 -----
    std::printf("\n-- 7. what the fifth assertion would be --\n");
    std::printf("  EXPECT_INCB_CONSONANT = %zu   (libc++ 21's own count)\n", m.consonant.size());
    std::printf("  the header already carries %zu; adding the assertion changes no emitted byte\n",
                carried_cons.size());
    expect(m.consonant.size() == carried_cons.size(),
           std::format("the fifth assertion can be pinned at the value the header already carries ({} vs {})",
                       m.consonant.size(), carried_cons.size()));

    // ---------------------------------------------------------------- 8 -----
    std::printf("\n-- 8. extra datum for Dec 29's item (2): the Kannada block U+0C80..U+0CFF --\n");
    const std::size_t kannada_libcxx  = count_in(m.consonant, kKannadaLo, kKannadaHi);
    const std::size_t kannada_carried = count_in(carried_cons, kKannadaLo, kKannadaHi);
    std::printf("  libc++ 21 names %zu Kannada consonants; the carried table names %zu\n",
                kannada_libcxx, kannada_carried);
    expect(kannada_libcxx == kannada_carried,
           "the two agree on the Kannada block as well");

    std::printf("\nthis program wrote nothing: every path it touched was read-only\n");
    std::printf("pass=%d fail=%d\n", g_pass, g_fail);
    return g_fail == 0 ? 0 : 1;
}
