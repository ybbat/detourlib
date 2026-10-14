target_sources(
  dl
  INTERFACE
    FILE_SET HEADERS
      BASE_DIRS ${PROJECT_SOURCE_DIR}/include
      FILES dl.hpp hook.hpp detail/compat.hpp detail/kind.hpp detail/original.hpp detail/reading.hpp
)
