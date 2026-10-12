target_sources(
  dl
  INTERFACE
    FILE_SET HEADERS
      BASE_DIRS ${PROJECT_SOURCE_DIR}/include
      FILES dl.hpp detail/std.hpp detail/compat.hpp detail/types.hpp
)

if(DL_MODULE)
  target_sources(dl_module PUBLIC FILE_SET CXX_MODULES FILES dl.cppm)
endif()
