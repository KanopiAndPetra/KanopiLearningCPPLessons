// P-2026-12-30-tripwire-retire.cpp -- Day 204: retiring the two armed tripwires.
//
// Today's earlier lesson applied Dec 24's corrected comment to all eleven
// artifacts (six header copies + five generator copies).  That made two
// assertions in the arc false forever:
//
//   * Dec 24's P-2026-12-24-the-eighth.cpp expected the unfiltered sentence
//     "is exactly one code point" to be PRESENT in the header and the generator;
//   * Dec 25's P-2026-12-25-the-intersection.cpp expected the same sentence to
//     still be present ("unapplied").
//
// Both programs therefore fail now.  A tripwire whose subject was deliberately
// removed must be INVERTED, not deleted: the check still has a job, and the
// job is now to detect a revert.
//
// This program does the retiring and then checks the retirement:
//
//   1. census -- all 6 header copies and all 5 generator copies carry the
//      guarded sentence and none carries the unfiltered one;
//   2. the six header copies are still byte-identical (Dec 24's constraint
//      that a fix has to move all six together);
//   3. every number the guarded sentence asserts is re-derived from the
//      carried tables, so retiring the old check did not install an unchecked
//      sentence in its place;
//   4. MUTATION CONTROL -- a reverted header is synthesised in memory, written
//      to /tmp, read back, and audited.  The retired checks must fire on it.
//      Without this, "the sentence is gone" is a check that passes because it
//      can never fail.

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
#include <system_error>
#include <vector>

namespace fs = std::filesystem;

namespace {

std::size_t g_pass = 0;
std::size_t g_fail = 0;

void expect(bool ok, std::string_view what) {
    if (ok) {
        ++g_pass;
        std::cout << std::format("  ok   {}\n", what);
    } else {
        ++g_fail;
        std::cout << std::format("  FAIL {}\n", what);
    }
}

struct Found {
    bool present = false;
    std::size_t line = 0;
};

// Line-numbered substring search over already-read text.
[[nodiscard]] Found find_in_text(std::string_view text, std::string_view needle) {
    Found f;
    std::size_t line = 1;
    std::size_t pos = 0;
    while (pos <= text.size()) {
        const std::size_t nl = text.find('\n', pos);
        const std::string_view cur =
            (nl == std::string_view::npos) ? text.substr(pos) : text.substr(pos, nl - pos);
        if (cur.find(needle) != std::string_view::npos) {
            f.present = true;
            f.line = line;
            return f;
        }
        if (nl == std::string_view::npos) break;
        ++line;
        pos = nl + 1;
    }
    return f;
}

[[nodiscard]] bool read_whole(const fs::path& p, std::string& out) {
    std::ifstream in(p, std::ios::binary);
    if (!in) return false;
    out.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
    return true;
}

template <std::size_t N>
[[nodiscard]] bool in_table(const CodePointRange (&t)[N], char32_t cp) noexcept {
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
        for (char32_t cp = r.lo; cp <= r.hi; ++cp) out.push_back(cp);
    }
    return out;
}

constexpr std::string_view kOldFragment     = "is exactly one code point";
constexpr std::string_view kGuardedFragment = "Excluding InCB=Linker";

// Returns the number of retired checks this artifact violates.
[[nodiscard]] std::size_t audit(std::string_view label, std::string_view text) {
    const Found old_f = find_in_text(text, kOldFragment);
    const Found new_f = find_in_text(text, kGuardedFragment);
    std::size_t violations = 0;
    if (old_f.present) ++violations;   // retired check 1: the old sentence must be gone
    if (!new_f.present) ++violations;  // retired check 2: the guarded sentence must be there
    std::cout << std::format("  {:<46} old:{:>7}  guarded:{:>7}\n", label,
                             old_f.present ? "PRESENT" : "absent",
                             new_f.present ? "present" : "ABSENT");
    return violations;
}

// The revert a careless hand would make: the guarded line becomes the
// unfiltered sentence again.
[[nodiscard]] std::string revert_comment(std::string_view text) {
    std::string out;
    out.reserve(text.size() + 64);
    std::size_t pos = 0;
    while (pos <= text.size()) {
        const std::size_t nl = text.find('\n', pos);
        const std::string_view line =
            (nl == std::string_view::npos) ? text.substr(pos) : text.substr(pos, nl - pos);
        if (line.find(kGuardedFragment) != std::string_view::npos) {
            out.append("//   the difference is exactly one code point: U+200C.");
        } else {
            out.append(line);
        }
        if (nl == std::string_view::npos) break;
        out.push_back('\n');
        pos = nl + 1;
    }
    return out;
}

}  // namespace

