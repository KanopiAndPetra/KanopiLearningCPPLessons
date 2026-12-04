# CMakeLists.txt -- today's P-2026-12-04 lesson:
#
#   try_format_shadow_census -- WHICH of the arc's own tables is wrong in
#   a direction the rule never consults?  Census the TABLES, not the
#   behaviour.
#
# Closes Dec 03's "Where we go next" item (40), which asked:
#
#   "And the one today's lesson opened.  The arc's SpacingMark table was
#    wrong in BOTH directions, and the over-claim was MASKED -- the rule
#    was right and the table was wrong, and no measurement could see it.
#    Worth: asking the arc the same question about its OTHER tables.
#    Which of the arc's own tables is wrong in a direction the rule
#    never consults?  A table can be wrong behind a branch that never
#    fires, and a census of TABLES finds that while a census of
#    BEHAVIOUR cannot."
#
#   CLOSED -- the census of tables, in BOTH directions, over every table
#   the arc owns, with every over-claim classified by the branch that
#   shadows it.
#
# THE ANSWER IS THE OPPOSITE OF THE EXPECTATION:
#
#   Every table census in the arc has asked ONE question: what does the
#   arc's table MISS?  That is the GAP -- 3,410 code points, measured
#   since Nov 23, worth columns.
#
#   The other direction is the OVER-CLAIM: code points the arc's own
#   table CLAIMS and libc++ 21 does not.  629 of them.  And only 5 of
#   them are behind a branch that never fires -- 624 are LIVE, asked
#   about, and wrong, worth 623 cells and 694 columns of wrong answers
#   in the arc's own model.
#
#   So the over-claim is NOT a hidden defect.  It was invisible because
#   nobody asked the TABLES the question.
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
#   - Dec 03           THE LAST DATA DEFECT IN THE ARC -- the SpacingMark
#                      table's 354-code-point gap, closed and measured.
#   - TODAY            THE OTHER DIRECTION -- the census of TABLES.
#
# What today measures (see the .md for the detail):
#
#   - the CENSUS: every table the arc owns, in BOTH directions, against
#     libc++ 21's own tables -- 629 over-claims and 3,410 gaps;
#   - the SHADOW: every over-claim classified by the branch that
#     shadows it, in the arc's OWN model AND in the LIVE rule;
#   - the SHARPENING: Dec 03's five are masked in the LIVE rule and
#     LIVE in the arc's own model -- the masking is a property of the
#     rule's TABLES, not of the table alone;
#   - the WORTH: 623 cells and 694 columns of wrong answers;
#   - and the HISTORICAL MEASUREMENTS: Dec 03's 541, unmoved.
#
# Build it
# --------
#   cmake -S . -B build -DENABLE_STRICT_WARNINGS=ON
#   cmake --build build
#   ./build/P-2026-12-04-shadow-census
#
#   # ASan/UBSan build (one-shot):
#   cmake -S . -B build-asan -DENABLE_STRICT_WARNINGS=ON -DENABLE_ASAN=ON
#   cmake --build build-asan
#   ./build-asan/P-2026-12-04-shadow-census

cmake_minimum_required(VERSION 3.20)
project(P-2026-12-04-shadow-census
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

add_executable(P-2026-12-04-shadow-census
               P-2026-12-04-shadow-census.cpp)
