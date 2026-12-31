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
//   constexpr void append_range(R&& rg);

#include <inplace_vector>

#include <algorithm>
#include <array>
#include <cassert>
#include <concepts>
#include <memory>
#include <ranges>
#include <span>
#include <vector>

#include "../../insert_range_sequence_containers.h"
#include "test_iterators.h"

template <class T>
using InplaceVector = std::inplace_vector<T, 32>;

struct Explicit {
  explicit Explicit(int);
};

static_assert(test_constraints_append_range<InplaceVector, int, double>());
static_assert(!HasAppendRange<InplaceVector<Explicit>, int[2]>);
static_assert(!HasAppendRange<InplaceVector<std::unique_ptr<int>>, std::unique_ptr<int>[2]>);

constexpr bool test() {
  using Input = cpp20_input_iterator<const int*>;
  test_sequence_append_range<InplaceVector<int>, Input, sentinel_wrapper<Input>>([](auto&) {});
  test_sequence_append_range<InplaceVector<int>, const int*, const int*>([](auto&) {});

  std::inplace_vector<int, 0> zero;
  zero.append_range(std::array<int, 0>{});
  assert(zero.empty());

  std::inplace_vector<int, 6> v = {1};
  auto first                    = v.begin();
  short a[]                     = {2, 3};
  static_assert(std::same_as<decltype(v.append_range(a)), void>);
  v.append_range(a);
  v.append_range(v);
  v.append_range(std::span<int>());
  assert(v.begin() == first && v.size() == 6);
  assert(std::ranges::equal(v, std::array{1, 2, 3, 1, 2, 3}));

  std::inplace_vector<int, 5> odds = {1, 2, 3};
  odds.append_range(odds | std::views::filter([](int i) { return i % 2 == 1; }));
  assert(std::ranges::equal(odds, std::array{1, 2, 3, 1, 3}));
  return true;
}

int main(int, char**) {
  test();
  static_assert(test());
  test_sequence_append_range_emplace_constructible<InplaceVector>();

  std::vector<bool> bits            = {true, false};
  std::inplace_vector<int, 3> proxy = {7};
  proxy.append_range(bits);
  assert(std::ranges::equal(proxy, std::array{7, 1, 0}));

  std::unique_ptr<int> src[] = {std::make_unique<int>(7), std::make_unique<int>(9)};
  std::inplace_vector<std::unique_ptr<int>, 2> moved;
  moved.append_range(src | std::views::as_rvalue);
  assert(!src[0] && !src[1]);
  assert(moved.size() == 2 && *moved[0] == 7 && *moved[1] == 9);
  return 0;
}
