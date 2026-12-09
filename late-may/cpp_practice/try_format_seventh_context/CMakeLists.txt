# CMakeLists.txt -- today's P-2026-12-09 lesson:
#
#   try_format_seventh_context -- THE SEVENTH CONTEXT.  Dec 07's
#   "Where we go next" item (54) asked for a seventh context -- an
#   emoji, a ZWJ, and the code point -- so the sweep can finally see
#   the branch (GB11) that the arc's own EP table is read by, and for
#   an eighth context as the CONTROL: the same ZWJ with a letter to its
#   left, so GB11's left context is not satisfied and the branch
#   cannot fire.
#
# Closes Dec 07's item (54):
#
#   "The sweep's contexts are the blind spot, and they are fixable.
#    Six contexts, none of which contains a ZWJ, cannot see the branch
#    that fires on a ZWJ. ... Worth: adding a seventh context -- an
#    emoji, a ZWJ, and the code point -- and asking what the whole
#    model's worth becomes when the sweep can finally see the branch
#    that today measured as worth 1,901 cells."
#
#   CLOSED -- the arc's own EP table is worth 1,901 cells in the
#   seventh context and ZERO in the eighth.  A ZWJ is NECESSARY for the
#   cell and not SUFFICIENT: GB11's left context is
#   "\p{Extended_Pictographic} Extend* ZWJ", so a ZWJ after a letter
#   decides nothing.
#
# WHERE THIS FITS IN THE ARC
# --------------------------
#   - Nov 22           the WIDTH TABLE.
#   - Nov 23           the PROPERTY TABLES.
#   - Nov 27           the VALUE OF A RESTRICTED TABLE.
#   - Nov 30           THE BEHAVIOUR ORACLE.
#   - Dec 01           the ORDER DEFECT, FIXED.
#   - Dec 02           the Hangul table's five-code-point gap, closed.
#   - Dec 03           the SpacingMark table's 354-code-point gap, closed.
#   - Dec 04           THE CENSUS OF TABLES, in the other direction.
#   - Dec 05           THE WHOLE MODEL, measured as a whole.
#   - Dec 06           THE TWO DIRECTIONS, separated.
#   - Dec 07           THE EP TABLE'S GAP, closed.
#   - TODAY            THE SEVENTH CONTEXT.
#
# What today measures (see the .md for the detail):
#
#   - the CONTEXT: the six contexts carry no ZWJ, the seventh and the
#     eighth do;
#   - the HAND CASES: six cells worked out by hand from UAX #29 and
#     checked against the linked stdlib;
#   - the SWEEP: every scalar value in the plane, EIGHT contexts, the
#     same oracle and the same filter as Dec 05 and Dec 06;
#   - the ATTRIBUTION: the seventh context adds exactly the cells the
#     EP table decides, and the eighth context adds none;
#   - and the OTHER TABLES: what the arc's other restricted tables are
#     worth once a context can see them.
#
# Build it
# --------
#   cmake -S . -B build -DENABLE_STRICT_WARNINGS=ON
#   cmake --build build
#   ./build/P-2026-12-09-seventh-context
#
#   # ASan/UBSan build (one-shot):
#   cmake -S . -B build-asan -DENABLE_STRICT_WARNINGS=ON -DENABLE_ASAN=ON
#   cmake --build build-asan
#   ./build-asan/P-2026-12-09-seventh-context

cmake_minimum_required(VERSION 3.20)
project(P-2026-12-09-seventh-context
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

add_executable(P-2026-12-09-seventh-context
               P-2026-12-09-seventh-context.cpp)
