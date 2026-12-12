cmake_minimum_required(VERSION 3.16)
project(ExponentialSequence VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release)
endif()

option(EXPSEQ_USE_BOOST "Use Boost.Multiprecision cpp_int instead of the built-in BigUInt" OFF)
option(EXPSEQ_BUILD_TESTS "Build tests" ON)
option(EXPSEQ_BUILD_BENCH "Build benchmark" ON)

# Header-only library
add_library(expseq INTERFACE)
target_include_directories(expseq INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/cpp/include)
target_compile_features(expseq INTERFACE cxx_std_17)
if(EXPSEQ_USE_BOOST)
  find_package(Boost REQUIRED)
  target_link_libraries(expseq INTERFACE Boost::boost)
  target_compile_definitions(expseq INTERFACE EXPSEQ_USE_BOOST=1)
endif()

function(expseq_warnings target)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
  endif()
endfunction()

add_executable(expseq_cli cpp/src/main.cpp)
set_target_properties(expseq_cli PROPERTIES OUTPUT_NAME expseq)
target_link_libraries(expseq_cli PRIVATE expseq)
expseq_warnings(expseq_cli)

add_executable(expseq_engine cpp/src/engine.cpp)
target_link_libraries(expseq_engine PRIVATE expseq)
expseq_warnings(expseq_engine)

add_executable(expseq_menu cpp/src/menu.cpp)
target_link_libraries(expseq_menu PRIVATE expseq)
expseq_warnings(expseq_menu)

if(EXPSEQ_BUILD_BENCH)
  add_executable(expseq_bench cpp/bench/bench.cpp)
  target_link_libraries(expseq_bench PRIVATE expseq)
  expseq_warnings(expseq_bench)
endif()

if(EXPSEQ_BUILD_TESTS)
  enable_testing()
  add_executable(test_golden cpp/tests/test_golden.cpp)
  target_link_libraries(test_golden PRIVATE expseq)
  expseq_warnings(test_golden)
  add_test(NAME golden COMMAND test_golden ${CMAKE_CURRENT_SOURCE_DIR}/vectors/golden.tsv)
endif()

install(DIRECTORY cpp/include/ DESTINATION include)
install(TARGETS expseq_cli RUNTIME DESTINATION bin)
