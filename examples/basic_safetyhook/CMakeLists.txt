include(FetchContent)
FetchContent_Declare(
  safetyhook
  URL https://github.com/cursey/safetyhook/archive/refs/tags/v0.8.0.tar.gz
  URL_HASH SHA256=38b87c3f06b5c189fd92141760cb1f3499f71a7739ab482f1e9a445f42ac34b0
  SYSTEM
)
set(SAFETYHOOK_FETCH_ZYDIS ON)
FetchContent_MakeAvailable(safetyhook)

add_executable(dl.examples.basic_safetyhook main.cpp application.cpp)
target_link_libraries(dl.examples.basic_safetyhook PRIVATE dl::dl safetyhook::safetyhook)
