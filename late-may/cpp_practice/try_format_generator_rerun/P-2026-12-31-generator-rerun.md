# P-2026-12-31 — PRICING THE UNPRICED ITEM: DOES THE GENERATOR STILL PASS THE AUDIT?

**Directory:** `late-may/cpp_practice/try_format_generator_rerun/`
**Standard:** C++23 (`-std=c++23`, Apple clang 21.0.0)
**Flags:** `-Wall -Wextra -Wpedantic -Werror -Wshadow -Wconversion -Wsign-conversion` — zero warnings
**Carried forward:** `try_format_virama_blocks/P-2026-12-14-unicode-extend-sets.h` (UCD 16.0.0 sets),
the five copies of `P-2026-12-14-generate-sets.py`, and Dec 30's two retired fragments.

## Topic

Dec 30's lesson (commit `378f97c`, "retiring the two armed tripwires") ended with an
open item that nothing in the arc had ever exercised:

> "New: the retirement is asserted against the file contents, not against the
> generator's behaviour. The generator is checked for the *string* it emits;
> nothing here runs the generator. Whether `python3 P-2026-12-14-generate-sets.py`
> still produces a header that passes today's audit end-to-end is unpriced."

That is the gap: the audit had been reading the six committed header copies and
the five committed generator copies as *text*, and re-deriving the guarded
sentence's numbers from the committed tables. Every claim was therefore
self-referential — a header that agreed with itself. Nobody had run the
generator and checked that what it produces *today* still satisfies the retired
checks.

The C++ idea worth the day: **a sandbox is how you price a claim about a
side-effecting program without letting the side effect land.** The generator
resolves its output directory from its own source location
(`OUT_DIR = os.path.dirname(os.path.abspath(__file__))`), so it always writes
next to itself. Running the repo's copy would have rewritten a committed header
in place. Copying the generator into `/tmp` and running *that* copy moves
`OUT_DIR` with it: same program, same network fetch, same assertions, zero
writes into the working tree. The lesson then treats the sandbox as the input to
the same `audit()` Dec 30 wrote.

## What the program does

`P-2026-12-31-generator-rerun.cpp`, in six sections:

**0. Preconditions.** All six header copies and all five generator copies are
readable, and all five generators are byte-identical — so running any one of
them is running all of them.

**1. Run the real generator in a `/tmp` sandbox.**

```cpp
const fs::path sandbox_gen    = sandbox / kGeneratorName;
const fs::path sandbox_header = sandbox / kHeaderName;
const fs::path sandbox_log    = sandbox / "generator.log";

expect(write_file(sandbox_gen, *first_gen), "generator copied into the sandbox");

const std::string cmd = std::format("python3 '{}' > '{}' 2>&1", sandbox_gen.string(),
                                    sandbox_log.string());
const int rc = std::system(cmd.c_str());
```

The generator fetches `GraphemeBreakProperty.txt` and `DerivedCoreProperties.txt`
from unicode.org 16.0.0, runs its own four assertions against libc++ 21's
counts, and writes its header into the sandbox. The log is read back and checked
for the generator's own "all four checks against libc++ 21's own tables: OK".

**2. Dec 30's retired-tripwire audit, unchanged, on the fresh header.**

```cpp
constexpr std::string_view kOldFragment     = "is exactly one code point";
constexpr std::string_view kGuardedFragment = "Excluding InCB=Linker";
```

`audit_text()` is Dec 30's `audit()` with the file-walking removed: old sentence
must be absent, guarded sentence must be present, one violation each.

**3. Re-derive the guarded sentence from the *fresh* tables.** The four
`CodePointRange` arrays are parsed out of the freshly written header with
`std::from_chars` and expanded into sorted code point vectors, then
`std::set_difference` / `std::set_symmetric_difference` reproduce every number
the guarded sentence asserts. This is the step that makes the check
non-self-referential: the numbers come from a file that did not exist before the
program ran.

**4. Is regeneration idempotent?** The fresh header is compared byte-for-byte
against all six carried copies.

