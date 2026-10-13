# `cmake --install` + `find_package(detourlib)`
include(CMakePackageConfigHelpers)
include(GNUInstallDirs)

set(dl_config_dir ${CMAKE_INSTALL_LIBDIR}/cmake/detourlib)
set_target_properties(dl PROPERTIES EXPORT_NAME dl)
install(TARGETS dl EXPORT detourlib-targets FILE_SET HEADERS)

install(EXPORT detourlib-targets NAMESPACE dl:: DESTINATION ${dl_config_dir})
configure_package_config_file(
  cmake/detourlib-config.cmake.in
  detourlib-config.cmake
  INSTALL_DESTINATION ${dl_config_dir}
)

write_basic_package_version_file(detourlib-config-version.cmake COMPATIBILITY SameMinorVersion ARCH_INDEPENDENT)
install(
  FILES ${PROJECT_BINARY_DIR}/detourlib-config.cmake ${PROJECT_BINARY_DIR}/detourlib-config-version.cmake
  DESTINATION ${dl_config_dir}
)

install(FILES ${PROJECT_SOURCE_DIR}/LICENSE DESTINATION ${CMAKE_INSTALL_DATADIR}/doc/detourlib)
