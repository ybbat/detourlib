## detourlib

Little library that aims to provide a simpler interface on top of a hooking library (the backend, safetyhook for example).

You write a function named after the function it is hooking (the target), specifying what namespace or class that target can be found in, and say if your hook should run before, after, or instead of the target. Then at compile time detourlib uses reflection to match each hook to the exact target, checks that it fits, and builds up the code that runs your hooks around the original. 

The backend still does the actual patching; overwriting the target with a jump to our generated code, keeping a copy of the overwritten instructions, etc.

This is mostly just an example and learning exercise around C++26 reflection, showing how they can be used and how they work.

## Example

```c++
#include <dl/backend/safetyhook.hpp>
#include <dl/dl.hpp>

#include <cstdio>

// This is standing in for whatever target you are hooking
namespace app {
  struct widget {
    int total = 0;
    int add(int a) { return total += a; }
  }
}

using namespace dl::annotations;

struct widget_hooks { // this struct defines hooks for members of app::widget 
  
  [[= before]] void add(this auto& self, int a) {
    std::printf("adding %d to %d\n", a, self.total);
  }
  
  [[= after]] void add(this auto&, int, [[=result]] int& total) {
    total *= 2;
  }
  
};

int main() {
  if (!dl::install<^^widget_hooks, ^^app::widget, dl::backend::safetyhook>())
    return 1;

  app::widget w;
  std::printf("%d\n", w.add(5)); // outputs "adding 5 to 0", returns 10
}
```

## Current/Planned features

### Currently working

- `before`, `after` (+ `[[=result]]` to read/change return value), and `replace` (+ `dl::original_fn<^^target>` to call original func)
- supports targetting: member functions. static functions. free functions. virtual functions with `[[= dl::symbol{"Module.dll", "mangledname"}]]`.
- multiple hooks on single target is composed into a single detour with no run time cost
- `install` is used to install your hooks in an atomic way
- optional logger callback, currently used for reporting why an install failed, and for reporting exceptions if guard enabled.
- by default hooks are guarded so exceptions thrown by a hook do not propagate to the caller which could crash if caller doesn't expect any. if an exception occurs it will be caught and logged. the hot path (where exceptions aren't thrown) is free on linux, +2 instructions on windows. guard is disabled if hook is `noexcept`, or if `catch_exceptions` is set to `false` in the dl options struct (optionally passed to install).
-  `safetyhook` backend included, but others can be implemented and used. a backend is any type with `hook(target, detour)` returning a RAII handle (`explicit operator bool`, `trampoline()`, `enable()`).

### Planned (in no particular order)
- `auto original` for replace instead of having to write the full `dl::original_fn<^^target> original`
- priority levels to define the order hooks are run if there are multiple defined for one target
- readable compile time errors
- uninstalling or toggling hooks
- extend resolver
- more types of hooks

## Costs

### Runtime

See `bench/runtime/` for scenarios. The ASM output for each scenario using a minimal hand written equivalent has been compared against the dl + safetyhook backend equivalent.

`bench/runtime/expected` contains the last run ASM output.

How to read: baseline on left, ours on right. `6 (+6) = 6 (+5)` for example means the baseline was 6 instructions (+ an extra 6 instructions if an exception occured) and dl output 6 instructions (+ an extra 5 instructions if an exception occured).

| Scenario | GCC 16 Linux | Clang 21 Linux | GCC 16 MinGW-w64 | clang-cl 21 MSVC |
| --- | --- | --- | --- | --- |
| `before` | 2 = 2 | 2 = 2 | 2 = 2 | 2 = 2 |
| `after` | 5 = 5 | 5 = 5 | 5 = 5 | 6 = 6 |
| `replace` | 5 = 5 | 5 = 5 | 5 = 5 | 5 = 5 |
| `layers` | 6 = 6 | 6 = 6 | 6 = 6 | 7 = 7 |
| `guarded` | 6 (+6) = 6 (+5) ¹ | 6 (+5) = 6 (+5) | 8 (+7) = 8 (+5) ¹ | 10 (+9) = 10 (+9) |
| `catch_exceptions = false` | 6 = 6 | 6 = 6 | 6 = 6 | 8 = 8 |
| `nontrivial_args` | 53 (+16) = 53 (+14) ¹ | 31 (+9) = 31 (+9) | 48 (+11) = 48 (+10) ¹ | 38 (+17) = 38 (+17) |

¹ GCC try-catch wrapped detours are an extra instruction or two on the cold path than ours. This is because GCC moves the catch block into a separate cold section and then must jump back to the normal path. I believe it's not doing this for dl because they are templates. You can certainly work around this so I obviously wouldn't interpret this as dl being better than optimal hand written code.

### Compile time

Some rough and simple wall time benchmarks for two scenarios can be seen below (run on a 7800X3D). "lots of hooks" is a file with 100 hooks split over 9 hook structs. "large scope" is hooking a target at the bottom of a namespace with 30,000 declarations (windows.h has 27k~ declarations for context). `tests/compile_steps` test the same scenarios with a reduced (25% of default) `fconstexpr-steps` (clang only) to ensure constant evaluation steps don't get bloated. 

| Scenario | GCC 16 Linux | Clang 21 Linux | GCC 16 MinGW-w64 | clang-cl 21 MSVC |
| --- | --- | --- | --- | --- |
| baseline (include library only) | 0.4 s | 0.7 s | 0.5 s | 0.9 s |
| lots of hooks | 1.8 s | 3.2 s | 2.1 s | 3.5 s |
| large scope | 1.0 s | 1.0 s | 1.3 s | 1.2 s |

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
| EDG and compilers built on it (nvc++, ...) | EDG has experimental reflection support on Compiler Exporer, but no `template for` which we require |
| GCC + libc++, clang-p2996 + libstdc++ | each `<meta>` uses its own compiler's built-ins |

## Usage

cmake `FetchContent` usage:

```cmake
include(FetchContent)
FetchContent_Declare(detourlib GIT_REPOSITORY https://github.com/ybbat/detourlib.git GIT_TAG v0.0.4)
FetchContent_MakeAvailable(detourlib)
target_link_libraries(my_target PRIVATE dl::dl)
```

The backend is not fetched automatically, add safetyhook or your own backend as you normally would.
