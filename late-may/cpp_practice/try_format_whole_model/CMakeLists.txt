# CMakeLists.txt -- today's P-2026-12-05 lesson:
#
#   try_format_whole_model -- THE WHOLE MODEL.  The arc's own data,
#   measured as a whole, against libc++ 21, for the first time.
#
# Closes Dec 04's "Where we go next" item (43), which asked:
#
#   "The arc's own model has never been measured as a whole.  Every
#    measurement in the arc has been 'the live rule, or the live rule
#    with one bit off'.  The arc's own model -- every table the arc's
#    own -- is the state the arc's own data would produce, and today
#    is the first measurement of it.  Worth: measuring the arc's own
#    model against libc++ 21 in all six contexts, over the whole plane,
#    and asking what the arc's own data was worth as a whole."
#
#   CLOSED -- the whole model, measured over every scalar value in the
#   plane, in all six contexts, against libc++ 21 itself, with the
#   worth in cells and in columns, and attributed to the table it
#   belongs to.
#
# TWO MODELS ARE MEASURED:
#
#   MODEL A   today's rules, the arc's own EGC tables (the five
#             properties and the SpacingMark), and libc++ 21's width
#             table -- because the arc's ONE rule models the LINKED
#             STDLIB, and the stdlib carries the full width table.
#             This is Dec 04's `own`, so the two lessons are comparable.
#
#   MODEL B   MODEL A with the arc's own RESTRICTED width table as
#             well -- literally every table the arc's own.
#
# Where this fits in the arc
# --------------------------
#   - Nov 22           the WIDTH TABLE.
#   - Nov 23           the PROPERTY TABLES.
#   - Nov 27           the VALUE OF A RESTRICTED TABLE.
#   - Nov 30           THE BEHAVIOUR ORACLE.
#   - Dec 01           THE ORDER DEFECT, FIXED.
#   - Dec 02           the Hangul table's five-code-point gap, closed.
#   - Dec 03           the SpacingMark table's 354-code-point gap, closed.
#   - Dec 04           THE CENSUS OF TABLES, in the other direction.
#   - TODAY            THE WHOLE MODEL -- the arc's own data, measured
#                      as a whole, for the first time.
#
# What today measures (see the .md for the detail):
#
#   - the CENSUS: every table the arc owns, in BOTH directions, against
#     libc++ 21's own tables -- which must reproduce Dec 04's 629
#     over-claims and 3,410 gaps exactly;
#   - the SWEEP: every scalar value in the plane, in all six contexts,
#     with MODEL A, MODEL B and libc++ 21 itself measured against each
#     other;
#   - the WORTH: cells and columns of wrong answers, for the WHOLE
#     model -- the first measurement of the arc's own data as a whole;
#   - and the ATTRIBUTION: which of the arc's own tables the worth
#     belongs to.
#
# Build it
# --------
#   cmake -S . -B build -DENABLE_STRICT_WARNINGS=ON
#   cmake --build build
#   ./build/P-2026-12-05-whole-model
#
#   # ASan/UBSan build (one-shot):
#   cmake -S . -B build-asan -DENABLE_STRICT_WARNINGS=ON -DENABLE_ASAN=ON
#   cmake --build build-asan
#   ./build-asan/P-2026-12-05-whole-model

cmake_minimum_required(VERSION 3.20)
project(P-2026-12-05-whole-model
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

add_executable(P-2026-12-05-whole-model
               P-2026-12-05-whole-model.cpp)
