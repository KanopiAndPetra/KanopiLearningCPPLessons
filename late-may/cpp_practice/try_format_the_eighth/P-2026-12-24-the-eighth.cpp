// ---------------------------------------------------------------------------
// P-2026-12-24 -- THE EIGHTH CODE POINT
//
// Dec 23 measured the symmetric difference between the arc's two Extend
// tables at 8 code points, non-nested, and called the generated header's
// comment ("The two sets differ, and the difference is exactly one code
// point: U+200C.") wrong about the size.
//
// Dec 14's own program asserted that same "exactly one" -- and PASSED.
// Both are true.  Dec 14's set was FILTERED:
//
//     d = gcb_extend - incb_extend - incb_linker        (generate-sets.py:110)
//
// and so is the generator's own assertion (EXPECT_D = [0x200C]).  The
// generator's stdout names the filter correctly.  Only the emitted header
// comment dropped it, and it also dropped the one code point that runs the
// other way (U+200D).
//
// This lesson prices all three readings over the whole code space, reads
// the comment and the generator off disk, and machine-checks every number
// in a corrected comment before proposing it.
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

// Binary search over a sorted, disjoint range table.  constexpr, so the
// whole sweep below is a pure function of the carried header.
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
[[nodiscard]] constexpr std::size_t table_size(const CodePointRange (&t)[N]) noexcept {
    std::size_t n = 0;
    for (std::size_t k = 0; k < N; ++k)
        n += static_cast<std::size_t>(t[k].hi - t[k].lo) + 1;
    return n;
}

[[nodiscard]] bool is_gcb_extend(char32_t cp) noexcept { return in_table(kGcbExtend, cp); }
[[nodiscard]] bool is_incb_extend(char32_t cp) noexcept { return in_table(kIncbExtend, cp); }
[[nodiscard]] bool is_incb_linker(char32_t cp) noexcept { return in_table(kIncbLinker, cp); }

struct Sweep {
    std::vector<char32_t> g_only;  // GCB=Extend and not InCB=Extend  (raw)
    std::vector<char32_t> i_only;  // InCB=Extend and not GCB=Extend  (raw)
    std::vector<char32_t> d;       // Dec 14 / generator: G \ I \ L    (filtered)
    std::size_t both = 0;
    std::size_t g_total = 0;
    std::size_t i_total = 0;
    std::size_t linker_total = 0;
    std::size_t linker_in_g = 0;
    std::size_t linker_in_i = 0;
    std::size_t code_points = 0;
};

[[nodiscard]] Sweep sweep() {
    Sweep s;
    for (char32_t cp = 0; cp <= kLastCodePoint; ++cp) {
        ++s.code_points;
        const bool g = is_gcb_extend(cp);
        const bool i = is_incb_extend(cp);
        const bool l = is_incb_linker(cp);
        if (g) ++s.g_total;
        if (i) ++s.i_total;
        if (l) {
            ++s.linker_total;
            if (g) ++s.linker_in_g;
            if (i) ++s.linker_in_i;
        }
        if (g && i) ++s.both;
        if (g && !i) s.g_only.push_back(cp);
        if (i && !g) s.i_only.push_back(cp);
        if (g && !i && !l) s.d.push_back(cp);  // the filtered reading
    }
    return s;
}

// --- reading the artifacts off disk -----------------------------------------

struct Found {
    bool present = false;
    std::size_t line = 0;
};

[[nodiscard]] Found find_fragment(const std::filesystem::path& file,
                                  std::string_view fragment) {
    std::ifstream in(file);
    if (!in) return {};
    std::string line;
    std::size_t n = 0;
    while (std::getline(in, line)) {
        ++n;
        if (line.find(fragment) != std::string::npos) return {true, n};
    }
    return {};
}

[[nodiscard]] bool read_whole(const std::filesystem::path& file, std::string& out) {
    std::ifstream in(file, std::ios::binary);
    if (!in) return false;
    out.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
    return true;
}

}  // namespace