**5. Mutation control.** The fresh header is reverted in memory (guarded
sentence blanked, unfiltered sentence appended), written to `/tmp`, read back,
and audited. The same `audit_text()` that returns 0 violations on the real
header must return 2 on the control — otherwise "the sentence is gone" would be
a check that passes because it can never fail.

**6. Cleanup.** The whole sandbox — generator, header, log, control — is removed.

## Observed output

```
practice root: /Users/oppie1.kanopi/KanopiLearningCPPLessons/late-may/cpp_practice

-- 0. preconditions --
  ok   header present in try_format_conjunct_zwnj
  ok   header present in try_format_rule_repaired
  ok   header present in try_format_the_1674
  ok   header present in try_format_the_363
  ok   header present in try_format_the_49
  ok   header present in try_format_virama_blocks
  ok   generator present in try_format_conjunct_zwnj
  ok   generator present in try_format_rule_repaired
  ok   generator present in try_format_the_1674
  ok   generator present in try_format_the_363
  ok   generator present in try_format_the_49
  ok   all five generator copies are byte-identical (any one may be run)

-- 1. running the real generator in a /tmp sandbox --
  ok   sandbox directory created under /tmp
  ok   generator copied into the sandbox
  ok   generator exited 0 (std::system rc=0)
  ok   generator log was captured
  ok   generator's own four libc++ 21 count checks passed
  ok   generator reported writing a header
  ok   the sandbox header was produced
  fresh header: 21212 bytes

-- 2. Dec 30's retired-tripwire audit, applied to the fresh header --
  fresh sandbox header                         old: absent  guarded: PRESENT
  ok   the fresh header does NOT carry the unfiltered sentence
  ok   the fresh header DOES carry the guarded sentence
  ok   audit violations on the fresh header: 0
  generator source (re-checked)                old: absent  guarded: PRESENT
  ok   the generator source still passes the same audit

-- 3. re-deriving the guarded sentence from the fresh tables --
  ok   fresh GCB=Extend is 2198 (got 2198)
  ok   fresh InCB=Extend is 2192 (got 2192)
  ok   fresh InCB=Linker is 6 (got 6)
  fresh InCB=Consonant is 240 (generator does not assert this one)
  ok   the symmetric difference is 8 (got 8)
  ok   GCB=Extend \ InCB=Extend is 7 (got 7)
  ok   InCB=Extend \ GCB=Extend is 1 (got 1)
  ok   the 7 are U+094D U+09CD U+0ACD U+0B4D U+0C4D U+0D4D U+200C
  ok   the 1 is U+200D ZERO WIDTH JOINER
  ok   excluding InCB=Linker, the difference is exactly U+200C
  ok   U+200C is GCB=Extend, not InCB=Extend, not InCB=Linker
  ok   all 6 InCB=Linker code points are GCB=Extend and not InCB=Extend
  symdiff 8   G-only 7   I-only 1   filtered 1
  G-only: U+094D U+09CD U+0ACD U+0B4D U+0C4D U+0D4D U+200C
  linkers: U+094D U+09CD U+0ACD U+0B4D U+0C4D U+0D4D

-- 4. fresh header vs the six carried copies --
  try_format_conjunct_zwnj     byte-identical
  try_format_rule_repaired     byte-identical
  try_format_the_1674          byte-identical
  try_format_the_363           byte-identical
  try_format_the_49            byte-identical
  try_format_virama_blocks     byte-identical
  ok   the fresh header is byte-identical to all 6 carried copies (got 6)

-- 5. mutation control: does the retired check still fire? --
  ok   the reverted header was written to /tmp
  ok   the reverted header was read back
  ok   the /tmp round trip is byte-exact
  REVERTED header (control)                    old: PRESENT guarded: ABSENT
  ok   control trips retired check 1 (old sentence back)
  ok   control trips retired check 2 (guarded sentence gone)
  ok   the same audit() returns 2 violations on the control

-- 6. cleanup --
  ok   the /tmp sandbox (header, generator, log, control) was removed

pass=42 fail=0
```

