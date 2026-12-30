# P-2026-12-30 — RETIRING THE TWO ARMED TRIPWIRES

**Directory:** `late-may/cpp_practice/try_format_tripwire_retire/`
**Standard:** C++23 (`-std=c++23`, Apple clang 21.0.0)
**Flags:** `-Wall -Wextra -Wpedantic -Werror -Wshadow -Wconversion -Wsign-conversion` — zero warnings
**Carried forward:** `try_format_virama_blocks/P-2026-12-14-unicode-extend-sets.h` (UCD 16.0.0 sets)

## Topic

Today's earlier lesson (commit `d97449e`, "applying Dec 24's corrected comment")
changed all eleven artifacts — six copies of the generated header and five copies
of the generator — and its *Where we go next* item (1) said:

> "Dec 25's and Dec 24's tripwire assertions now need retiring. Both programs
> currently fail on the assertion that the change has not been applied. That
> assertion is now false forever. The fix is to invert them: assert the sentence
> is *gone* and that the new comment is *present* and *correct*."

This lesson is that job, plus the check that the retirement is real.

The C++ idea worth the day: **a check whose subject was deliberately removed is
inverted, not deleted.** `expect(x)` and `expect(!x)` are the same cost to write
and the second one keeps a live tripwire on the thing you just fixed — it now
detects a *revert* instead of an *unapplied fix*. Deleting the assertion would
have left the arc with no guard at all on the sentence it spent four days
arguing about.

## What changed

**1. `try_format_the_eighth/P-2026-12-24-the-eighth.cpp`** — two assertions
inverted and two added:

```cpp
expect(!in_header.present, "the header no longer carries the unfiltered sentence");
expect(!in_gen.present,    "the generator no longer emits that sentence");
expect(gen_filter.present, "the generator's own computation IS filtered");
expect(gen_print.present,  "the generator's own stdout names the filter");

const Found guarded_header = find_fragment(header,    "Excluding InCB=Linker");
const Found guarded_gen    = find_fragment(generator, "Excluding InCB=Linker");
expect(guarded_header.present, "the header carries the guarded sentence");
expect(guarded_gen.present,    "the generator emits the guarded sentence");
```

**2. `try_format_the_intersection/P-2026-12-25-the-intersection.cpp`** — the
tripwire inverted and the replacement asserted:

```cpp
expect(!old_sentence.present, "Dec 24's under-specified sentence is gone (applied Dec 30)");
const Found guarded_sentence = find_fragment(header_text, "Excluding InCB=Linker");
expect(guarded_sentence.present, "the guarded sentence replaced it");
```

**3. New: `try_format_tripwire_retire/P-2026-12-30-tripwire-retire.cpp`** — the
retirement audit. It resolves the practice root from `__FILE__`, walks every
sibling directory, and runs one `audit()` over all eleven artifacts:

```cpp
[[nodiscard]] std::size_t audit(std::string_view label, std::string_view text) {
    const Found old_f = find_in_text(text, kOldFragment);
    const Found new_f = find_in_text(text, kGuardedFragment);
    std::size_t violations = 0;
    if (old_f.present) ++violations;   // retired check 1: the old sentence must be gone
    if (!new_f.present) ++violations;  // retired check 2: the guarded sentence must be there
    ...
}
```

Then it re-derives every number the guarded sentence asserts from the carried
tables alone (so the retirement did not trade one unchecked sentence for
another), and finishes with a **mutation control**: it synthesises a reverted
header in memory, writes it to `/tmp`, reads it back, and audits it. The
retired checks must fire on that file. Without the control, "the sentence is
gone" would be a check that passes because it can never fail.

## Observed output

