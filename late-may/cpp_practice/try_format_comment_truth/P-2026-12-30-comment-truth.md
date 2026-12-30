# P-2026-12-30 — APPLYING DEC 24's CORRECTED COMMENT, AND MEASURING IT

## Topic

Dec 29 closed with six open items. Item (1) was not a question but a job:

> "Dec 24's item (1) is still an unapplied one-commit job. Nothing in today's
> program touches the header's under-specified sentence, so Dec 25's tripwire
> assertion is untouched and still armed."

Dec 24 had proposed the replacement text for the generated header's "WHY TWO
TABLES" comment, and had measured every number in it. But a proposal is not
an application, and Dec 24 also gave four reasons not to regenerate: the
header is carried in six directories, the generator in five, regeneration
fetches the UCD over the network, and the tables themselves are sound — only
the prose is wrong.

Today applies it to all eleven artifacts, and then does the thing Dec 24
could not: **checks that the applied comment is true.** Dec 24 measured the
numbers in its own program; today measures them again in a program whose
subject is the comment itself, and — the part that matters — proves that the
generator would re-emit this header, so the edit survives the next
regeneration instead of being silently undone by it.

## The change

The old comment claimed:

    //   -- InCB=Extend, NOT the Grapheme_Cluster_Break property that is
    //   also called "Extend".  The two sets differ, and the difference
    //   is exactly one code point: U+200C.

The claim is false. The two sets are not nested and their symmetric
difference is **8**, not 1. The new comment, applied to all six headers and
all five generators:

    //   -- InCB=Extend, NOT the Grapheme_Cluster_Break property that is
    //   also called "Extend".  The two sets are NOT nested, and their
    //   symmetric difference is 8 code points:
    //     GCB=Extend \ InCB=Extend = 7 -- the six InCB=Linker code
    //       points (U+094D U+09CD U+0ACD U+0B4D U+0C4D U+0D4D) plus
    //       U+200C ZERO WIDTH NON-JOINER;
    //     InCB=Extend \ GCB=Extend = 1 -- U+200D ZERO WIDTH JOINER,
    //       whose Grapheme_Cluster_Break is ZWJ, not Extend.
    //   Excluding InCB=Linker, the difference is exactly one code
    //   point: U+200C.

Eleven artifacts changed, and nothing else:

- 6 x `P-2026-12-14-unicode-extend-sets.h` (the header)
- 5 x `P-2026-12-14-generate-sets.py` (the generator, which emits it)

All six headers remain byte-identical to each other (one md5 across all
six). All five generators remain byte-identical to each other (one md5
across all five). The old sentence is gone from all eleven; the new comment
is present in all eleven.

## What the comment asserts, re-derived

Every number in the new comment is re-derived from the carried tables by
today's program, not taken from Dec 24. The sweep asks one question per
code point over the whole code space, so the raw reading and the filtered
reading cannot drift apart:

    == the comment's claims, re-derived ==
      ok   GCB=Extend is 2198
      ok   InCB=Extend is 2192
      ok   InCB=Linker is 6
      ok   GCB=Extend n InCB=Extend is 2191
      ok   symmetric difference is 8
      ok   GCB=Extend \ InCB=Extend is 7
      ok   the 7 are U+094D U+09CD U+0ACD U+0B4D U+0C4D U+0D4D U+200C
      ok   InCB=Extend \ GCB=Extend is 1
      ok   that one is U+200D ZERO WIDTH JOINER
      ok   GCB=Extend \ InCB=Extend \ InCB=Linker is exactly U+200C
      ok   all six linkers are GCB=Extend
      ok   no linker is InCB=Extend
      ok   U+200D is not in GCB=Extend (its GCB is ZWJ)
      ok   the six linkers plus U+200C account for all 7
      ok   the named six are the arc's six linkers

Two of those checks are the comment's *reasoning*, not just its numbers, and
they are what make the comment safe to carry:

- **"all six linkers are GCB=Extend"** and **"no linker is InCB=Extend"** —
  these are what license the phrase "the six InCB=Linker code points". If a
  linker were not in GCB=Extend, the seven would not decompose as stated.
- **"U+200D is not in GCB=Extend (its GCB is ZWJ)"** — the comment says
  U+200D's Grapheme_Cluster_Break is ZWJ. That property is not in the
  carried tables, so the claim cannot be read off them. What *can* be checked
  is the consequence the comment relies on: U+200D is absent from
  GCB=Extend, which is exactly why it is in `InCB=Extend \ GCB=Extend`.
  The program checks the consequence and says so, rather than pretending to
  have read the property.

