# CMakeLists.txt -- today's P-2026-12-06 lesson:
#
#   try_format_direction_split -- THE TWO DIRECTIONS, SEPARATED.  The
#   arc's own data is wrong in two directions against libc++ 21: it
#   OVER-CLAIMS (claims a code point libc++ 21 does not have) and it
#   MISSES (misses a code point libc++ 21 has).  Dec 05 measured the
#   arc's own model as a whole and LUMPED the two directions into one
#   number; today they are separated, in cells and columns, over the
#   whole plane in all six contexts.
#
# Closes Dec 05's "Where we go next" item (45), which asked:
#
#   "The gap direction was measured, but never attributed.  Dec 04
#    measured the over-claim direction's worth, cell by cell.  Today's
#    whole-model measurement shows the gap direction is worth more than
#    five times as much -- 8,269 cells against 623.  Worth: running the
#    whole model with only the gap direction live and only the
#    over-claim direction live, so the two are separated in cells and
#    columns rather than lumped into one number."
#
#   CLOSED -- the whole model run once per direction: the GAP-ONLY
#   model (every table answers the INTERSECTION of the arc's own table
#   and libc++ 21's, so the over-claims are fixed and the gaps stay)
#   and the OVER-ONLY model (the UNION, so the gaps are fixed and the
#   over-claims stay), each measured over every scalar value in the
#   plane in all six contexts against libc++ 21 itself.
#
# WHERE THIS FITS IN THE ARC
# --------------------------
#   - Nov 22           the WIDTH TABLE.
#   - Nov 23           the PROPERTY TABLES.
#   - Nov 27           the VALUE OF A RESTRICTED TABLE.
#   - Nov 30           THE BEHAVIOUR ORACLE.
#   - Dec 01           THE ORDER DEFECT, FIXED.
#   - Dec 02           the Hangul table's five-code-point gap, closed.
#   - Dec 03           the SpacingMark table's 354-code-point gap, closed.
#   - Dec 04           THE CENSUS OF TABLES, in the other direction.
#   - Dec 05           THE WHOLE MODEL, measured as a whole.
#   - TODAY            THE TWO DIRECTIONS, separated.
#
# What today measures (see the .md for the detail):
#
#   - the CENSUS in both directions, per table -- which must reproduce
#     Dec 04's 629 over-claims and 3,410 gaps exactly;
#   - the SWEEP: MODEL A, MODEL B, and both hybrids of each, over every
#     cell of the plane's six-context sweep;
#   - the SEPARATION: of the cells each model gets wrong, how many are
#     wrong in the GAP direction, how many in the OVER-CLAIM direction,
#     and how many in BOTH;
#   - and the ATTRIBUTION: which of the arc's own tables each
#     direction's worth belongs to.
#
# Build it
# --------
#   cmake -S . -B build -DENABLE_STRICT_WARNINGS=ON
#   cmake --build build
#   ./build/P-2026-12-06-direction-split
#
#   # ASan/UBSan build (one-shot):
#   cmake -S . -B build-asan -DENABLE_STRICT_WARNINGS=ON -DENABLE_ASAN=ON
#   cmake --build build-asan
#   ./build-asan/P-2026-12-06-direction-split

cmake_minimum_required(VERSION 3.20)
project(P-2026-12-06-direction-split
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

add_executable(P-2026-12-06-direction-split
               P-2026-12-06-direction-split.cpp)
