## Supported toolchains

Requires reflection (P2996, P3394, P3096, P1306, P3491); only GCC 16 + libstdc++ and Bloomberg's clang-p2996 fork + its libc++ so far.

Note that everything here relies on experimental features, so breakage on updates is expected.

### Tested

| Compiler | Target | Standard Library |
| --- | --- | --- |
| GCC 16 | Linux x86-64 | libstdc++ |
| GCC 16 MinGW-w64 | Windows x86-64 (Itanium ABI) | libstdc++ |
| clang-p2996¹ | Linux x86-64 | libc++ |
| clang-p2996¹ clang-cl | Windows x86-64 (MSVC ABI) | libc++ |

¹ [bloomberg/clang-p2996](https://github.com/bloomberg/clang-p2996/tree/p2996) with currently unmerged PRs: [#363](https://github.com/bloomberg/clang-p2996/pull/363) (mangling) + [#362](https://github.com/bloomberg/clang-p2996/pull/362) (annotations on function parameters, can cherrypick commit [f3ccc9f...](https://github.com/bloomberg/clang-p2996/pull/362/changes/f3ccc9f9b5c80ba8130949769d896f87e65c32df) specifically).

No module provided at this point, support just isn't there yet and it would add a lot of boilerplate for not much value. A wrapper dl.cppm would work if you require a module, it would need to include the standard headers and then `export { #include <dl/dl.hpp> }`.

### Might work, untested

| What | Why |
| --- | --- |
| Native windows builds | same compilers and targets as cross compiled |
| GCC 16, other targets | should work as far as I know |
| clang-p2996, other targets | will have to build libc++ using the fork but should work |

### Will not work

| What | Why |
| --- | --- |
| MSVC | No reflection support yet |
| upstream Clang and compilers built on it (Apple Clang, Intel icx, ...) | No reflection support yet |
| EDG and compilers built on it (nvc++, ...) | EDG has experimental reflection support on Compiler Exporer, but no `template for` which we will require |
| GCC + libc++, clang-p2996 + libstdc++ | each `<meta>` uses its own compiler's built-ins |
