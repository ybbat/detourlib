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

- `before` annotation for hooks that run before the target function
- `after` annotation for hooks that run after the target function, with an optional `[[=result]]` argument to give access to the return value of the original function, and can change it if taken by reference
- `replace` annotation for hooks that completely replace the target function, with an optional `dl::original_fn<^^target>` argument that allows you to call the original function from inside your hook
- use `install` to install your hooks using your chosen backend
- targets can be members, static members, or free function in a namespace
- overloads are told apart using the hook's parameters
- hooks are checked against its target at compile time and will error if a hook fits no function or fits multiple functions and there isn't enough information to determine which is correct
- `install` wont install hooks that have already been installed, and will not install onto a target if another target shares that address (this can happen when compilers do ICF)
- `install` is atomic, and will undo partial installs after a failure
- several hooks on one target is supposed, they are composed into one detour at compile time with no runtime cost
- safetyhook backend included, currently any type can be used as a backend as long as it has `hook(void* target, void* detour)` that retruns a RAII hook hadnle (`explicit operator bool`, `trampoline() -> void*`, `enable() -> bool`)
- virtual targets with `[[=dl::symbol{"Module.dll", "mangled name"}]]`
- guards to catch exceptions thrown by hooks (before/after only) so a bug in a hook cannot crash the application (0 runtime cost on hot path, disabled completely on `noexcept` hooks)
- optional log callback to give reason why an install failed, and to report exceptions caught inside a guard

### Planned (in no particular order)
- `auto original` for replace instead of having to write the full `dl::original_fn<^^target> original`
- priority levels to define the order hooks are run if there are multiple defined for one target
- readable compile time errors
- uninstalling or toggling hooks
- extend resolver
- more types of hooks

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
