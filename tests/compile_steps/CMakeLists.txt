# check that each file is able to compile with all constant evaluations using under 25% of the default max steps
# limit unchanged on GCC since the default is so high (and measures operations not steps)

file(GLOB dl_steps_sources CONFIGURE_DEPENDS *.cpp)
foreach(source IN LISTS dl_steps_sources)
  cmake_path(GET source STEM name)
  add_library(dl.steps.${name} OBJECT EXCLUDE_FROM_ALL ${source})
  target_link_libraries(dl.steps.${name} PRIVATE dl::dl)
  target_include_directories(dl.steps.${name} PRIVATE ${PROJECT_SOURCE_DIR}/tests/dl) # for dummy_backend.hpp

  if(CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
    target_compile_options(
      dl.steps.${name}
      PRIVATE $<IF:$<CXX_COMPILER_FRONTEND_VARIANT:MSVC>,/clang:,>-fconstexpr-steps=262144
    )
  endif()

  add_test(
    NAME steps.${name}
    COMMAND ${CMAKE_COMMAND} --build ${CMAKE_BINARY_DIR} --target dl.steps.${name} --config $<CONFIG>
  )
  set_tests_properties(
    steps.${name}
    PROPERTIES LABELS steps RESOURCE_LOCK build_directory FAIL_REGULAR_EXPRESSION "maximum step limit"
  )
endforeach()