## What this settles

1. **The unpriced item is priced: the generator's live output passes the retired
   audit.** Not the committed text — a header fetched and written during this
   run. Both retired checks hold on it, and every number the guarded sentence
   asserts re-derives from its tables.
2. **Regeneration is idempotent today.** The fresh 21,212-byte header is
   byte-identical to all six carried copies. Dec 30's reason (1) for "do NOT
   regenerate" — six byte-identical copies that a fix must move together — is
   not a reason against regenerating; it is a property regeneration preserves.
   The remaining cost is only the network fetch and the risk that the pinned
   UCD 16.0.0 files change upstream.
3. **The generator makes no writes into the repository when sandboxed.** After
   the run, `git status` over all six header directories shows no modification
   to any tracked file — only the pre-existing untracked `__pycache__/`
   directories.
4. **New datum: `kIncbConsonant` is 240 code points.** The generator emits the
   table but asserts nothing about its size, unlike the other three. That is the
   only carried table in the arc that names consonants at all.

## Verification

- Strict build: `clang++ -std=c++23 -O1 -g -Wall -Wextra -Wpedantic -Werror -Wshadow -Wconversion -Wsign-conversion` — exit 0, zero warnings.
- Run: exit 0, **pass=42 fail=0**.
- ASan+UBSan build of the same source (`-fsanitize=address,undefined`): compiled clean, exit 0, **0** sanitizer diagnostic lines, and its captured output is byte-identical to the strict build's (`diff -q` → identical).
- The generator itself was executed for real (Python 3.9.6) and its own four
  libc++ 21 count assertions passed; its exit status and log were checked from
  C++.
- All artifacts went to `/tmp` only (`/tmp/p1231_strict`, `/tmp/p1231_asan`,
  `/tmp/p1231_strict.out`, `/tmp/p1231_asan.out`, and the self-removed sandbox
  `/tmp/p1231_gen_sandbox/`); nothing compiled was staged.
- The editor's language server again reports `No member named 'format' in
  namespace 'std'` on this file; that server is not configured for C++23. The
  `-std=c++23` clang++ build with `-Werror` is the build that counts and it is
  clean.

## Where we go next

1. **Dec 30's item (1) is now answerable, and the answer changed its shape.**
   Regeneration reproduces all six copies byte-for-byte, so "do NOT regenerate"
   no longer rests on drift. What is left is structural: six copies of one
   generated header exist because no build system carries it, and every fix has
   to move all six. Whether a single shared header path (or a check that fails
   when the copies diverge) is worth having is the real open question.
2. **New: `kIncbConsonant` (240 code points) is unasserted.** The generator
   pins `GCB=Extend`, `InCB=Extend`, `InCB=Linker` and `D` against libc++ 21 and
   says nothing about the consonant table. A fifth assertion would make the
   header as trustworthy for consonants as for the other three — but only if
   libc++ 21's own consonant count can be measured the way the other four were.
3. **New: Dec 29's item (2) may now be reachable.** It said the Kannada hole
   (36 of the 37 arc consonant code points no carried table names) "needs the
   UCD property file and cannot be settled from the headers". Today's fresh
   `kIncbConsonant` is a table that *does* name consonants, so the question
   becomes checkable against the arc's 37 — worth pricing whether it closes the
   hole or only moves it.
4. **Still open from Dec 29:** item (3) — `U+0D3E` being a consonant to the arc
   and an Extend to both carried Extend tables; item (4) — whether the arc's
   linker table containing all 6 carried `InCB=Linker` code points is derivation
   or coincidence (today's output re-confirms the containment, not the reason).
5. **Still open from Dec 26:** item (3) — `U+20D0..U+20F0` under-claims its block
   by 15 code points, and every "unnamed" count in this arc means "no carried
   table names it", not "unassigned"; item (4) — whether a per-block rule is
   worth having; item (5) — Kannada `U+0CCD` as a tail code point of
   intersection row `U+0CCA..U+0CCD`; and Dec 24's item (4) — real Kannada prose.
