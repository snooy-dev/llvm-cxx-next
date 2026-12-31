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
//   constexpr void assign_range(R&& rg);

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

static_assert(test_constraints_assign_range<InplaceVector, int, double>());
static_assert(!HasAssignRange<InplaceVector<Explicit>, int[2]>);
static_assert(!HasAssignRange<InplaceVector<std::unique_ptr<int>>, std::unique_ptr<int>[2]>);

// The size and assignability mandates do not affect overload resolution.
struct NonAssignable {
  NonAssignable& operator=(const NonAssignable&) = delete;
};
static_assert(HasAssignRange<InplaceVector<NonAssignable>, NonAssignable[1]>);
static_assert(HasAssignRange<std::inplace_vector<int, 0>, int[1]>);

constexpr bool test() {
  using Input = cpp20_input_iterator<const int*>;
  test_sequence_assign_range<InplaceVector<int>, Input, sentinel_wrapper<Input>>([](auto&) {});
  test_sequence_assign_range<InplaceVector<int>, const int*, const int*>([](auto&) {});

  std::inplace_vector<int, 0> zero;
  zero.assign_range(std::array<int, 0>{});
  assert(zero.empty());

  std::inplace_vector<int, 3> v = {9};
  short a[]                     = {1, 2, 3};
  static_assert(std::same_as<decltype(v.assign_range(a)), void>);
  v.assign_range(a);
  assert(std::ranges::equal(v, a));
  v.assign_range(std::array{4, 5, 6});
  assert(std::ranges::equal(v, std::array{4, 5, 6}));
  v.assign_range(std::span<short>(a, 2));
  assert(std::ranges::equal(v, std::array{1, 2}));
  v.assign_range(std::span<short>());
  assert(v.empty());
  return true;
}

int main(int, char**) {
  test();
  static_assert(test());

  std::vector<bool> bits            = {true, false, true};
  std::inplace_vector<int, 3> proxy = {9, 9};
  proxy.assign_range(bits);
  assert(std::ranges::equal(proxy, std::array{1, 0, 1}));

  std::unique_ptr<int> src[] = {std::make_unique<int>(7), std::make_unique<int>(9)};
  std::inplace_vector<std::unique_ptr<int>, 2> moved;
  moved.emplace_back(std::make_unique<int>(42));
  moved.assign_range(src | std::views::as_rvalue);
  assert(!src[0] && !src[1]);
  assert(moved.size() == 2 && *moved[0] == 7 && *moved[1] == 9);
  return 0;
}