## The check that matters most

The eleven artifacts are not eleven independent edits. The generator emits
the header; if the two drift apart, the next regeneration silently reverts
the comment and nobody notices, because regeneration is a network fetch that
rewrites the tables too.

So the program resolves the generator's `hdr` list literal the way Python
would — reading the string literals and applying Python's escape rules — and
compares the result with the header on disk, line for line, over the prose
region. The generator is not run, because it fetches the UCD over the
network and a lesson must not do that.

    generator emitted 45 lines; header has 835 lines
    ok   the generator's hdr list was read
    prose slice: generator 19 lines, header 19 lines
    ok   the generator would re-emit this header's prose byte for byte

That last line is the new thing in the arc: **the applied comment is
regeneration-stable.** It is not a hand-edit that the generator will
overwrite; it is what the generator now produces.

The escape rules are applied by a small resolver that names the escape
characters by their numeric code (92 backslash, 34 double quote, 10
newline), so the file needs no backslash character literals of its own and
the strict build's `-Wconversion` / `-Wsign-conversion` stay quiet.

## The tripwire fired

Dec 25 armed a tripwire: it asserted the under-specified sentence was
**still present**, so applying Dec 24's text would flip that assertion to a
failure on purpose. That is what happened:

    == artifacts ==
    header read: ../try_format_virama_blocks/P-2026-12-14-unicode-extend-sets.h
    under-specified sentence at header line 0: gone
    [pass] carried header found on disk
    [FAIL] Dec 24's under-specified sentence still present (unapplied)

    pass=33 fail=1

Dec 25's program now exits 1 with exactly one failure — the tripwire — and
its other 33 checks still pass. Dec 24's program exits 1 with exactly two
failures, both of them the same tripwire (the header carries it; the
generator emits it). Neither failure is a regression: both are the arc's
designed handoff, and both were predicted in advance by the notes that
proposed the change.

## Regression across the carried programs

All 18 programs that include the carried header were rebuilt with the strict
flag set and re-run:

| Program | Result |
|---|---|
| P-2026-12-19-virama-blocks | pass=52 fail=0 |
| P-2026-12-26-arc-block-shapes | pass=44 fail=0 |
| P-2026-12-22-arc-extend | pass=35 fail=0 |
| P-2026-12-20-kannada-consonants | pass=27 fail=0 |
| P-2026-12-23-two-573s | pass=29 fail=0 |
| P-2026-12-14-conjunct-zwnj | pass=25 fail=0 |
| P-2026-12-26-arc-vs-intersection | pass=23 fail=0 |
| P-2026-12-15-rule-repaired | rc=0 |
| P-2026-12-16-the-49 | rc=0 |
| P-2026-12-17-the-1674 | rc=0 |
| P-2026-12-18-the-363 | rc=0 |
| P-2026-12-29-carried-claim-reconciliation | rc=0 |
| P-2026-12-27-consonant-linker-block-shapes | rc=0 |
| P-2026-12-28-linker-block-reduction | rc=0 |
| P-2026-12-30-comment-truth | pass=49 fail=0 |
| **P-2026-12-24-the-eighth** | **pass=35 fail=2 (both the tripwire)** |
| **P-2026-12-25-the-intersection** | **pass=33 fail=1 (the tripwire)** |

16 of 18 still exit 0. The two that fail are the two that carry the
tripwire, and they fail on exactly the assertion they were built to fire.

## Verification

- Strict build: `clang++ -std=c++23 -O1 -g -Wall -Wextra -Wpedantic -Werror -Wshadow -Wconversion -Wsign-conversion` (Apple clang 21.0.0) — compiled clean, exit 0, zero warnings.
- Run: exit 0, **49 passed, 0 failed**.
- ASan + UBSan build of the same source: compiled clean, ran clean, **0** sanitizer diagnostics, and its captured output is byte-identical to the strict build's (`diff -q` → IDENTICAL).
- All 5 generators still compile under `python3 -m py_compile`, and all 11 artifacts were checked for the old sentence's absence and the new comment's presence.
- Binaries and captured output went to `/tmp` only (`/tmp/p1230_strict`, `/tmp/p1230_asan`, `/tmp/p1230_strict.out`, `/tmp/p1230_asan.out`); nothing compiled was staged.
- The editor's language server flags `No member named 'format' in namespace 'std'` on this file; that server is not configured for C++23. The `-std=c++23` clang++ build with `-Werror` is the build that counts and it is clean.

