// P-2026-12-31 -- PRICING THE UNPRICED ITEM: does the generator still
// produce a header that passes Dec 30's retired-tripwire audit?
//
// Dec 30's notes (try_format_tripwire_retire) left this open:
//
//   "New: the retirement is asserted against the file contents, not against
//    the generator's behaviour. The generator is checked for the *string* it
//    emits; nothing here runs the generator. Whether
//    `python3 P-2026-12-14-generate-sets.py` still produces a header that
//    passes today's audit end-to-end is unpriced."
//
// This lesson prices it, safely:
//   1. copy ONE of the five (byte-identical) generator copies into a /tmp
//      sandbox and run it THERE, so its OUT_DIR -- dirname(__file__) -- is
//      the sandbox and the repository's six header copies are untouched;
//   2. audit the freshly generated header with the SAME two fragments Dec 30
//      retired (old sentence must be absent, guarded sentence must be present);
//   3. re-derive every number the guarded sentence claims from the fresh
//      tables, parsed out of the fresh header;
//   4. compare the fresh header byte-for-byte against all six carried copies;
//   5. mutation control: revert the fresh header in memory, round-trip it
//      through /tmp, and prove both retired checks still fire.
//
// Standard: C++23.  Flags: -Wall -Wextra -Wpedantic -Werror -Wshadow
//                      -Wconversion -Wsign-conversion

#include <algorithm>
#include <array>
#include <charconv>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <format>
#include <fstream>
#include <iostream>
#include <iterator>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>
#include <vector>

namespace fs = std::filesystem;

// ---------------------------------------------------------------- harness --

