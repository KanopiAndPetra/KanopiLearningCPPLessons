# CMakeLists.txt -- today's P-2026-12-02 lesson:
#
#   try_format_hangul_v_table -- the DATA defects are still DATA, and
#   now they are the ONLY defects left in the Hangul branch.  Close the
#   five, and find out what a five-code-point table gap was worth.
#
# Closes Dec 01's "Where we go next" item (31), which asked:
#
#   "The arc's own Hangul table is behind libc++ 21's by 5 code points
#    (the KIRAT RAI block, U+16D63..U+16D6A, which is newer than the
#    arc's table), and Nov 30 measured that those 5 are a data defect,
#    not an order defect.  Worth: now that the order defect is fixed,
#    closing the 5 is the only thing left in this branch -- and asking
#    what a 5-code-point table gap is worth against the arc's own table."
#
#   CLOSED -- the five close, and the gap is measured in cells and in
#   columns.
#
# THE CHANGE IS ONE BIT AND ONE TABLE:
#
#     the five KIRAT RAI code points -- U+16D63 and U+16D67..U+16D6A --
#     join the arc's Hangul table.  They are NOT one contiguous run:
#     libc++ 21's own table says NOTHING at all for the three code
#     points in between (U+16D64..U+16D66), so a table that claimed
#     the whole block would be WRONG about three code points.
#
#   The bit is `gb::hangul_kirat`, the 34th, and it is ON in `gb::all` --
#   the live rule.  With the bit OFF the model reproduces Dec 01's rule
#   EXACTLY, so the change is MEASURED against the same oracle rather
#   than argued about.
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
#   - TODAY            THE LAST DATA DEFECT -- the Hangul table's
#                      five-code-point gap, closed and measured.
#
# What today measures (see the .md for the detail):
#
#   - THE FIVE: the code points libc++ 21 calls Hangul V and the arc's
#     own table did not, and the three inside the gap that are NOT.
#   - THE SHAPE: one cell in CLUSTERS -- the arc's table against
#     libc++ 21's, before and after.
#   - THE CLOSURE: all five, in the cell Nov 30 found them in and in the
#     longer cell beside it.
#   - THE COST: over every scalar value in the plane and six contexts,
#     the two rules differ on 10 cells -- every one of them a KIRAT RAI
#     code point, and libc++ 21 agrees with the NEW answer on every one.
#   - THE WORTH: what the gap cost, in cells and in columns.
#
# Build it
# --------
#   cmake -S . -B build -DENABLE_STRICT_WARNINGS=ON
#   cmake --build build
#   ./build/P-2026-12-02-hangul-v-table
#
#   # ASan/UBSan build (one-shot):
#   cmake -S . -B build-asan -DENABLE_STRICT_WARNINGS=ON -DENABLE_ASAN=ON
#   cmake --build build-asan
#   ./build-asan/P-2026-12-02-hangul-v-table

cmake_minimum_required(VERSION 3.20)
project(P-2026-12-02-hangul-v-table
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

add_executable(P-2026-12-02-hangul-v-table
               P-2026-12-02-hangul-v-table.cpp)
