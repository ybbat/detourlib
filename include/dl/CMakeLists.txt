target_sources(
  dl
  INTERFACE
    FILE_SET HEADERS
      BASE_DIRS ${PROJECT_SOURCE_DIR}/include
      FILES
        dl.hpp
        hook.hpp
        install.hpp
        detail/compat.hpp
        detail/original.hpp
        detail/reading.hpp
        detail/resolve.hpp
        detail/lookup.hpp
        detail/thunk.hpp
)