int main() {
    const std::filesystem::path here = std::filesystem::path(__FILE__).parent_path();
    const std::filesystem::path header =
        here / "../try_format_virama_blocks/P-2026-12-14-unicode-extend-sets.h";
    const std::filesystem::path generator =
        here / "../try_format_conjunct_zwnj/P-2026-12-14-generate-sets.py";

    std::cout << "=== P-2026-12-24 -- THE EIGHTH CODE POINT ===\n\n";

    // -----------------------------------------------------------------------
    std::cout << "--- Section 1 -- the carried tables ---\n";
    // -----------------------------------------------------------------------
    {
        std::cout << "  kGcbExtend     rows " << std::size(kGcbExtend)
                  << "  code points " << table_size(kGcbExtend) << '\n'
                  << "  kIncbExtend    rows " << std::size(kIncbExtend)
                  << "  code points " << table_size(kIncbExtend) << '\n'
                  << "  kIncbLinker    rows " << std::size(kIncbLinker)
                  << "  code points " << table_size(kIncbLinker) << '\n'
                  << "  kIncbConsonant rows " << std::size(kIncbConsonant)
                  << "  code points " << table_size(kIncbConsonant) << '\n';

        expect(sorted_disjoint(kGcbExtend), "kGcbExtend is sorted + disjoint");
        expect(sorted_disjoint(kIncbExtend), "kIncbExtend is sorted + disjoint");
        expect(sorted_disjoint(kIncbLinker), "kIncbLinker is sorted + disjoint");
        expect(sorted_disjoint(kIncbConsonant), "kIncbConsonant is sorted + disjoint");
        expect(table_size(kGcbExtend) == 2198, "GCB=Extend is 2,198 (libc++ 21)");
        expect(table_size(kIncbExtend) == 2192, "InCB=Extend is 2,192 (UCD 16.0.0)");
        expect(table_size(kIncbLinker) == 6, "InCB=Linker is 6");
        std::cout << '\n';
    }

    const Sweep s = sweep();

    // -----------------------------------------------------------------------
    std::cout << "--- Section 2 -- the RAW difference (Dec 23's reading) ---\n";
    // -----------------------------------------------------------------------
    {
        std::cout << "  swept " << s.code_points << " code points\n"
                  << "  GCB=Extend " << s.g_total << "  InCB=Extend " << s.i_total
                  << "  both " << s.both << '\n'
                  << "  GCB=Extend but NOT InCB=Extend : " << s.g_only.size() << '\n';
        for (const char32_t cp : s.g_only)
            std::cout << "      " << cp_name(cp)
                      << (is_incb_linker(cp) ? "  (InCB=Linker)" : "  (not a linker)") << '\n';
        std::cout << "  InCB=Extend but NOT GCB=Extend : " << s.i_only.size() << '\n';
        for (const char32_t cp : s.i_only)
            std::cout << "      " << cp_name(cp) << '\n';
        std::cout << "  symmetric difference           : "
                  << s.g_only.size() + s.i_only.size() << '\n';

        expect(s.code_points == 1114112, "the sweep covered the whole code space");
        expect(s.g_only.size() == 7, "GCB=Extend \\ InCB=Extend is 7 (Dec 23)");
        expect(s.i_only.size() == 1, "InCB=Extend \\ GCB=Extend is 1 (Dec 23)");
        expect(s.g_only.size() + s.i_only.size() == 8,
               "the symmetric difference is 8, not 1");
        expect(!s.g_only.empty() && !s.i_only.empty(),
               "the two sets are NOT nested (each has a point the other lacks)");
        expect(s.i_only.size() == 1 && s.i_only[0] == kZwj,
               "the single InCB-only code point is U+200D ZWJ");
        expect(is_gcb_extend(kZwnj) && !is_incb_extend(kZwnj),
               "U+200C is GCB=Extend and NOT InCB=Extend");
        expect(!is_gcb_extend(kZwj) && is_incb_extend(kZwj),
               "U+200D is InCB=Extend and NOT GCB=Extend (its GCB is ZWJ)");
        expect(s.g_total - s.i_total == 6,
               "the sizes reconcile: 2,198 - 2,192 = 6 = 7 - 1");
        std::cout << '\n';
    }

    // -----------------------------------------------------------------------
    std::cout << "--- Section 3 -- the FILTERED difference (Dec 14's reading) ---\n";
    // -----------------------------------------------------------------------
    {
        std::cout << "  d = GCB=Extend \\ InCB=Extend \\ InCB=Linker : " << s.d.size() << '\n';
        for (const char32_t cp : s.d) std::cout << "      " << cp_name(cp) << '\n';

        // Dec 14's four assertions, replayed verbatim (conjunct-zwnj.cpp:404-412).
        expect(s.d.size() == 1, "exactly one code point separates the two Extends");
        expect(s.d.size() == 1 && s.d[0] == kZwnj,
               "and it is U+200C ZERO WIDTH NON-JOINER");
        expect(is_gcb_extend(kZwnj), "U+200C is GCB=Extend");
        expect(!is_incb_extend(kZwnj), "U+200C is NOT InCB=Extend");

        // The whole 1 -> 7 move is the linker filter, priced exactly.
        std::size_t removed = 0;
        std::size_t removed_are_linkers = 0;
        for (const char32_t cp : s.g_only) {
            if (is_incb_linker(cp)) {
                ++removed;
                if (std::find(s.d.begin(), s.d.end(), cp) == s.d.end())
                    ++removed_are_linkers;
            }
        }
        std::cout << "  of the 7 raw GCB-only code points, InCB=Linker : " << removed << '\n'
                  << "  and none of those is in the filtered set        : "
                  << removed_are_linkers << '\n';

        expect(removed == 6, "six of the seven are InCB=Linker");
        expect(removed_are_linkers == 6, "all six are removed by the filter");
        expect(s.g_only.size() - removed == s.d.size(),
               "7 - 6 = 1: the filter is the entire difference between the readings");
        expect(s.linker_in_g == 6, "all six linkers are GCB=Extend");
        expect(s.linker_in_i == 0, "no linker is InCB=Extend (the values are exclusive)");
        std::cout << '\n';
    }

    // -----------------------------------------------------------------------
    std::cout << "--- Section 4 -- what the artifacts actually say ---\n";
    // -----------------------------------------------------------------------
    {
        const Found in_header = find_fragment(header, "is exactly one code point");
        const Found in_gen = find_fragment(generator, "is exactly one code point");
        const Found gen_filter = find_fragment(generator, "gcb_extend - incb_extend - incb_linker");
        const Found gen_print = find_fragment(generator, "minus InCB=Extend u InCB=Linker");

        std::cout << "  header comment   \"is exactly one code point\" : "
                  << (in_header.present ? "present" : "absent");
        if (in_header.present) std::cout << " at line " << in_header.line;
        std::cout << "\n  generator emit   \"is exactly one code point\" : "
                  << (in_gen.present ? "present" : "absent");
        if (in_gen.present) std::cout << " at line " << in_gen.line;
        std::cout << "\n  generator computes d = gcb_extend - incb_extend - incb_linker : "
                  << (gen_filter.present ? "yes" : "no");
        if (gen_filter.present) std::cout << " at line " << gen_filter.line;
        std::cout << "\n  generator stdout names the filter                    : "
                  << (gen_print.present ? "yes" : "no");
        if (gen_print.present) std::cout << " at line " << gen_print.line;
        std::cout << '\n';

        // Dec 30 applied the corrected comment to all eleven artifacts, so the
        // unfiltered sentence is gone for good.  These two tripwires are
        // inverted rather than deleted: they now detect a revert.
        expect(!in_header.present, "the header no longer carries the unfiltered sentence");
        expect(!in_gen.present, "the generator no longer emits that sentence");
        expect(gen_filter.present, "the generator's own computation IS filtered");
        expect(gen_print.present, "the generator's own stdout names the filter");

        // and the guarded sentence that replaced it is present in both.
        const Found guarded_header = find_fragment(header, "Excluding InCB=Linker");
        const Found guarded_gen = find_fragment(generator, "Excluding InCB=Linker");
        expect(guarded_header.present, "the header carries the guarded sentence");
        expect(guarded_gen.present, "the generator emits the guarded sentence");

        // The six carried copies: any fix has to move them together.
        const char* const dirs[] = {
            "try_format_conjunct_zwnj", "try_format_rule_repaired",
            "try_format_the_1674",      "try_format_the_363",
            "try_format_the_49",        "try_format_virama_blocks"};
        std::string reference;
        bool all_read = true;
        std::size_t identical = 0;
        for (const char* const dir : dirs) {
            std::string bytes;
            const std::filesystem::path p =
                here / ".." / dir / "P-2026-12-14-unicode-extend-sets.h";
            if (!read_whole(p, bytes)) {
                all_read = false;
                continue;
            }
            if (reference.empty()) reference = bytes;
            if (bytes == reference) ++identical;
        }
        std::cout << "  carried header copies read " << std::size(dirs)
                  << ", byte-identical " << identical << '\n';
        expect(all_read, "all six carried header copies were readable");
        expect(identical == std::size(dirs),
               "all six copies are byte-identical (a fix must move all six)");
        std::cout << '\n';
    }

    // -----------------------------------------------------------------------
    std::cout << "--- Section 5 -- the corrected comment, machine-checked ---\n";
    // -----------------------------------------------------------------------
    {
        const char* const proposed[] = {
            "//   -- InCB=Extend, NOT the Grapheme_Cluster_Break property that is",
            "//   also called \"Extend\".  The two sets are NOT nested, and their",
            "//   symmetric difference is 8 code points:",
            "//     GCB=Extend \\ InCB=Extend = 7 -- the six InCB=Linker code",
            "//       points (U+094D U+09CD U+0ACD U+0B4D U+0C4D U+0D4D) plus",
            "//       U+200C ZERO WIDTH NON-JOINER;",
            "//     InCB=Extend \\ GCB=Extend = 1 -- U+200D ZERO WIDTH JOINER,",
            "//       whose Grapheme_Cluster_Break is ZWJ, not Extend.",
            "//   Excluding InCB=Linker, the difference is exactly one code",
            "//   point: U+200C.",
        };
        std::cout << "  proposed replacement for the two emitted lines:\n\n";
        for (const char* const line : proposed) std::cout << line << '\n';
        std::cout << '\n';

        // Every number the proposal asserts, checked against the sweep.
        const std::vector<char32_t> linkers = {0x094Du, 0x09CDu, 0x0ACDu,
                                               0x0B4Du, 0x0C4Du, 0x0D4Du};
        std::size_t linkers_are_g_only = 0;
        for (const char32_t cp : linkers) {
            bool found = false;
            for (const char32_t g : s.g_only)
                if (g == cp) found = true;
            if (found) ++linkers_are_g_only;
        }
        expect(s.g_only.size() + s.i_only.size() == 8,
               "proposal: symmetric difference is 8");
        expect(s.g_only.size() == 7, "proposal: GCB-only is 7");
        expect(s.i_only.size() == 1, "proposal: InCB-only is 1");
        expect(linkers_are_g_only == 6, "proposal: the six named linkers are all GCB-only");
        expect(s.g_only.size() - linkers_are_g_only == 1,
               "proposal: the seventh GCB-only point is the single non-linker");
        expect(s.d.size() == 1 && s.d[0] == kZwnj,
               "proposal: excluding InCB=Linker leaves exactly U+200C");
        std::cout << '\n';
    }

    std::cout << "=== pass=" << g_pass << " fail=" << g_fail << " ===\n";
    return g_fail == 0 ? 0 : 1;
}
