//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// UNSUPPORTED: c++03, c++11, c++14, c++17, c++20, c++23
// REQUIRES: c++experimental

// template<container-compatible-range<T> R>
//   constexpr inplace_vector(from_range_t, R&& rg);

#include <inplace_vector>

#include <array>
#include <cassert>
#include <memory>
#include <ranges>
#include <span>
#include <type_traits>
#include <vector>

struct Explicit {
  explicit Explicit(int);
};

using V = std::inplace_vector<int, 3>;
static_assert(!std::is_constructible_v<V, std::from_range_t, int>);
static_assert(!std::is_constructible_v<std::inplace_vector<Explicit, 3>, std::from_range_t, int (&)[3]>);
static_assert(!std::is_constructible_v<std::inplace_vector<std::unique_ptr<int>, 2>,
                                       std::from_range_t,
                                       std::unique_ptr<int> (&)[2]>);

// LWG 4396 is a mandate on construction, not an overload constraint.
static_assert(std::is_constructible_v<V, std::from_range_t, int (&)[4]>);

constexpr bool test() {
  int a[] = {3, 1, 4};
  V v(std::from_range, a);
  assert(v.size() == 3 && v[0] == 3 && v[1] == 1 && v[2] == 4);
  V fixed(std::from_range, std::span{a});
  assert(fixed.size() == 3 && fixed.back() == 4);
  V smaller = {std::from_range, std::array{5, 8}};
  assert(smaller.size() == 2 && smaller[0] == 5 && smaller[1] == 8);
  std::inplace_vector<int, 0> empty(std::from_range, std::array<int, 0>{});
  assert(empty.empty());
  V dynamic(std::from_range, std::span<int>(a, 2));
  assert(dynamic.size() == 2 && dynamic[0] == 3 && dynamic[1] == 1);
  return true;
}

int main(int, char**) {
  test();
  static_assert(test());

  std::vector<bool> bits = {true, false, true};
  V proxy(std::from_range, bits);
  assert(proxy.size() == 3 && proxy[0] == 1 && proxy[1] == 0 && proxy[2] == 1);

  std::unique_ptr<int> src[] = {std::make_unique<int>(7), std::make_unique<int>(9)};
  std::inplace_vector<std::unique_ptr<int>, 2> moved(std::from_range, src | std::views::as_rvalue);
  assert(!src[0] && !src[1]);
  assert(moved.size() == 2 && *moved[0] == 7 && *moved[1] == 9);
  return 0;
}
