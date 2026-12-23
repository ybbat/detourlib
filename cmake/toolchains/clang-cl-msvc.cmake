if(NOT DEFINED ENV{CLANG_REFLECTIONS} OR NOT DEFINED ENV{WINSYSROOT})
  message(FATAL_ERROR "set CLANG_REFLECTIONS (fork prefix) and WINSYSROOT (Windows sdk)")
endif()
set(dl_fork "$ENV{CLANG_REFLECTIONS}")
set(dl_sysroot "$ENV{WINSYSROOT}")

set(CMAKE_SYSTEM_NAME Windows)
set(CMAKE_SYSTEM_PROCESSOR AMD64)
set(CMAKE_CXX_COMPILER "${dl_fork}/bin/clang-cl")
set(CMAKE_C_COMPILER "${dl_fork}/bin/clang-cl")
set(CMAKE_LINKER "${dl_fork}/bin/lld-link")
set(CMAKE_MSVC_RUNTIME_LIBRARY MultiThreadedDLL)
string(
  JOIN " "
  CMAKE_CXX_FLAGS_INIT
  "/winsysroot ${dl_sysroot}"
  "/EHsc"
  "/clang:-nostdinc++"
  "/clang:-isystem${dl_fork}/windows-msvc/include/c++/v1"
  "-D_CRT_STDIO_ISO_WIDE_SPECIFIERS"
)
set(CMAKE_C_FLAGS_INIT "/winsysroot ${dl_sysroot}")
set(CMAKE_EXE_LINKER_FLAGS_INIT "/winsysroot:${dl_sysroot}")
set(CMAKE_CXX_STANDARD_LIBRARIES "${dl_fork}/windows-msvc/lib/libc++.lib msvcprt.lib")

find_program(dl_wine wine)
if(dl_wine)
  set(
    CMAKE_CROSSCOMPILING_EMULATOR
    ${CMAKE_COMMAND}
    -E
    env
    WINEDEBUG=-all
    ${dl_wine}
  )
endif()
