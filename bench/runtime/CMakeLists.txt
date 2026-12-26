include(FetchContent)
FetchContent_Declare(
  safetyhook
  URL https://github.com/cursey/safetyhook/archive/refs/tags/v0.8.0.tar.gz
  URL_HASH SHA256=38b87c3f06b5c189fd92141760cb1f3499f71a7739ab482f1e9a445f42ac34b0
  SYSTEM
)
set(SAFETYHOOK_FETCH_ZYDIS ON)
FetchContent_MakeAvailable(safetyhook)

# enforce -O2 only build for runtime cost comparisons
foreach(config DEBUG RELEASE RELWITHDEBINFO MINSIZEREL)
  set(CMAKE_CXX_FLAGS_${config} "")
endforeach()

file(GLOB dl_bench_runtime_sources CONFIGURE_DEPENDS */*.cpp)
add_library(dl.bench.runtime OBJECT ${dl_bench_runtime_sources})
target_link_libraries(dl.bench.runtime PRIVATE dl::dl safetyhook::safetyhook)
target_compile_options(dl.bench.runtime PRIVATE $<IF:$<CXX_COMPILER_FRONTEND_VARIANT:MSVC>,/O2,-O2>)
set_target_properties(dl.bench.runtime PROPERTIES MSVC_RUNTIME_CHECKS "" MSVC_DEBUG_INFORMATION_FORMAT "")

# write the ASM next to object file as .cpp.s
foreach(source IN LISTS dl_bench_runtime_sources)
  cmake_path(GET source FILENAME name)
  cmake_path(GET source PARENT_PATH dir)
  cmake_path(GET dir FILENAME scenario)
  if(CMAKE_CXX_COMPILER_FRONTEND_VARIANT STREQUAL "MSVC")
    set(asm "${CMAKE_CURRENT_BINARY_DIR}/CMakeFiles/dl.bench.runtime.dir/${scenario}/${name}.s")
    set_source_files_properties(${source} PROPERTIES COMPILE_OPTIONS "/FA;/Fa${asm};/clang:-masm=intel")
  else()
    set_source_files_properties(${source} PROPERTIES COMPILE_OPTIONS "-save-temps=obj;-masm=intel")
  endif()
endforeach()
