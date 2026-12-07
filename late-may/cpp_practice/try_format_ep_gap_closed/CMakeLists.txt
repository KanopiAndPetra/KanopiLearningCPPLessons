# CMakeLists.txt -- today's P-2026-12-07 lesson:
#
#   try_format_ep_gap_closed -- THE EP TABLE'S GAP, CLOSED.  Dec 06
#   separated the arc's own data into two directions and found that
#   the Extended_Pictographic table is worth ZERO cells in BOTH of
#   them: 0 of its 528 over-claims and 0 of its 1,378 gaps.  Today's
#   lesson closes the gap the way Dec 02 closed Hangul's five and Dec
#   03 closed SpacingMark's 354 -- and measures what the closure is
#   worth.
#
# Closes Dec 06's "Where we go next" item (51), which asked:
#
#   "The EP table is worth zero cells in BOTH directions -- 0 of 528
#    over-claims and 0 of 1,378 gaps.  Dec 04 found the over-claims
#    masked and asked what they were worth; today's split says the
#    gaps are masked too, and that the branch which reads the table
#    never fires on either set.  Worth: closing the EP table's gap
#    the way Dec 02 closed Hangul's five and Dec 03 closed
#    SpacingMark's 354 -- because a table that is wrong in 1,906 code
#    points and worth nothing is a table nobody can see."
#
#   CLOSED -- the arc's own EP table is replaced by Unicode 16.0.0's
#   own (which is libc++ 21's table exactly, by set identity), so the
#   table is wrong in ZERO code points.  And the closure is worth
#   ZERO cells in the sweep and 1,906 cells in the cells that read the
#   table -- because the sweep's six contexts contain no ZWJ, so GB11
#   never fires in it.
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
#   - Dec 06           THE TWO DIRECTIONS, separated.
#   - TODAY            THE EP TABLE'S GAP, closed.
#
# What today measures (see the .md for the detail):
#
#   - the CENSUS of the EP table alone, in both directions, and the
#     set identity that pins libc++ 21's table to Unicode 16.0.0's;
#   - the CLOSURE: the arc's own EP table replaced by Unicode
#     16.0.0's own, leaving zero over-claims and zero gaps;
#   - the SWEEP: the closure's worth over the plane's six-context
#     sweep -- measured to be ZERO cells, with the reason measured
#     too (not one candidate cell contains a ZWJ);
#   - and the GB11 BATTERY: the closure's worth in the cells that
#     actually read the table -- 1,906 cells.
#
# Build it
# --------
#   cmake -S . -B build -DENABLE_STRICT_WARNINGS=ON
#   cmake --build build
#   ./build/P-2026-12-07-ep-gap-closed
#
#   # ASan/UBSan build (one-shot):
#   cmake -S . -B build-asan -DENABLE_STRICT_WARNINGS=ON -DENABLE_ASAN=ON
#   cmake --build build-asan
#   ./build-asan/P-2026-12-07-ep-gap-closed

cmake_minimum_required(VERSION 3.20)
project(P-2026-12-07-ep-gap-closed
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

add_executable(P-2026-12-07-ep-gap-closed
               P-2026-12-07-ep-gap-closed.cpp)