namespace {

int g_pass = 0;
int g_fail = 0;

void expect(bool cond, std::string_view what) {
    if (cond) {
        ++g_pass;
        std::cout << "  ok   " << what << '\n';
    } else {
        ++g_fail;
        std::cout << "  FAIL " << what << '\n';
    }
}

void section(std::string_view title) {
    std::cout << "\n-- " << title << " --\n";
}

// ------------------------------------------------------------------ files --

constexpr std::string_view kHeaderName    = "P-2026-12-14-unicode-extend-sets.h";
constexpr std::string_view kGeneratorName = "P-2026-12-14-generate-sets.py";

constexpr std::array<std::string_view, 6> kHeaderDirs = {
    "try_format_conjunct_zwnj", "try_format_rule_repaired", "try_format_the_1674",
    "try_format_the_363",       "try_format_the_49",       "try_format_virama_blocks",
};

constexpr std::array<std::string_view, 5> kGeneratorDirs = {
    "try_format_conjunct_zwnj", "try_format_rule_repaired", "try_format_the_1674",
    "try_format_the_363",       "try_format_the_49",
};

constexpr std::string_view kSandbox = "/tmp/p1231_gen_sandbox";

[[nodiscard]] std::optional<std::string> read_file(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    if (!in) return std::nullopt;
    std::string text{std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
    return text;
}

[[nodiscard]] bool write_file(const fs::path& p, std::string_view text) {
    std::ofstream out(p, std::ios::binary | std::ios::trunc);
    if (!out) return false;
    out.write(text.data(), static_cast<std::streamsize>(text.size()));
    return static_cast<bool>(out);
}

// ------------------------------------------------------------------ audit --

// Dec 30's retired fragments, unchanged.
constexpr std::string_view kOldFragment     = "is exactly one code point";
constexpr std::string_view kGuardedFragment = "Excluding InCB=Linker";

struct Audit {
    bool        old_present     = false;
    bool        guarded_present = false;
    std::size_t violations      = 0;
};

[[nodiscard]] Audit audit_text(std::string_view text) {
    Audit a;
    a.old_present     = text.find(kOldFragment) != std::string_view::npos;
    a.guarded_present = text.find(kGuardedFragment) != std::string_view::npos;
    if (a.old_present) ++a.violations;    // retired check 1: old sentence must be gone
    if (!a.guarded_present) ++a.violations;  // retired check 2: guarded sentence must be there
    return a;
}

void print_audit(std::string_view label, const Audit& a) {
    std::cout << std::format("  {:<44} old: {:<7} guarded: {}\n", label,
                             a.old_present ? "PRESENT" : "absent",
                             a.guarded_present ? "PRESENT" : "ABSENT");
}

// ----------------------------------------------------------------- tables --

[[nodiscard]] std::optional<std::uint32_t> parse_hex(std::string_view s) {
    while (!s.empty() && (s.front() == ' ' || s.front() == '\t')) s.remove_prefix(1);
    while (!s.empty() && (s.back() == ' ' || s.back() == '\t' || s.back() == '\r')) s.remove_suffix(1);
    if (s.size() < 3 || s[0] != '0' || (s[1] != 'x' && s[1] != 'X')) return std::nullopt;
    s.remove_prefix(2);
    std::uint32_t value = 0;
    const char* first = s.data();
    const char* last  = s.data() + s.size();
    const auto  res   = std::from_chars(first, last, value, 16);
    if (res.ec != std::errc{}) return std::nullopt;
    return value;
}

// Parse `inline constexpr CodePointRange <name>[] = { {0x094Du, 0x094Du}, ... };`
// out of a generated header and expand it to a sorted, unique code point list.
[[nodiscard]] std::vector<std::uint32_t> parse_table(std::string_view text, std::string_view name) {
    std::vector<std::uint32_t> cps;
    const std::string marker = "inline constexpr CodePointRange " + std::string(name) + "[] = {";
    const auto start = text.find(marker);
    if (start == std::string_view::npos) return cps;
    const auto body = start + marker.size();
    const auto end  = text.find("\n};", body);
    if (end == std::string_view::npos) return cps;

    std::size_t pos = body;
    while (pos < end) {
        const auto open = text.find('{', pos);
        if (open == std::string_view::npos || open >= end) break;
        const auto close = text.find('}', open);
        if (close == std::string_view::npos || close > end) break;
        const std::string_view inner = text.substr(open + 1, close - open - 1);
        const auto comma = inner.find(',');
        if (comma != std::string_view::npos) {
            const auto lo = parse_hex(inner.substr(0, comma));
            const auto hi = parse_hex(inner.substr(comma + 1));
            if (lo && hi && *lo <= *hi) {
                for (std::uint32_t cp = *lo; cp <= *hi; ++cp) cps.push_back(cp);
                if (*hi == 0xFFFFFFFFu) break;  // unreachable for UCD, keeps the loop total
            }
        }
        pos = close + 1;
    }
    std::sort(cps.begin(), cps.end());
    cps.erase(std::unique(cps.begin(), cps.end()), cps.end());
    return cps;
}

[[nodiscard]] std::vector<std::uint32_t> difference_of(const std::vector<std::uint32_t>& a,
                                                      const std::vector<std::uint32_t>& b) {
    std::vector<std::uint32_t> out;
    std::set_difference(a.begin(), a.end(), b.begin(), b.end(), std::back_inserter(out));
    return out;
}

[[nodiscard]] std::vector<std::uint32_t> symmetric_of(const std::vector<std::uint32_t>& a,
                                                      const std::vector<std::uint32_t>& b) {
    std::vector<std::uint32_t> out;
    std::set_symmetric_difference(a.begin(), a.end(), b.begin(), b.end(), std::back_inserter(out));
    return out;
}

[[nodiscard]] bool contains(const std::vector<std::uint32_t>& v, std::uint32_t cp) {
    return std::binary_search(v.begin(), v.end(), cp);
}

[[nodiscard]] std::string join_cps(const std::vector<std::uint32_t>& v) {
    std::string out;
    for (std::size_t i = 0; i < v.size(); ++i) {
        if (i != 0) out += ' ';
        out += std::format("U+{:04X}", v[i]);
    }
    return out;
}

}  // namespace

// ------------------------------------------------------------------- main --

int main() {
    // The practice root is the parent of this file's directory, exactly as
    // Dec 30 resolved it.
    fs::path root = fs::path(__FILE__).parent_path().parent_path();
    if (!fs::exists(root / "try_format_virama_blocks")) {
        root = fs::current_path().parent_path();
    }
    std::cout << "practice root: " << root.string() << '\n';

    // -- 0. preconditions: six headers, five generators -------------------
    section("0. preconditions");
    for (const auto d : kHeaderDirs) {
        expect(fs::exists(root / d / kHeaderName), std::format("header present in {}", d));
    }
    std::optional<std::string> first_gen;
    bool gens_identical = true;
    for (const auto d : kGeneratorDirs) {
        const auto text = read_file(root / d / kGeneratorName);
        expect(text.has_value(), std::format("generator present in {}", d));
        if (!text) { gens_identical = false; continue; }
        if (!first_gen) first_gen = text;
        else if (*first_gen != *text) gens_identical = false;
    }
    expect(gens_identical, "all five generator copies are byte-identical (any one may be run)");
    if (!first_gen) {
        std::cout << "\nno generator readable; nothing to price\n";
        std::cout << std::format("pass={} fail={}\n", g_pass, g_fail);
        return 1;
    }

    // -- 1. run the generator in a /tmp sandbox ---------------------------
    section("1. running the real generator in a /tmp sandbox");
    const fs::path sandbox = kSandbox;
    std::error_code ec;
    fs::remove_all(sandbox, ec);
    fs::create_directories(sandbox, ec);
    expect(!ec, "sandbox directory created under /tmp");

    const fs::path sandbox_gen    = sandbox / kGeneratorName;
    const fs::path sandbox_header = sandbox / kHeaderName;
    const fs::path sandbox_log    = sandbox / "generator.log";

    expect(write_file(sandbox_gen, *first_gen), "generator copied into the sandbox");

    const std::string cmd = std::format("python3 '{}' > '{}' 2>&1", sandbox_gen.string(),
                                        sandbox_log.string());
    const int rc = std::system(cmd.c_str());
    expect(rc == 0, std::format("generator exited 0 (std::system rc={})", rc));

    const auto log = read_file(sandbox_log);
    expect(log.has_value(), "generator log was captured");
    if (log) {
        expect(log->find("all four checks against libc++ 21's own tables: OK") != std::string::npos,
               "generator's own four libc++ 21 count checks passed");
        expect(log->find("wrote ") != std::string::npos, "generator reported writing a header");
    }

    const auto fresh = read_file(sandbox_header);
    expect(fresh.has_value(), "the sandbox header was produced");
    if (!fresh) {
        std::cout << "\ngenerator produced no header; audit cannot run\n";
        if (log) std::cout << "--- generator log ---\n" << *log << "\n--- end log ---\n";
        std::cout << std::format("pass={} fail={}\n", g_pass, g_fail);
        return 1;
    }
    std::cout << std::format("  fresh header: {} bytes\n", fresh->size());

    // -- 2. Dec 30's retired-tripwire audit on the FRESH header -----------
    section("2. Dec 30's retired-tripwire audit, applied to the fresh header");
    const Audit fresh_audit = audit_text(*fresh);
    print_audit("fresh sandbox header", fresh_audit);
    expect(!fresh_audit.old_present, "the fresh header does NOT carry the unfiltered sentence");
    expect(fresh_audit.guarded_present, "the fresh header DOES carry the guarded sentence");
    expect(fresh_audit.violations == 0, "audit violations on the fresh header: 0");

    const Audit gen_audit = audit_text(*first_gen);
    print_audit("generator source (re-checked)", gen_audit);
    expect(gen_audit.violations == 0, "the generator source still passes the same audit");

    // -- 3. re-derive the guarded sentence from the FRESH tables ----------
    section("3. re-deriving the guarded sentence from the fresh tables");
    const auto gcb  = parse_table(*fresh, "kGcbExtend");
    const auto incb = parse_table(*fresh, "kIncbExtend");
    const auto link = parse_table(*fresh, "kIncbLinker");
    const auto cons = parse_table(*fresh, "kIncbConsonant");

    expect(gcb.size() == 2198, std::format("fresh GCB=Extend is 2198 (got {})", gcb.size()));
    expect(incb.size() == 2192, std::format("fresh InCB=Extend is 2192 (got {})", incb.size()));
    expect(link.size() == 6, std::format("fresh InCB=Linker is 6 (got {})", link.size()));
    std::cout << std::format("  fresh InCB=Consonant is {} (generator does not assert this one)\n",
                             cons.size());

    const auto sym    = symmetric_of(gcb, incb);
    const auto g_only = difference_of(gcb, incb);
    const auto i_only = difference_of(incb, gcb);
    const auto d      = difference_of(difference_of(gcb, incb), link);

    expect(sym.size() == 8, std::format("the symmetric difference is 8 (got {})", sym.size()));
    expect(g_only.size() == 7, std::format("GCB=Extend \\ InCB=Extend is 7 (got {})", g_only.size()));
    expect(i_only.size() == 1, std::format("InCB=Extend \\ GCB=Extend is 1 (got {})", i_only.size()));
    expect(g_only == std::vector<std::uint32_t>{0x094D, 0x09CD, 0x0ACD, 0x0B4D, 0x0C4D, 0x0D4D, 0x200C},
           "the 7 are U+094D U+09CD U+0ACD U+0B4D U+0C4D U+0D4D U+200C");
    expect(i_only == std::vector<std::uint32_t>{0x200D}, "the 1 is U+200D ZERO WIDTH JOINER");
    expect(d == std::vector<std::uint32_t>{0x200C},
           "excluding InCB=Linker, the difference is exactly U+200C");
    expect(contains(gcb, 0x200C) && !contains(incb, 0x200C) && !contains(link, 0x200C),
           "U+200C is GCB=Extend, not InCB=Extend, not InCB=Linker");
    expect(std::all_of(link.begin(), link.end(),
                       [&](std::uint32_t cp) { return contains(gcb, cp) && !contains(incb, cp); }),
           "all 6 InCB=Linker code points are GCB=Extend and not InCB=Extend");
    std::cout << std::format("  symdiff {}   G-only {}   I-only {}   filtered {}\n", sym.size(),
                             g_only.size(), i_only.size(), d.size());
    std::cout << std::format("  G-only: {}\n", join_cps(g_only));
    std::cout << std::format("  linkers: {}\n", join_cps(link));

    // -- 4. is regeneration idempotent? -----------------------------------
    section("4. fresh header vs the six carried copies");
    std::size_t identical = 0;
    for (const auto dir : kHeaderDirs) {
        const auto carried = read_file(root / dir / kHeaderName);
        const bool same = carried && *carried == *fresh;
        if (same) ++identical;
        std::cout << std::format("  {:<28} {}\n", dir, same ? "byte-identical" : "DIFFERS");
    }
    expect(identical == kHeaderDirs.size(),
           std::format("the fresh header is byte-identical to all {} carried copies (got {})",
                       kHeaderDirs.size(), identical));

    // -- 5. mutation control ----------------------------------------------
    section("5. mutation control: does the retired check still fire?");
    std::string reverted = *fresh;
    // Revert: drop every guarded sentence, re-introduce the unfiltered one.
    for (;;) {
        const auto at = reverted.find(kGuardedFragment);
        if (at == std::string::npos) break;
        reverted.replace(at, kGuardedFragment.size(), "XXXXXXXXXXXXXXXXXXX");
    }
    reverted += "\n//   the difference is exactly one code point: U+200C.\n";

    const fs::path control = sandbox / "reverted_control.h";
    expect(write_file(control, reverted), "the reverted header was written to /tmp");
    const auto back = read_file(control);
    expect(back.has_value(), "the reverted header was read back");
    if (back) {
        expect(*back == reverted, "the /tmp round trip is byte-exact");
        const Audit control_audit = audit_text(*back);
        print_audit("REVERTED header (control)", control_audit);
        expect(control_audit.old_present, "control trips retired check 1 (old sentence back)");
        expect(!control_audit.guarded_present, "control trips retired check 2 (guarded sentence gone)");
        expect(control_audit.violations == 2, "the same audit() returns 2 violations on the control");
    }

    // -- 6. cleanup -------------------------------------------------------
    section("6. cleanup");
    std::error_code ec2;
    fs::remove_all(sandbox, ec2);
    expect(!fs::exists(sandbox), "the /tmp sandbox (header, generator, log, control) was removed");

    std::cout << std::format("\npass={} fail={}\n", g_pass, g_fail);
    return g_fail == 0 ? 0 : 1;
}
