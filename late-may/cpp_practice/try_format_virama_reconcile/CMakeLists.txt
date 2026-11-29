# CMakeLists.txt -- today's P-2026-11-29 lesson:
#
#   try_format_virama_reconcile -- can the two tables be ONE table?
#
#   Closes Nov 28's item (26b): "The arc's two restricted tables disagree
#   about the same 8 viramas.  The Extend table lists 7 of the linker
#   table's 15, and the other 8 are exactly the ones that move from
#   under-charging to over-charging when the linker table is deleted.
#   Worth: asking what the arc's own rule does with a virama it calls a
#   Linker but does not call Extend -- whether the two tables can be
#   reconciled into one table of viramas, and what that would cost the
#   6 agreements."
#
#   Today's lesson answers it by MEASURING, not by arguing:
#
#     the arc's two tables CAN be reconciled -- and the reconciliation is
#     FREE: the rule consults the LINKER table first, so a virama that is
#     a Linker is never asked the Extend question.  The 6 agreements
#     survive it untouched.
#
#   But the reconciliation is worth more than nothing: it makes the
#   arc's Extend table agree with the linked stdlib about 8 MORE code
#   points (the 8 viramas the Extend table was missing), and it makes
#   the DELETION experiment honest -- which is where Nov 28's verdict
#   gets contaminated.
#
# Where this fits in the arc
# --------------------------
#   - Nov 22           the WIDTH TABLE -- the arc's restricted table is
#                      not a restriction of libc++'s full one.
#   - Nov 23           the PROPERTY TABLES -- the same census over the
#                      arc's FOUR remaining restricted tables.
#   - Nov 24           the EXTEND TABLE -- the sixth restricted table.
#   - Nov 25           the TAGS BLOCK -- the widest gap of all.
#   - Nov 27           the VALUE OF A RESTRICTED TABLE -- delete each
#                      of the six and measure what the deletion is
#                      worth.  Five earn their keep; kIndicLinker does
#                      NOT (right 6, wrong 9, net -3).
#   - Nov 28           THE COST OF THE 6 -- the same table, measured in
#                      COLUMNS instead of code points, against TWO
#                      Unicode versions instead of one.  Verdict: keep
#                      the table (deleting it makes the rule worse).
#   - TODAY            THE RECONCILIATION -- the arc's two restricted
#                      tables disagree about 8 viramas; can they be ONE
#                      table, and what would that cost the 6?
#
# What today measures (see the .md for the detail):
#
#   - THE INVARIANT: is every InCB=Linker also a GCB=Extend?  Measured
#     against the LINKED STDLIB over the whole code point space.
#   - THE RECONCILED TABLE: the arc's Extend table plus the 8 viramas
#     its Linker table already names, and what that is worth to the
#     Extend table's ledger.
#   - THE COST: the 15 conjuncts, charged four ways -- the linked
#     stdlib, the arc's own model, the arc's own model with the linker
#     table DELETED, and the RECONCILED model -- plus how many conjuncts
#     each model actually FORMS.
#
# Build it
# --------
#   cmake -S . -B build -DENABLE_STRICT_WARNINGS=ON
#   cmake --build build
#   ./build/P-2026-11-29-virama-reconcile
#
#   # ASan/UBSan build (one-shot):
#   cmake -S . -B build-asan -DENABLE_STRICT_WARNINGS=ON -DENABLE_ASAN=ON
#   cmake --build build-asan
#   ./build-asan/P-2026-11-29-virama-reconcile

cmake_minimum_required(VERSION 3.20)
project(P-2026-11-29-virama-reconcile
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

add_executable(P-2026-11-29-virama-reconcile
               P-2026-11-29-virama-reconcile.cpp)
