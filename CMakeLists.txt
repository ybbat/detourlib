cmake_minimum_required(VERSION 4.4)

project(detourlib VERSION 0.0.4 DESCRIPTION "Function hooking driven by C++26 reflection" LANGUAGES CXX)

option(DL_BUILD_TESTS "Build the tests" ${PROJECT_IS_TOP_LEVEL})
option(DL_BUILD_EXAMPLES "Build the examples" ${PROJECT_IS_TOP_LEVEL})
option(DL_BUILD_BENCHMARKS "Build the benchmarks" ${PROJECT_IS_TOP_LEVEL})
option(DL_INSTALL "Generate the install rules" ${PROJECT_IS_TOP_LEVEL})
option(DL_REFLECTION_FLAGS "Add the compiler's reflection flag to everything that links dl::dl" ON)

set(CMAKE_CXX_SCAN_FOR_MODULES OFF)

add_library(dl INTERFACE)
add_library(dl::dl ALIAS dl)
set_target_properties(dl PROPERTIES VERIFY_INTERFACE_HEADER_SETS ${PROJECT_IS_TOP_LEVEL})
target_compile_features(dl INTERFACE cxx_std_26)
if(DL_REFLECTION_FLAGS)
  target_compile_options(
    dl
    INTERFACE
      $<$<CXX_COMPILER_ID:GNU>:-freflection>
      $<$<AND:$<CXX_COMPILER_ID:Clang>,$<CXX_COMPILER_FRONTEND_VARIANT:MSVC>>:/clang:-freflection-latest>
      $<$<AND:$<CXX_COMPILER_ID:Clang>,$<NOT:$<CXX_COMPILER_FRONTEND_VARIANT:MSVC>>>:-freflection-latest>
  )
endif()

add_subdirectory(include/dl)

# needed to get clang tidy diagnostics on header files without a .cpp
if(CMAKE_CXX_CLANG_TIDY AND PROJECT_IS_TOP_LEVEL)
  add_custom_target(
    dl.tidy_headers
    ALL
    COMMAND ${CMAKE_CXX_CLANG_TIDY} -p ${PROJECT_BINARY_DIR} --quiet $<TARGET_PROPERTY:dl,HEADER_SET>
    COMMAND_EXPAND_LISTS
    VERBATIM
  )
endif()

if(DL_INSTALL)
  include(cmake/install.cmake)
endif()

if(DL_BUILD_TESTS)
  enable_testing()
  add_subdirectory(tests/dl)
  add_subdirectory(tests/compile_steps)
endif()

if(DL_BUILD_EXAMPLES)
  add_subdirectory(examples)
endif()

if(DL_BUILD_BENCHMARKS)
  add_subdirectory(bench)
endif()
