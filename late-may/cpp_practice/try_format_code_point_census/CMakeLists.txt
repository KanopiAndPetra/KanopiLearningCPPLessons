# CMakeLists.txt -- today's P-2026-12-11 lesson:
#
#   try_format_code_point_census -- THE CODE POINTS, OVER EIGHT CONTEXTS.
#   Dec 10's "Where we go next" item (59) asked how the 2,074 code points
#   the arc's own data is wrong about distribute over the EIGHT contexts
#   the model is read in -- how many contexts each one is wrong in, and
#   whether any single code point is wrong in all eight.
#
#   The sweep is Dec 10's, unchanged: the same filter, the same oracle
#   (the linked stdlib), the same five models, the same eight contexts.
#   What is NEW is the CENSUS: every wrong code point carries an 8-bit
#   SIGNATURE -- one bit per context -- so the per-code-point answer
#   falls out of the same sweep.
#
#   The six old contexts are kept as a CROSS-CHECK: they must reproduce
#   Dec 05's 8,269 cells and 8,313 columns exactly.  If they did not,
#   the census would be a different measurement wearing the same name.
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
#   - Dec 07           the EP TABLE'S GAP, closed.
#   - Dec 09           THE SEVENTH CONTEXT.
#   - Dec 10           THE WHOLE MODEL, IN EIGHT CONTEXTS.
#   - TODAY            THE CODE POINTS, OVER EIGHT CONTEXTS.
#
# Build it
# --------
#   cmake -S . -B build -DENABLE_STRICT_WARNINGS=ON
#   cmake --build build
#   ./build/P-2026-12-11-code-point-census
#
#   # ASan/UBSan build (one-shot):
#   cmake -S . -B build-asan -DENABLE_STRICT_WARNINGS=ON -DENABLE_ASAN=ON
#   cmake --build build-asan
#   ./build-asan/P-2026-12-11-code-point-census

cmake_minimum_required(VERSION 3.20)
project(P-2026-12-11-code-point-census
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

add_executable(P-2026-12-11-code-point-census
               P-2026-12-11-code-point-census.cpp)
