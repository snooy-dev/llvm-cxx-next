//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// REQUIRES: std-at-least-c++26

// <functional>

// template<auto f, class... Args>
//   constexpr unspecified bind_back(Args&&...);

#include <functional>

#include <cassert>
#include <concepts>
#include <memory>
#include <tuple>
#include <type_traits>
#include <utility>

#include "types.h"

constexpr int sub(int a, int b) noexcept { return a - b; }

constexpr int read_value(std::allocator_arg_t, int n) { return n; }

struct Member {
  int value;
  constexpr int subtract(int n) const { return value - n; }
};

struct Forward {
  constexpr int operator()(int&, int&) const& noexcept { return 1; }
  constexpr int operator()(int&, const int&) const& { return 2; }
  constexpr int operator()(int&&, int&&) const& { return 3; }
  constexpr int operator()(int&&, const int&&) const& noexcept { return 4; }
};

constexpr bool test() {
  auto unbound = std::bind_back<sub>();
  assert(unbound(7, 2) == 5);
  static_assert(noexcept(unbound(7, 2)));
  static_assert(!std::invocable<decltype(unbound), int>);

  int n  = 2;
  auto f = std::bind_back<sub>(n);
  n      = 9;
  assert(f(7) == 5);
  static_assert(std::same_as<decltype(f), decltype(std::bind_back<sub>(2))>);
  static_assert(!std::invocable<decltype(f), int, int>);
  static_assert(!std::invocable<decltype(f), void*>);

  constexpr int k = 17;
  assert(std::bind_back<read_value>(std::allocator_arg_t{}, k)() == 17);
  assert(std::bind_back<read_value>(std::allocator_arg, k)() == 17);

  auto make = std::bind_back<MakeTuple{}>(3, 4);
  assert(make(1, 2) == std::make_tuple(1, 2, 3, 4));
  assert(make() == std::make_tuple(3, 4));

  Member m{7};
  auto data = std::bind_back<&Member::value>();
  static_assert(std::same_as<decltype(data(m)), int&>);
  data(m) = 8;
  assert(std::bind_back<&Member::subtract>(2)(std::ref(m)) == 6);
  auto bound_data = std::bind_back<&Member::value>(std::ref(m));
  assert(&bound_data() == &m.value);

  auto increment = std::bind_back<[](auto& x) { return ++x; }>(1);
  assert(increment() == 2);
  assert(increment() == 3);

  auto g = std::bind_back<Forward{}>(0);
  assert(g(n) == 1);
  assert(std::as_const(g)(n) == 2);
  assert(std::move(g)(0) == 3);
  assert(std::move(std::as_const(g))(0) == 4);
  static_assert(noexcept(g(n)));
  static_assert(!noexcept(std::as_const(g)(n)));
  static_assert(!noexcept(std::move(g)(0)));
  static_assert(noexcept(std::move(std::as_const(g))(0)));

  struct MoveOnly {
    constexpr MoveOnly()           = default;
    constexpr MoveOnly(MoveOnly&&) = default;
  };
  auto consume = std::bind_back<[](MoveOnly) { return true; }>(MoveOnly{});
  static_assert(!std::is_copy_constructible_v<decltype(consume)>);
  static_assert(!std::invocable<decltype(consume)&>);
  assert(std::move(consume)());

  return true;
}

int main(int, char**) {
  test();
  static_assert(test());
  return 0;
}
