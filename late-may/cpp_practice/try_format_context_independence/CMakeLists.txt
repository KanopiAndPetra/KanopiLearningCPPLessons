# CMakeLists.txt -- today's P-2026-12-12 lesson:
#
#   try_format_context_independence -- ARE THE EIGHT CONTEXTS INDEPENDENT?
#
# Dec 11's "Where we go next" item (62) asked:
#
#   "The 2,064 are all Extend.  The dominant class is one body of Extend
#    characters, wrong in the same six contexts, and the cause is always
#    GB9 -- the Extend branch of the ONE rule.  Worth: asking whether the
#    six contexts are independent at all -- whether the model is wrong
#    about the same 2,064 code points *because* it consults one table the
#    same way in all of them, which would mean the eight-context sweep has
#    been measuring one fact eight times, and the '33% of the worth in two
#    new contexts' figure from Dec 10 would be a statement about contexts
#    rather than about the model."
#
#   The sweep is Dec 11's, unchanged: the same filter, the same oracle
#   (the linked stdlib), the same models, the same eight contexts.  What
#   is NEW is the TREATMENT of the eight verdicts as eight RANDOM
#   VARIABLES: the joint distribution over the 256 possible verdict
#   vectors is built, and the contexts are tested for independence --
#   pairwise mutual information, total correlation, redundancy ratio and
#   the effective dimensionality of the verdict vector.
#
#   The six old contexts are kept as a CROSS-CHECK: they must reproduce
#   Dec 05's 8,269 cells and 8,313 columns, from a section whose subject
#   is INDEPENDENCE rather than code points.  They do.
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
#   - Dec 06           the TWO DIRECTIONS, separated.
#   - Dec 07           the EP TABLE'S GAP, closed.
#   - Dec 09           THE SEVENTH CONTEXT.
#   - Dec 10           THE WHOLE MODEL, IN EIGHT CONTEXTS.
#   - Dec 11           THE CODE POINTS, OVER EIGHT CONTEXTS.
#   - TODAY            ARE THE EIGHT CONTEXTS INDEPENDENT?
#
# Build it
# --------
#   cmake -S . -B build -DENABLE_STRICT_WARNINGS=ON
#   cmake --build build
#   ./build/P-2026-12-12-context-independence
#
#   # ASan/UBSan build (one-shot):
#   cmake -S . -B build-asan -DENABLE_STRICT_WARNINGS=ON -DENABLE_ASAN=ON
#   cmake --build build-asan
#   ./build-asan/P-2026-12-12-context-independence

cmake_minimum_required(VERSION 3.20)
project(P-2026-12-12-context-independence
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

add_executable(P-2026-12-12-context-independence
               P-2026-12-12-context-independence.cpp)
