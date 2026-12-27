#pragma once

#include <algorithm>
#include <bit>
#include <cstddef>
#include <exception>
#include <meta>
#include <optional>
#include <string>
#include <string_view>
#include <type_traits>
#include <vector>

#include "dl/detail/compat.hpp"
#include "dl/detail/log.hpp"
#include "dl/detail/lookup.hpp"
#include "dl/detail/original.hpp"
#include "dl/detail/reading.hpp"
#include "dl/hook.hpp"

namespace dl::inline v0::detail {
using std::meta::info;

template <info Source, info Hook>
inline constexpr auto where_cached = where_of(Source, Hook);

template <info Source, info Hook>
inline constexpr auto target_cached = [] {
  if constexpr (constexpr auto where = where_cached<Source, Hook>; where.has_value()) {
    constexpr auto name = std::meta::has_template_arguments(Hook) ? template_of(Hook) : Hook;
    return target_of(shape_cached_where<Hook, *where>, same_named_cached<*where, name>);
  } else {
    return std::nullopt;
  }
}();

template <info HookStruct>
inline constexpr auto struct_hooks_cached = std::define_static_array(hooks_of_hs(HookStruct));

template <info Source>
consteval auto hooks_of_source() -> std::vector<info> {
  if (!std::meta::is_namespace(Source))
    return hooks_in(Source);
  std::vector<info> out;
  template for (constexpr auto hook_struct : std::define_static_array(hook_structs_of(Source)))
      out.append_range(struct_hooks_cached<hook_struct>);
  return out;
}

template <info Source>
inline constexpr auto hooks_cached = std::define_static_array(hooks_of_source<Source>());

template <info Source>
consteval auto hook_targets() -> std::vector<info> {
  std::vector<info> out;
  template for (constexpr auto hook : hooks_cached<Source>) out.push_back(target_cached<Source, hook>.value_or(info{}));
  return out;
}

template <info Source>
inline constexpr auto hook_targets_cached = std::define_static_array(hook_targets<Source>());

template <info Source>
consteval auto hook_wheres() -> std::vector<info> {
  std::vector<info> out;
  template for (constexpr auto hook : hooks_cached<Source>) out.push_back(where_cached<Source, hook>.value_or(info{}));
  return out;
}

template <info Source>
inline constexpr auto hook_wheres_cached = std::define_static_array(hook_wheres<Source>());

// workaround for stringifying target names because can't guarantee parent exists so parent_of will crash
template <info Source>
consteval auto target_name_of(info target) -> std::string {
  for (std::size_t i = 0; i < hooks_cached<Source>.size(); i++) {
    if (hook_targets_cached<Source>[i] == target && hook_wheres_cached<Source>[i] != info{}) {
      auto name = qualified_name_of(hook_wheres_cached<Source>[i]);
      name += "::";
      name += simple_name_of(target);
      return name;
    }
  }
  return simple_name_of(target);
}

template <info Source, info Target>
inline constexpr std::string_view target_name = std::define_static_string(target_name_of<Source>(Target));

template <info Source>
consteval auto targets_in() -> std::vector<info> {
  std::vector<info> out;
  for (auto target : hook_targets_cached<Source>) {
    if (target != info{} && std::ranges::find(out, target) == out.end())
      out.push_back(target);
  }
  return out;
}

template <info Source>
consteval auto layers_on(info target) -> std::vector<info> {
  // replace hooks must be innermost layers so append them at end
  std::vector<info> out;
  std::vector<info> replaces;
  for (std::size_t i = 0; i < hooks_cached<Source>.size(); i++) {
    if (hook_targets_cached<Source>[i] == target)
      (when_of(hooks_cached<Source>[i]) == annotations::replace ? replaces : out).push_back(hooks_cached<Source>[i]);
  }
  out.append_range(replaces);
  return out;
}

consteval auto extra_is_last(const shape& hook) -> bool {
  auto last = parameters_of(hook.fn).back();
  return last == hook.result.value_or(info{}) || last == hook.original.value_or(info{});
}

// MSVC returns a class from a member function differently than from a free function, our detour is a free function so
// need a workaround. member_entry is a member function wrapper that member targets are redirected through, which calls
// the original, so the calls match
template <typename Thunk, typename R, typename Self, typename... A>
struct member_entry {
  // using pointer = R (member_entry::*)(A...);

  auto enter(A... a) -> R { return Thunk::template enter<>(reinterpret_cast<Self>(*this), static_cast<A&&>(a)...); }

