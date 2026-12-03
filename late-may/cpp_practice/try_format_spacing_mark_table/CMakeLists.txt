# CMakeLists.txt -- today's P-2026-12-03 lesson:
#
#   try_format_spacing_mark_table -- the SPACING MARK table is the LAST
#   data defect in the arc.  Close the 354, and find out what a
#   354-code-point table gap was worth.
#
# Closes Dec 02's "Where we go next" item (32), which asked:
#
#   "The SPACING MARK table is 354 behind, and it is the LAST data
#    defect in the arc.  Worth: asking whether the arc's SpacingMark
#    table is worth anything at all now -- the same question Nov 27
#    asked of the other five, asked of the sixth.  And today's lesson
#    shows how the *other* kind of question is answered: closing the
#    354 would be one bit and one table, exactly like the five of
#    today, and the measurement would say what that gap was worth in
#    cells and in columns."
#
#   CLOSED -- the 354 close, the gap is measured in cells and in
#   columns, and the arc's live rule is measured against libc++ 21's
#   own tables for the last time.
#
# THE CHANGE IS ONE BIT:
#
#     gb::spacing_mark_full -- the 35th bit, and it is ON in `gb::all`,
#     the live rule.  With the bit OFF the model reproduces Dec 02's
#     rule EXACTLY, so the change is MEASURED against the same oracle
#     rather than argued about.
#
#   The bit switches GB9a's lookup from the arc's OWN SpacingMark
#   table (29 code points, behind NO bit until today) to libc++ 21's
#   FULL table (378 code points).
#
#   The arc's table was wrong in BOTH directions: 354 code points
#   missing, and 5 over-claimed -- and the 5 are MASKED, because the
#   GB9 (Extend) branch is consulted before GB9a (SpacingMark) and
#   libc++ 21 calls all five of them Extend.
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
#   - Dec 01           THE ORDER DEFECT, FIXED -- the Hangul branch in
#                      the standard's shape.
#   - Dec 02           THE LAST DATA DEFECT IN THE HANGUL BRANCH -- the
#                      Hangul table's five-code-point gap, closed.
#   - TODAY            THE LAST DATA DEFECT IN THE ARC -- the SpacingMark
#                      table's 354-code-point gap, closed and measured.
#
# What today measures (see the .md for the detail):
#
#   - THE GAP: the 354 code points libc++ 21 calls SpacingMark and the
#     arc's own table did not -- in 143 ranges, U+0ABE to U+16F87;
#   - THE OVER-CLAIM: the 5 code points the arc's table claimed and
#     libc++ 21 calls Extend -- and why they never showed up;
#   - THE SHAPE: one cell, "a" + U+0ABE, before and after;
#   - THE CLOSURE: all 354, in both cells the arc measures;
#   - THE COST: over every scalar value in the plane and six contexts,
#     the two rules differ on 1,416 cells -- and libc++ 21 agrees with
#     the NEW answer on every one of them;
#   - THE WORTH: what the gap cost, in cells and in columns;
#   - and THE CENSUS: the arc's live rule, against libc++ 21's own
#     tables, over all 1,114,112 code points, for all EIGHT properties
#     it consults.
#
# Build it
# --------
#   cmake -S . -B build -DENABLE_STRICT_WARNINGS=ON
#   cmake --build build
#   ./build/P-2026-12-03-spacing-mark-table
#
#   # ASan/UBSan build (one-shot):
#   cmake -S . -B build-asan -DENABLE_STRICT_WARNINGS=ON -DENABLE_ASAN=ON
#   cmake --build build-asan
#   ./build-asan/P-2026-12-03-spacing-mark-table

cmake_minimum_required(VERSION 3.20)
project(P-2026-12-03-spacing-mark-table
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

add_executable(P-2026-12-03-spacing-mark-table
               P-2026-12-03-spacing-mark-table.cpp)
