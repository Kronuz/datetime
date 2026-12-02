cmake_minimum_required(VERSION 3.14)
project(datetime LANGUAGES CXX)

include(FetchContent)

# --- Dependencies ---
# datetime.cc parses numbers out of date/time strings with the strict strto*
# wrappers (strict_stoi / strict_stoul / strict_stod) from the
# strict-stox library. That is the pure core's only third-party dependency:
# FetchContent pulls it in at the SHA datetime builds against and puts
# strict_stox.hh on the include path so `#include "strict_stox.hh"` resolves.
#
# The hashes / perfect-hash (phf) machinery of Xapiand's datetime.cc lives
# entirely in the MsgPack structured-object path, which is not part of this
# library (it stays in Xapiand as glue). So the pure core needs only
# strict-stox, not hashes.
FetchContent_Declare(
  strict_stox
  GIT_REPOSITORY https://github.com/Kronuz/strict-stox.git
  GIT_TAG        b947d77073914132dc155ce3bf7084f4465bf9df
)
FetchContent_MakeAvailable(strict_stox)

# --- Library target ---
# datetime is a compiled STATIC library: the ISO 8601 + Elasticsearch-style
# date-math parser/formatter (datetime.cc) plus the time / timedelta parsers and
# the tm_t / clk_t / Format types and the DatetimeError exception hierarchy in
# datetime.h. The header keeps its original Xapiand name so a consumer that
# already `#include "datetime.h"` just needs this repo on its include path.
add_library(datetime STATIC
  datetime.cc
  datetime_math.cc
  datetime_calendar.cc
  datetime_format.cc
  datetime_time.cc)
target_include_directories(datetime PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_compile_features(datetime PUBLIC cxx_std_20)
target_link_libraries(datetime PUBLIC strict_stox::strict_stox)
# Alias so consumers can link `datetime::datetime` whether they add this via
# add_subdirectory or FetchContent.
add_library(datetime::datetime ALIAS datetime)

# Only build the test when this repo is the top-level project, so consumers
# (e.g. via FetchContent) don't build our tests.
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
  enable_testing()
  add_executable(datetime_test test/test.cc)
  target_link_libraries(datetime_test PRIVATE datetime)
  add_test(NAME datetime COMMAND datetime_test)

  # Differential test against the frozen reference implementation (test/old,
  # namespace DatetimeOld): random, mutated and exhaustive inputs, valid and
  # invalid, compared field by field. Argument: iterations per random family.
  add_executable(datetime_diff_test test/diff_test.cc test/old/datetime_old.cc)
  target_include_directories(datetime_diff_test PRIVATE test)
  target_link_libraries(datetime_diff_test PRIVATE datetime)
  add_test(NAME datetime_diff COMMAND datetime_diff_test 20000)

  # Bytes 0x80-0xFF at every digit position are refused (the cctype classifiers
  # take unsigned chars); meant for -fsanitize=undefined too.
  add_executable(datetime_isdigit_test test/isdigit_test.cc)
  target_link_libraries(datetime_isdigit_test PRIVATE datetime)
  add_test(NAME datetime_isdigit COMMAND datetime_isdigit_test)

  # The same test against the library sources built with a poisoned cctype
  # (test/poison_cctype.h): isdigit/isspace abort on a value outside 0..255, so
  # removing a cast fails here on any libc. The frozen oracle (test/old) is not
  # part of it.
  add_executable(datetime_isdigit_poison_test test/isdigit_test.cc
    datetime.cc datetime_math.cc datetime_calendar.cc datetime_format.cc datetime_time.cc)
  target_compile_options(datetime_isdigit_poison_test PRIVATE -include "${CMAKE_CURRENT_SOURCE_DIR}/test/poison_cctype.h")
  target_include_directories(datetime_isdigit_poison_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
  target_compile_features(datetime_isdigit_poison_test PRIVATE cxx_std_20)
  target_link_libraries(datetime_isdigit_poison_test PRIVATE strict_stox::strict_stox)
  add_test(NAME datetime_isdigit_poison COMMAND datetime_isdigit_poison_test)

  # Exhaustive years 1..9999 and huge date-math terms against independent
  # references (brute-force day counter, days-from-civil in 128-bit).
  add_executable(datetime_datemath_test test/datemath_test.cc)
  target_link_libraries(datetime_datemath_test PRIVATE datetime)
  add_test(NAME datetime_datemath COMMAND datetime_datemath_test 20000)

  # Benchmarks: the frozen reference (datetime_bench) and independent comparators
  # (datetime_compare: a hand-written ISO parser and formatter, the civil-calendar
  # algorithms, libc strptime + timegm, and abseil when installed). Only these targets
  # see the comparators:
  #   cmake -B build -DDATETIME_BUILD_BENCH=ON -DCMAKE_BUILD_TYPE=Release
  option(DATETIME_BUILD_BENCH "Build the benchmarks (frozen reference and comparators)" OFF)
  if(DATETIME_BUILD_BENCH)
    add_executable(datetime_bench bench/bench.cc test/old/datetime_old.cc)
    target_include_directories(datetime_bench PRIVATE test)
    target_link_libraries(datetime_bench PRIVATE datetime)

    add_executable(datetime_compare bench/compare.cc)
    target_link_libraries(datetime_compare PRIVATE datetime)
    find_package(absl QUIET)
    if(absl_FOUND)
      target_link_libraries(datetime_compare PRIVATE absl::time)
      target_compile_definitions(datetime_compare PRIVATE DATETIME_BENCH_ABSL)
    else()
      message(STATUS "datetime_compare: absl not found, the absl rows are skipped")
    endif()
    # No timing: every comparator must produce the same results as the library.
    add_test(NAME datetime_compare COMMAND datetime_compare --check)
  endif()

  # A runnable tour of the library (not a test): build & run ./build/datetime_demo
  add_executable(datetime_demo examples/demo.cc)
  target_link_libraries(datetime_demo PRIVATE datetime)
endif()

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
  option(BUILD_FUZZING "Build sanitizer-backed libFuzzer target" OFF)
  if(BUILD_FUZZING)
    add_subdirectory(fuzz)
  endif()
endif()
