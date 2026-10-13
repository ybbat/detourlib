target_sources(
  dl
  INTERFACE FILE_SET HEADERS BASE_DIRS ${PROJECT_SOURCE_DIR}/include FILES dl.hpp detail/compat.hpp detail/types.hpp
)
