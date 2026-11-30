# CMakeLists.txt -- today's P-2026-11-30 lesson:
#
#   try_format_behaviour_oracle -- is the arc's rule still ITS OWN?
#
#   Closes Nov 29's "Where we go next" item (28), which asked:
#
#   "The arc's ONE rule is now a clone of libc++ 21's tables.  Today's
#    lesson adds a second reason to ask this, and it is sharper than
#    Nov 28's: in the arc's own live rule, the Extend table is NEVER
#    CONSULTED about any of the 15 viramas, because the linker branch
#    consumes them first.  So the arc's rule asks FEWER QUESTIONS than
#    its tables suggest, and a table can be wrong about code points the
#    rule never asks about.  Worth: asking what is left of the arc's
#    rule that is *its own* -- and whether a lesson that has replaced
#    its own tables with the oracle's has stopped measuring anything
#    at all."
#
#   Today's lesson answers it with a NEW ORACLE -- libc++ 21's ACTUAL
#   BEHAVIOUR, not its tables:
#
#     libc++ 21 MEASURES a string's width when it formats it, and the
#     padding it adds is visible: format("{:>N}", s) pads to N COLUMNS,
#     so the padding tells you the width libc++ 21 BELIEVES the string
#     has.  That is an oracle the arc has never had: every prior
#     measurement compared the arc's rule against libc++'s TABLES.
#
#     Comparing a rule against a table asks "is your data right?".
#     Comparing a rule against the linked stdlib's BEHAVIOUR asks the
#     stronger question: "is your rule right?".
#
# Where this fits in the arc
# --------------------------
#   - Nov 22           the WIDTH TABLE -- the arc's restricted table is
#                      not a restriction of libc++'s full one.
#   - Nov 23           the PROPERTY TABLES -- the same census over the
#                      arc's FOUR remaining restricted tables.
#   - Nov 24           the EXTEND TABLE -- the sixth restricted table.
#   - Nov 25           the TAGS BLOCK -- the widest gap of all.
#   - Nov 27           the VALUE OF A RESTRICTED TABLE.
#   - Nov 28           the COST OF THE 6, in COLUMNS.
#   - Nov 29           the RECONCILIATION of the arc's two virama tables.
#   - TODAY            THE BEHAVIOUR ORACLE -- libc++ 21's own width
#                      behaviour, measured through std::format's
#                      padding, against the arc's ONE rule.
#
# What today measures (see the .md for the detail):
#
#   - THE ORACLE: libc++ 21's measured width, recovered from the
#     padding std::format adds.  Verified against hand-computed cases.
#   - THE SWEEP: every code point in the arc's corpus, alone and in
#     the arc's own two-code-point and three-code-point contexts.
#   - THE DISAGREEMENTS: where the arc's ONE rule and libc++ 21's
#     BEHAVIOUR differ -- the places the arc's rule is still its own.
#   - THE VERDICT: measured, not argued.
#
# Build it
# --------
#   cmake -S . -B build -DENABLE_STRICT_WARNINGS=ON
#   cmake --build build
#   ./build/P-2026-11-30-behaviour-oracle
#
#   # ASan/UBSan build (one-shot):
#   cmake -S . -B build-asan -DENABLE_STRICT_WARNINGS=ON -DENABLE_ASAN=ON
#   cmake --build build-asan
#   ./build-asan/P-2026-11-30-behaviour-oracle

cmake_minimum_required(VERSION 3.20)
project(P-2026-11-30-behaviour-oracle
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

add_executable(P-2026-11-30-behaviour-oracle
               P-2026-11-30-behaviour-oracle.cpp)
