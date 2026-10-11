## Supported toolchains

Requires reflection (P2996, P3394, P3096, P1306, P3491); only GCC 16 + libstdc++ and Bloomberg's clang-p2996 fork + its libc++ so far.

Note that everything here relies on experimental features, so breakage on updates is expected.

### Tested

| Compiler | Target | Standard Library | #include | import |
| --- | --- | --- | --- | --- |
| GCC 16 | Linux x86-64 | libstdc++ | ✅ | ✅ ²|
| GCC 16 MinGW-w64 | Windows x86-64 (Itanium ABI) | libstdc++ | ✅ | ✅ ²|
| clang-p2996¹ | Linux x86-64 | libc++ | ✅ | ✅ ²|
| clang-p2996¹ clang-cl | Windows x86-64 (MSVC ABI) | libc++ | ✅ | ✅ ² ³|

¹ [bloomberg/clang-p2996](https://github.com/bloomberg/clang-p2996/tree/p2996) with currently unmerged PRs: [#363](https://github.com/bloomberg/clang-p2996/pull/363) (mangling) + [#362](https://github.com/bloomberg/clang-p2996/pull/362) (annotations on function parameters, can cherrypick commit [f3ccc9f...](https://github.com/bloomberg/clang-p2996/pull/362/changes/f3ccc9f9b5c80ba8130949769d896f87e65c32df) specifically).

² Must either use `import std` or have any standard lib header includes before you include/import `dl`. A standard lib header include (even transitively) after the include/import for this library will result in redeclaration errors. This is an issue in both clang and GCC. 

³ clang-cl has no `import std` support on Windows

### Might work, untested

| What | Why |
| --- | --- |
| Native windows builds | same compilers and targets and cross compiled |

### Will not work

| What | Why |
| --- | --- |
| MSVC | No reflection support yet |
| upstream Clang and compilers built on it (Apple Clang, Intel icx, ...) | No reflection support yet |
| EDG and compilers built on it (nvc++, ...) | EDG has experimental reflection support on Compiler Exporer, but no `template for` which we will require |
| GCC + libc++, clang-p2996 + libstdc++ | each `<meta>` uses its own compiler's built-ins |
