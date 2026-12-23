include(FetchContent)
FetchContent_Declare(
  snitch
  URL https://github.com/snitch-org/snitch/releases/download/v1.3.2/snitch-header-only.zip
  URL_HASH SHA256=67f332653716c8dd6e87f44b7c509519f319084c25b6959e620525ab282688fb
  SOURCE_SUBDIR none
)
FetchContent_MakeAvailable(snitch)

set(dl_snitch_header ${snitch_SOURCE_DIR}/include/snitch/snitch_all.hpp)
set_source_files_properties(${dl_snitch_header} PROPERTIES LANGUAGE CXX)
add_library(dl.snitch STATIC ${dl_snitch_header})
target_compile_definitions(dl.snitch PRIVATE SNITCH_IMPLEMENTATION)
target_include_directories(dl.snitch SYSTEM PUBLIC ${snitch_SOURCE_DIR}/include)
target_compile_features(dl.snitch PUBLIC cxx_std_26)
set_target_properties(dl.snitch PROPERTIES CXX_CLANG_TIDY "")

if(CMAKE_CXX_COMPILER_FRONTEND_VARIANT STREQUAL "MSVC")
  set(dl_warnings /W4)
else()
  set(dl_warnings -Wall -Wextra -Wpedantic)
endif()
list(APPEND dl_warnings -Wconversion -Wshadow)

# start wine server + background services outside of the tests otherwise it waits for the pipe to close each time
if(CMAKE_CROSSCOMPILING_EMULATOR MATCHES "wine")
  find_program(dl_wineserver wineserver)
endif()
if(dl_wineserver)
  add_test(
    NAME wine.start
    COMMAND
      sh -c "exec </dev/null >/dev/null 2>&1; \"$1\" -p10; WINEDEBUG=-all \"$2\" wineboot" sh ${dl_wineserver}
      ${dl_wine}
  )
  set_tests_properties(wine.start PROPERTIES FIXTURES_SETUP wine)
endif()

function(dl_test name)
  add_executable(dl.tests.${name} ${name}.test.cpp)
  target_link_libraries(dl.tests.${name} PRIVATE dl::dl dl.snitch)
  target_compile_options(dl.tests.${name} PRIVATE ${dl_warnings})
  set_target_properties(dl.tests.${name} PROPERTIES COMPILE_WARNING_AS_ERROR OFF)
  if(NOT CMAKE_CROSSCOMPILING OR CMAKE_CROSSCOMPILING_EMULATOR)
    add_test(NAME ${name} COMMAND dl.tests.${name})
    if(dl_wineserver)
      set_tests_properties(${name} PROPERTIES FIXTURES_REQUIRED wine)
    endif()
  endif()
endfunction()

if(PROJECT_IS_TOP_LEVEL)
  add_test(
    NAME headers
    COMMAND ${CMAKE_COMMAND} --build ${PROJECT_BINARY_DIR} --target dl_verify_interface_header_sets
  )
  set_tests_properties(headers PROPERTIES RESOURCE_LOCK build_tree)
endif()

dl_test(original)
dl_test(reading)
dl_test(lookup)
dl_test(install)
dl_test(thunk)
dl_test(resolve)
set_target_properties(dl.tests.resolve PROPERTIES ENABLE_EXPORTS ON)

FetchContent_Declare(
  safetyhook
  URL https://github.com/cursey/safetyhook/archive/refs/tags/v0.8.0.tar.gz
  URL_HASH SHA256=38b87c3f06b5c189fd92141760cb1f3499f71a7739ab482f1e9a445f42ac34b0
  SYSTEM
)
set(SAFETYHOOK_FETCH_ZYDIS ON)
set(CMAKE_POLICY_VERSION_MINIMUM 3.10)
FetchContent_MakeAvailable(safetyhook)
set_target_properties(safetyhook PROPERTIES CXX_CLANG_TIDY "")

dl_test(safetyhook)
target_link_libraries(dl.tests.safetyhook PRIVATE safetyhook::safetyhook)
