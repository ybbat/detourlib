cmake_minimum_required(VERSION 4.4)

# workaround(cmake-4.4): `import std` is experimental, gated with a per release UUID
# remove when: CMake 4.5.0 release; resolved with issue #28014
if(
  CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_SOURCE_DIR
  AND NOT DEFINED CMAKE_EXPERIMENTAL_CXX_IMPORT_STD
  AND CMAKE_VERSION VERSION_LESS 4.5
)
  set(CMAKE_EXPERIMENTAL_CXX_IMPORT_STD "f35a9ac6-8463-4d38-8eec-5d6008153e7d")
endif()

project(detourlib VERSION 0.0.1 DESCRIPTION "Function hooking driven by C++26 reflection" LANGUAGES CXX)

set(dl_has_import_std OFF)
if(26 IN_LIST CMAKE_CXX_COMPILER_IMPORT_STD)
  set(dl_has_import_std ON)
endif()

# workaround(gcc-16): GCC requires `import std` when building module due to issue finding std functions
# remove when: issue #122609 is resolved
if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU" AND NOT dl_has_import_std)
  set(dl_can_build_module OFF)
else()
  set(dl_can_build_module ON)
endif()

option(DL_MODULE "Also provide the C++ module `dl` (target dl::module)" ${dl_can_build_module})
option(DL_BUILD_TESTS "Build the tests" ${PROJECT_IS_TOP_LEVEL})
option(DL_BUILD_EXAMPLES "Build the examples" ${PROJECT_IS_TOP_LEVEL})
option(DL_INSTALL "Generate the install rules" ${PROJECT_IS_TOP_LEVEL})
option(DL_REFLECTION_FLAGS "Add the compiler's reflection flag to everything that links dl::dl" ON)

if(DL_MODULE AND NOT dl_can_build_module)
  message(FATAL_ERROR "DL_MODULE ON but cannot build as module. Compiler import std support: ${dl_has_import_std}")
endif()
if(NOT DL_MODULE)
  set(CMAKE_CXX_SCAN_FOR_MODULES OFF)
endif()

# workaround(cmake-4.4): CMake builds the std module extra times for each set of flags, including the default set
# remove when: no direct issue, recheck on new versions of CMake
if(PROJECT_IS_TOP_LEVEL)
  set(CMAKE_CXX_STANDARD 26)
  add_compile_options(
    $<$<CXX_COMPILER_ID:GNU>:-freflection>
    $<$<AND:$<CXX_COMPILER_ID:Clang>,$<CXX_COMPILER_FRONTEND_VARIANT:MSVC>>:/clang:-freflection-latest>
    $<$<AND:$<CXX_COMPILER_ID:Clang>,$<NOT:$<CXX_COMPILER_FRONTEND_VARIANT:MSVC>>>:-freflection-latest>
  )
endif()

# headers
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

# module
if(DL_MODULE)
  add_library(dl_module STATIC)
  add_library(dl::module ALIAS dl_module)
  if(NOT DL_INSTALL)
    set_target_properties(dl_module PROPERTIES EXCLUDE_FROM_ALL ON)
  endif()
  target_link_libraries(dl_module PUBLIC dl)
  target_compile_definitions(dl_module INTERFACE DL_IMPORT_MODULE)
  set_target_properties(dl_module PROPERTIES CXX_MODULE_STD ${dl_has_import_std})
  target_compile_definitions(dl_module PRIVATE DL_MODULE_IMPORT_STD=$<BOOL:${dl_has_import_std}>)
endif()

add_subdirectory(include/dl)

if(DL_INSTALL)
  include(cmake/install.cmake)
endif()

if(DL_BUILD_TESTS)
  enable_testing()
  add_subdirectory(tests/dl)
endif()

if(DL_BUILD_EXAMPLES)
  add_subdirectory(examples)
endif()