```
-- 1. census (6 header copies, 5 generator copies) --
  try_format_conjunct_zwnj                       old: absent  guarded:present
  try_format_rule_repaired                       old: absent  guarded:present
  try_format_the_1674                            old: absent  guarded:present
  try_format_the_363                             old: absent  guarded:present
  try_format_the_49                              old: absent  guarded:present
  try_format_virama_blocks                       old: absent  guarded:present
  try_format_conjunct_zwnj (generator)           old: absent  guarded:present
  try_format_rule_repaired (generator)           old: absent  guarded:present
  try_format_the_1674 (generator)                old: absent  guarded:present
  try_format_the_363 (generator)                 old: absent  guarded:present
  try_format_the_49 (generator)                  old: absent  guarded:present
  ok   every artifact was readable
  ok   six header copies
  ok   five generator copies
  ok   all eleven: unfiltered sentence gone AND guarded sentence present

-- 2. the six header copies --
  byte-identical to the first copy: 6 of 6
  ok   all six header copies are byte-identical (a fix must move all six)

-- 3. re-deriving the guarded sentence from the carried tables --
  ok   GCB=Extend is 2198
  ok   InCB=Extend is 2192
  ok   InCB=Linker is 6
  ok   GCB=Extend n InCB=Extend is 2191
  ok   the symmetric difference is 8
  ok   GCB=Extend \ InCB=Extend is 7
  ok   InCB=Extend \ GCB=Extend is 1
  ok   the 7 are U+094D U+09CD U+0ACD U+0B4D U+0C4D U+0D4D U+200C
  ok   the 1 is U+200D ZERO WIDTH JOINER
  ok   excluding InCB=Linker, the difference is exactly U+200C
  ok   U+200C is GCB=Extend, not InCB=Extend, not InCB=Linker
  symmetric difference 8   G-only 7   I-only 1   filtered 1

-- 4. mutation control: does the retired check still fire? --
  ok   the reverted header was written to /tmp and read back
  ok   the /tmp round trip is byte-exact
  REVERTED header (control)                      old:PRESENT  guarded: ABSENT
  ok   the reverted header trips BOTH retired checks
  ok   the /tmp control file was cleaned up

pass=20 fail=0
```

The mutation control is the line that matters: the same `audit()` that returns
0 violations on all eleven real artifacts returns **2** on the reverted copy.
The retired tripwires are live, not vacuous.

## Verification

- Strict build of the new source: `clang++ -std=c++23 -O1 -g -Wall -Wextra -Wpedantic -Werror -Wshadow -Wconversion -Wsign-conversion` — compiled clean, exit 0, zero warnings.
- Run: exit 0, **20 passed, 0 failed**.
- ASan+UBSan build of the same source (`-fsanitize=address,undefined`): compiled clean, ran clean, **0** sanitizer diagnostics, and its captured output is byte-identical to the strict build's (`diff -q` → IDENTICAL).
- Both inverted programs were rebuilt and re-run under the same strict flags:
  - Dec 24 (`try_format_the_eighth`) — exit 0, **pass=39 fail=0** (was failing on the now-false tripwire before this commit).
  - Dec 25 (`try_format_the_intersection`) — exit 0, **pass=35 fail=0**.
- Binaries and captured output went to `/tmp` only (`/tmp/p1230_strict`, `/tmp/p1230_asan`, `/tmp/p1230_strict.out`, `/tmp/p1230_asan.out`, `/tmp/p1224_strict`, `/tmp/p1225_strict`, and the control file `/tmp/p1230_reverted_header.h`, which the program removes itself); nothing compiled was staged.
- The editor's language server reports `No member named 'format' in namespace 'std'` on this file; that server is not configured for C++23. The `-std=c++23` clang++ build with `-Werror` is the build that counts and it is clean.

## Where we go next

1. **Dec 30's item (2) is now the only open item from that lesson:** whether the
   "do NOT regenerate" decision should be revisited now that all five generators
   carry the new comment. Its reasons (1) (six byte-identical copies) and (3)
   (regeneration fetches the UCD and rewrites the tables) both still hold, and
   today's census re-confirms (1) — 6 of 6 byte-identical.
2. **New: the retirement is asserted against the file contents, not against the
   generator's behaviour.** The generator is checked for the *string* it emits;
   nothing here runs the generator. Whether `python3 P-2026-12-14-generate-sets.py`
   still produces a header that passes today's audit end-to-end is unpriced.
3. **New: Dec 29's item (1) is now stale in a second way.** It said "Dec 25's
   tripwire assertion is untouched and still armed"; that sentence is true again
   only in the inverted sense. Any later lesson that quotes Dec 29's item (1) as
   an open job should read today's commit first.
4. **Still open from Dec 29:** item (2) — the Kannada hole (36 of the 37 arc
   consonant code points no carried table names), which needs the UCD property
   file and cannot be settled from the headers; item (3) — `U+0D3E` being a
   consonant to the arc and an Extend to both carried Extend tables; item (4) —
   whether the arc's linker table containing all 6 carried `InCB=Linker` code
   points is derivation or coincidence.
5. **Still open from Dec 26:** item (3) — `U+20D0..U+20F0` under-claims its block
   by 15 code points, and every "unnamed" count in this arc means "no carried
   table names it", not "unassigned"; item (4) — whether a per-block rule is
   worth having; item (5) — Kannada `U+0CCD` as a tail code point of intersection
   row `U+0CCA..U+0CCD`; and Dec 24's item (4) — real Kannada prose.
