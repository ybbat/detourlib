if(NOT DEFINED ENV{CLANG_REFLECTIONS})
  message(FATAL_ERROR "set CLANG_REFLECTIONS (fork prefix)")
endif()
set(dl_fork "$ENV{CLANG_REFLECTIONS}")

set(CMAKE_CXX_COMPILER "${dl_fork}/bin/clang++")
set(CMAKE_CXX_FLAGS_INIT "-stdlib=libc++")
set(CMAKE_EXE_LINKER_FLAGS_INIT "-stdlib=libc++ -Wl,-rpath,${dl_fork}/lib/x86_64-unknown-linux-gnu")
set(CMAKE_SHARED_LINKER_FLAGS_INIT "-stdlib=libc++ -Wl,-rpath,${dl_fork}/lib/x86_64-unknown-linux-gnu")
