# CMakeLists.txt -- today's P-2026-12-01 lesson:
#
#   try_format_hangul_rule_shape -- can a rule that PREVENTS a break be
#   the same as one that CAUSES one?
#
#   Closes Nov 30's "Where we go next" item (30), which asked:
#
#   "The ORDER defect is a real defect in the arc's rule, and it is
#    fixable.  libc++'s Hangul rules can only *prevent* a break; the
#    arc's can *cause* one.  Worth: changing the arc's Hangul branch
#    into the standard's shape -- 'do not break if these classes join',
#    not 'break if they do not' -- and measuring whether the 28
#    Prepend disagreements close **and** whether that change costs
#    anything anywhere else.  This is the first defect in the arc that
#    no table can fix."
#
#   CLOSED -- the 28 close, and the change costs NOTHING.
#
#   THE CHANGE IS ONE BIT AND TWO PLACES IN THE RULE:
#
#     1. the Hangul branch (GB6/GB7/GB8) must SAY NOTHING when the
#        Hangul classes do not join -- it must fall through to the next
#        rule (GB9b) instead of breaking the cluster.  A rule that can
#        CAUSE a break the standard's rules never cause is not the
#        standard's rule.
#
#     2. GB9b, when the Prepend's rule consumes the code point that
#        follows it, must keep that code point's Hangul class as the
#        LEFT CONTEXT for the next boundary -- not "none".
#
#   Both live behind ONE bit, `gb::hangul_prevent`, which is ON in
#   `gb::all` -- the live rule.  With the bit OFF the model reproduces
#   Nov 30's rule EXACTLY, so the change is MEASURED against the same
#   oracle rather than argued about.
#
#   The bit is the 33rd, so the rules mask widens from `unsigned` to
#   `std::uint64_t`.  No rule, no table and no answer changed because
#   of that.
#
# Where this fits in the arc
# --------------------------
#   - Nov 22           the WIDTH TABLE.
#   - Nov 23           the PROPERTY TABLES.
#   - Nov 24           the EXTEND TABLE.
#   - Nov 25           the TAGS BLOCK.
#   - Nov 27           the VALUE OF A RESTRICTED TABLE.
#   - Nov 28           the COST OF THE 6, in COLUMNS.
#   - Nov 29           the RECONCILIATION of the arc's two virama tables.
#   - Nov 30           THE BEHAVIOUR ORACLE -- libc++ 21's own width
#                      behaviour, measured through std::format's padding.
#   - TODAY            THE ORDER DEFECT, FIXED -- the Hangul branch in
#                      the standard's shape.
#
# What today measures (see the .md for the detail):
#
#   - THE SHAPE: the same cell under both rules, in CLUSTERS -- the
#     arc's Hangul branch breaks a cluster libc++ 21 keeps.
#   - THE 28 PREPENDS: do the disagreements close?  Every one, in the
#     cell Nov 30 found them in.
#   - THE COST: over every scalar value in the plane and six contexts,
#     the two rules differ on 56 cells -- every one of them contains a
#     Prepend, and libc++ 21 agrees with the NEW answer on every one.
#   - THE VERDICT: measured, not argued.
#
# Build it
# --------
#   cmake -S . -B build -DENABLE_STRICT_WARNINGS=ON
#   cmake --build build
#   ./build/P-2026-12-01-hangul-rule-shape
#
#   # ASan/UBSan build (one-shot):
#   cmake -S . -B build-asan -DENABLE_STRICT_WARNINGS=ON -DENABLE_ASAN=ON
#   cmake --build build-asan
#   ./build-asan/P-2026-12-01-hangul-rule-shape

cmake_minimum_required(VERSION 3.20)
project(P-2026-12-01-hangul-rule-shape
        LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Apple Clang 21 / libc++ 21 requires -fexperimental-library for
# std::println and std::expected.  It is a libc++-only flag, so it is
# added for Clang only: the lesson is BUILT AND MEASURED under
# libstdc++ 15 too, and a flag g++ does not know would stop that.
if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    add_compile_options(-fexperimental-library)
    add_link_options(-fexperimental-library)
endif()

# Optional strict-warning mode toggle.
option(ENABLE_STRICT_WARNINGS
       "Enable -Wall -Wextra -Wpedantic -Werror -Wshadow -Wconversion -Wsign-conversion"
       OFF)
if(ENABLE_STRICT_WARNINGS)
    add_compile_options(
        -Wall -Wextra -Wpedantic -Werror
        -Wshadow -Wconversion -Wsign-conversion)
endif()

# Optional ASan/UBSan mode toggle.
option(ENABLE_ASAN
       "Enable -fsanitize=address -fsanitize=undefined -fno-omit-frame-pointer"
       OFF)
if(ENABLE_ASAN)
    add_compile_options(
        -fsanitize=address -fsanitize=undefined
        -fno-omit-frame-pointer)
    add_link_options(-fsanitize=address -fsanitize=undefined)
endif()

add_executable(P-2026-12-01-hangul-rule-shape
               P-2026-12-01-hangul-rule-shape.cpp)