  template <bool Nothrow>
  static auto call(void* next, Self self, A... a) noexcept(Nothrow) -> R {
    auto* object = reinterpret_cast<member_entry*>(const_cast<std::remove_cvref_t<Self>*>(&self));
    return (object->*std::bit_cast<R (member_entry::*)(A...) noexcept(Nothrow)>(next))(static_cast<A&&>(a)...);
  }
};

template <info Source, info Target, options Opts = options{}, typename Original = [:original_for(Target):]>
struct thunk;

template <info Source, info Target, options Opts, typename R, typename... A>
struct thunk<Source, Target, Opts, original<R, A...>> {
  static constexpr auto layers = std::define_static_array(layers_on<Source>(Target));
  static_assert(std::ranges::count_if(layers, [](info hook) { return when_of(hook) == annotations::replace; }) <= 1,
                "can only have one replace hook per target");

  static inline void* next = nullptr;

  static constexpr bool member_call = msvc_abi && has_implicit_self(Target);

  static auto detour() -> void* {
    if constexpr (member_call)
      return std::bit_cast<void*>(&member_entry<thunk, R, A...>::enter);
    else
      return reinterpret_cast<void*>(&enter<>);
  }

  // enter takes the args by value, layers then takes them by reference so they aren't moved unnecessarily
  template <std::size_t I = 0, bool Nothrow = false>
  static auto enter(A... a) noexcept(Nothrow) -> R {
    return layer<I, Nothrow>(a...);
  }

private:
  template <std::size_t I, bool Nothrow>
  [[gnu::always_inline]] static auto layer(A&... a) noexcept(Nothrow) -> R {
    if constexpr (I == layers.size()) {
      if constexpr (member_call)
        return member_entry<thunk, R, A...>::template call<Nothrow>(next, static_cast<A&&>(a)...);
      else
        return reinterpret_cast<R (*)(A...) noexcept(Nothrow)>(next)(static_cast<A&&>(a)...);
    } else {
      constexpr info hook = layers[I];
      constexpr auto when = when_of(hook);
      if constexpr (when == annotations::before) {
        std::nullptr_t none{};
        call_guarded<hook, false>(none, a...);
        return layer<I + 1, Nothrow>(a...);
      } else if constexpr (when == annotations::replace) {
        original<R, A...> inner{&enter < I + 1, Nothrow || std::meta::is_noexcept(hook) > };
        return call<hook, true>(inner, a...);
      } else if constexpr (std::is_void_v<R>) {
        enter<I + 1, Nothrow>(a...); // note: copies, hook reads args after original has used them
        std::nullptr_t none{};
        call_guarded<hook, true>(none, a...);
      } else {
        R result = enter<I + 1, Nothrow>(a...); // note: copies, hook reads args after original has used them
        if constexpr (std::is_void_v<decltype(call<hook, true>(result, a...))>) {
          call_guarded<hook, true>(result, a...);
          return result;
        } else {
          return call_guarded<hook, true>(result, a...);
        }
      }
    }
  }

  // Last means this is hook is the last use of the arguments (i.e. not a before detour), so by-value args can be moved
  // extra signifies if this is a [[=result]] or original (can only have one)
  template <info Hook, bool Last, typename Extra>
  static auto call(Extra& extra, A&... a) -> decltype(auto) {
    constexpr bool takes_extra = shape_cached<Hook>.result.has_value() || shape_cached<Hook>.original.has_value();
    static_assert(!takes_extra || extra_is_last(shape_cached<Hook>), "[[=result]] or original must be last parameter");

    if constexpr (takes_extra)
      return (&[:Hook:])(static_cast<std::conditional_t<Last, A&&, A&>>(a)..., extra);
    else
      return (&[:Hook:])(static_cast<std::conditional_t<Last, A&&, A&>>(a)...);
  }

#if __cpp_exceptions
  // noinline and cold for this case, makes the hot path basically free
  template <info Hook>
  [[gnu::noinline, gnu::cold]] static void report_current_exception() noexcept {
    try {
      throw; // rethrows active exception
    } catch (const std::exception& e) {
      log(log_of<Source>, {name_of<Hook>, " threw: ", e.what()});
    } catch (...) {
      log(log_of<Source>, {name_of<Hook>, " threw an exception"});
    }
  }
#endif

  // prevent a thrown exception in hook from reaching the target's caller (could likely crash the process)
  // noexcept hooks aren't wrapped, hooks aren't wrapped if disabled in options
  template <info Hook, bool Last, typename Extra>
  [[gnu::always_inline]] static auto call_guarded(Extra& extra, A&... a) -> decltype(call<Hook, Last>(extra, a...)) {
#if __cpp_exceptions
    if constexpr (Opts.catch_exceptions && !std::meta::is_noexcept(Hook)) {
      try {
        return call<Hook, Last>(extra, a...);
      } catch (...) {
        report_current_exception<Hook>();
      }
      if constexpr (!std::is_void_v<decltype(call<Hook, Last>(extra, a...))>)
        return static_cast<Extra&&>(extra);
      else
        return;
    }
#endif
    return call<Hook, Last>(extra, a...);
  }
};

} // namespace dl::inline v0::detail
