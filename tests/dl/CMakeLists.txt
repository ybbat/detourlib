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
set_target_properties(dl.snitch PROPERTIES CXX_CLANG_TIDY "")

set(dl_test_modes headers)
if(DL_MODULE)
  list(APPEND dl_test_modes module)
endif()

set(dl_target_headers dl::dl)
set(dl_target_module dl::module)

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
  foreach(mode IN LISTS dl_test_modes)
    add_executable(dl.tests.${name}.${mode} ${name}.test.cpp)
    target_link_libraries(dl.tests.${name}.${mode} PRIVATE ${dl_target_${mode}} dl.snitch)
    target_compile_options(dl.tests.${name}.${mode} PRIVATE ${dl_warnings})
    set_target_properties(dl.tests.${name}.${mode} PROPERTIES COMPILE_WARNING_AS_ERROR OFF)
    if(NOT CMAKE_CROSSCOMPILING OR CMAKE_CROSSCOMPILING_EMULATOR)
      add_test(NAME ${name}.${mode} COMMAND dl.tests.${name}.${mode})
      if(dl_wineserver)
        set_tests_properties(${name}.${mode} PROPERTIES FIXTURES_REQUIRED wine)
      endif()
    endif()
  endforeach()
endfunction()

if(PROJECT_IS_TOP_LEVEL)
  add_test(
    NAME headers
    COMMAND ${CMAKE_COMMAND} --build ${PROJECT_BINARY_DIR} --target dl_verify_interface_header_sets
  )
  set_tests_properties(headers PROPERTIES RESOURCE_LOCK build_tree)
endif()

dl_test(discovery)
dl_test(types)