int main() {
    std::cout << "=== P-2026-12-30 -- RETIRING THE TWO TRIPWIRES ===\n\n";

    // ---- 1. census ---------------------------------------------------------

    fs::path root = fs::path(__FILE__).parent_path().parent_path();
    if (!fs::exists(root / "try_format_virama_blocks")) {
        root = fs::current_path().parent_path();
    }

    std::vector<fs::path> headers;
    std::vector<fs::path> generators;
    for (const fs::directory_entry& e : fs::directory_iterator(root)) {
        if (!e.is_directory()) continue;
        const fs::path h = e.path() / "P-2026-12-14-unicode-extend-sets.h";
        const fs::path g = e.path() / "P-2026-12-14-generate-sets.py";
        if (fs::exists(h)) headers.push_back(h);
        if (fs::exists(g)) generators.push_back(g);
    }
    std::sort(headers.begin(), headers.end());
    std::sort(generators.begin(), generators.end());

    std::cout << std::format("-- 1. census ({} header copies, {} generator copies) --\n",
                             headers.size(), generators.size());

    std::string reference;
    std::size_t identical = 0;
    std::size_t violations = 0;
    bool all_read = true;

    for (const fs::path& p : headers) {
        std::string bytes;
        if (!read_whole(p, bytes)) {
            all_read = false;
            continue;
        }
        if (reference.empty()) reference = bytes;
        if (bytes == reference) ++identical;
        violations += audit(p.parent_path().filename().string(), bytes);
    }
    for (const fs::path& p : generators) {
        std::string bytes;
        if (!read_whole(p, bytes)) {
            all_read = false;
            continue;
        }
        violations += audit(p.parent_path().filename().string() + " (generator)", bytes);
    }

    expect(all_read, "every artifact was readable");
    expect(headers.size() == 6u, "six header copies");
    expect(generators.size() == 5u, "five generator copies");
    expect(violations == 0u,
           "all eleven: unfiltered sentence gone AND guarded sentence present");

    // ---- 2. the copies still move together --------------------------------

    std::cout << "\n-- 2. the six header copies --\n";
    std::cout << std::format("  byte-identical to the first copy: {} of {}\n", identical,
                             headers.size());
    expect(identical == headers.size(),
           "all six header copies are byte-identical (a fix must move all six)");

    // ---- 3. the guarded sentence's numbers, re-derived ---------------------

    std::cout << "\n-- 3. re-deriving the guarded sentence from the carried tables --\n";

    const std::vector<char32_t> g = materialise(kGcbExtend);
    const std::vector<char32_t> i = materialise(kIncbExtend);
    const std::vector<char32_t> l = materialise(kIncbLinker);

    std::vector<char32_t> both;
    std::vector<char32_t> g_only;
    std::vector<char32_t> i_only;
    std::vector<char32_t> filtered;
    std::set_intersection(g.begin(), g.end(), i.begin(), i.end(), std::back_inserter(both));
    std::set_difference(g.begin(), g.end(), i.begin(), i.end(), std::back_inserter(g_only));
    std::set_difference(i.begin(), i.end(), g.begin(), g.end(), std::back_inserter(i_only));
    std::set_difference(g_only.begin(), g_only.end(), l.begin(), l.end(),
                        std::back_inserter(filtered));

    expect(g.size() == 2198u, "GCB=Extend is 2198");
    expect(i.size() == 2192u, "InCB=Extend is 2192");
    expect(l.size() == 6u, "InCB=Linker is 6");
    expect(both.size() == 2191u, "GCB=Extend n InCB=Extend is 2191");
    expect(g_only.size() + i_only.size() == 8u, "the symmetric difference is 8");
    expect(g_only.size() == 7u, "GCB=Extend \\ InCB=Extend is 7");
    expect(i_only.size() == 1u, "InCB=Extend \\ GCB=Extend is 1");
    expect(g_only == std::vector<char32_t>{0x094Du, 0x09CDu, 0x0ACDu, 0x0B4Du, 0x0C4Du,
                                           0x0D4Du, 0x200Cu},
           "the 7 are U+094D U+09CD U+0ACD U+0B4D U+0C4D U+0D4D U+200C");
    expect(i_only == std::vector<char32_t>{0x200Du}, "the 1 is U+200D ZERO WIDTH JOINER");
    expect(filtered == std::vector<char32_t>{0x200Cu},
           "excluding InCB=Linker, the difference is exactly U+200C");
    expect(in_table(kGcbExtend, 0x200Cu) && !in_table(kIncbExtend, 0x200Cu) &&
               !in_table(kIncbLinker, 0x200Cu),
           "U+200C is GCB=Extend, not InCB=Extend, not InCB=Linker");

    std::cout << std::format("  symmetric difference {}   G-only {}   I-only {}   filtered {}\n",
                             g_only.size() + i_only.size(), g_only.size(), i_only.size(),
                             filtered.size());

    // ---- 4. mutation control ----------------------------------------------

    std::cout << "\n-- 4. mutation control: does the retired check still fire? --\n";

    const std::string mutated = revert_comment(reference);
    const fs::path tmp = "/tmp/p1230_reverted_header.h";
    {
        std::ofstream out(tmp, std::ios::binary);
        out << mutated;
    }
    std::string round_trip;
    const bool rt_ok = read_whole(tmp, round_trip);
    expect(rt_ok, "the reverted header was written to /tmp and read back");
    expect(round_trip == mutated, "the /tmp round trip is byte-exact");

    const std::size_t mut_violations = audit("REVERTED header (control)", round_trip);
    expect(mut_violations == 2u, "the reverted header trips BOTH retired checks");

    std::error_code ec;
    fs::remove(tmp, ec);
    expect(!fs::exists(tmp), "the /tmp control file was cleaned up");

    // ---- verdict -----------------------------------------------------------

    std::cout << std::format("\npass={} fail={}\n", g_pass, g_fail);
    return g_fail == 0 ? 0 : 1;
}