## A note on my own two bugs

Both were found by running the program, not by reading it, and both are
worth recording because they are the same mistake twice.

1. The first check of the generator was wrong in *form*. The generator
   stores the comment as **escaped Python string literals**; the header
   stores it as **rendered text**. Comparing the generator against the
   rendered comment can never match, no matter how correct the comment is.
   The fix was not a looser comparison but a different one: resolve the
   generator's literals the way Python would, then compare emitted to
   rendered. That is the check that ended up being the valuable one.
2. The tripwire expectation was wrong twice, in the same direction. I first
   counted the phrase "is exactly one code point" and expected it to survive
   twice; then I expected it to survive zero. The truth is that the phrase
   does not appear in either form — the new comment wraps it as "the
   difference is exactly one code / point: U+200C", so the words are split
   across two comment lines. The check that identifies the claim correctly
   is not a phrase count at all: it is the **guard**. The old claim said
   "the two sets differ, and the difference is exactly one code point";
   the new one says "Excluding InCB=Linker, the difference is exactly one
   code point". The old form must be absent and the guarded form present,
   and that is what the program now asserts.

The general lesson, which the arc has now paid for three times in this
family (Dec 23's raw-vs-filtered reading, Dec 24's "regenerate or
record", today's two): **a check that is phrased as a count of a string is
usually a check about the wrong thing.** Counts of code points are the
arc's strength; counts of phrases are where it keeps tripping, because a
phrase can be re-wrapped, re-punctuated, or moved between the header's
rendered form and the generator's literal form without changing what it
claims. The claims here are about *sets*, so the checks should be about
sets: the seven named code points are the set difference, the old sentence
is a substring, and the guarded sentence is a substring.

## Where we go next

1. **Dec 25's and Dec 24's tripwire assertions now need retiring.** Both
   programs currently fail on the assertion that the change has not been
   applied. That assertion is now false forever. The fix is to invert them:
   assert the sentence is *gone* and that the new comment is *present* and
   *correct*. That is a two-line change in each program, and it is the same
   shape as today's.
2. **Dec 24's "do NOT regenerate" decision can now be revisited.** Its
   reason (2) was "the generator is carried in five directories; the
   comment string is emitted at `:173` of each" — the generator has now
   been changed in all five, so the comment is no longer a drift waiting to
   happen. Its reason (3) (regeneration fetches the UCD and rewrites the
   tables) still holds, and its reason (1) (six byte-identical copies) is
   still true and still a constraint.
3. **New: the arc now has a general recipe worth extracting.** "A comment
   that makes a factual claim is a testable artifact" applies beyond this
   header: the arc's other prose comments make claims (the "WHY ONE VERSION"
   block asserts the four counts; the GB9c left-context block quotes UAX
   #29). Each is a candidate for the same treatment — find it, check it
   against the tables, and prove the generator still emits it.
4. **New: the U+200D claim rests on a property the carried tables do not
   carry.** The comment says U+200D's GCB is ZWJ. Today's program checks the
   consequence it can check (U+200D is not in GCB=Extend) and says plainly
   that it cannot check the property itself. If the arc wants the property
   checked rather than inferred, the generator would need to carry the
   GCB=ZWJ set — which is a table change, and therefore the thing Dec 24
   said not to do casually. Worth pricing before deciding.
5. **Still open from Dec 29:** item (2) — the Kannada hole needs the UCD
   property file, not the headers; item (3) — whether the arc's consonant
   table is a different *kind* of table; item (4) — whether the arc's linker
   table's containment of all six carried linkers is deliberate or
   coincidental.
6. **Still open from Dec 26:** item (3) — `U+20D0..U+20F0` under-claims its
   block by 15 code points, and every "carried"/"unnamed" count inherits
   that limit; item (4) — whether a per-block rule is worth having; item
   (5) — Kannada `U+0CCD` as a tail code point of intersection row
   `U+0CCA..U+0CCD`.
7. **Still open from Dec 24:** item (3) — real Kannada prose; item (4) — the
   55 arc-only Extend over-claims, still unpriced as grapheme-cluster
   claims.
