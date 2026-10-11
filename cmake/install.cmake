# `cmake --install` + `find_package(detourlib)`
include(CMakePackageConfigHelpers)
include(GNUInstallDirs)

set(dl_config_dir ${CMAKE_INSTALL_LIBDIR}/cmake/detourlib)
set_target_properties(dl PROPERTIES EXPORT_NAME dl)
install(TARGETS dl EXPORT detourlib-targets FILE_SET HEADERS)

if(DL_MODULE)
  set_target_properties(dl_module PROPERTIES EXPORT_NAME module)
  install(
    TARGETS dl_module
    EXPORT detourlib-targets
    ARCHIVE
    FILE_SET CXX_MODULES DESTINATION ${CMAKE_INSTALL_DATADIR}/detourlib/modules
  )
endif()

install(EXPORT detourlib-targets NAMESPACE dl:: DESTINATION ${dl_config_dir} CXX_MODULES_DIRECTORY cxx-modules)
configure_package_config_file(
  cmake/detourlib-config.cmake.in
  detourlib-config.cmake
  INSTALL_DESTINATION ${dl_config_dir}
)

if(NOT DL_MODULE)
  set(dl_arch_independent ARCH_INDEPENDENT)
endif()
write_basic_package_version_file(detourlib-config-version.cmake COMPATIBILITY SameMinorVersion ${dl_arch_independent})
install(
  FILES ${PROJECT_BINARY_DIR}/detourlib-config.cmake ${PROJECT_BINARY_DIR}/detourlib-config-version.cmake
  DESTINATION ${dl_config_dir}
)

install(FILES ${PROJECT_SOURCE_DIR}/LICENSE DESTINATION ${CMAKE_INSTALL_DATADIR}/doc/detourlib)
