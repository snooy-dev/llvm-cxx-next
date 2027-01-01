//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// REQUIRES: std-at-least-c++26
// UNSUPPORTED: libcpp-has-no-incomplete-pstl

// <memory>
// P3179R9: ranges::uninitialized_fill and ranges::uninitialized_fill_n with an execution policy.

#include <cassert>
#include <concepts>
#include <execution>
#include <memory>
#include <ranges>
#include <span>
#include <type_traits>

#include "test_execution_policies.h"
#include "test_iterators.h"

using Fill    = decltype(std::ranges::uninitialized_fill);
using FillN   = decltype(std::ranges::uninitialized_fill_n);
using Seq     = decltype((std::execution::seq));
using End     = sentinel_wrapper<int*>;
using Sized   = std::ranges::subrange<int*, End, std::ranges::subrange_kind::sized>;
using Unsized = std::ranges::subrange<int*, End>;

static_assert(std::invocable<Fill, Seq, int*, sized_sentinel<int*>, int>);
static_assert(!std::invocable<Fill, Seq, int*, End, int>);
static_assert(std::invocable<Fill, Seq, Sized, int>);
static_assert(!std::invocable<Fill, Seq, Unsized, int>);

using Forward  = forward_sized_iterator<>;
using IotaIter = std::ranges::iterator_t<std::ranges::iota_view<int, int>>;
struct Invalid {};

static_assert(!std::invocable<Fill, int, int*, int*, int>);
static_assert(!std::invocable<Fill, int, Sized, int>);
static_assert(!std::invocable<FillN, int, int*, int, int>);
static_assert(!std::invocable<Fill, Seq, Forward, Forward, int>);
static_assert(!std::invocable<Fill, Seq, std::ranges::subrange<Forward>, int>);
static_assert(!std::invocable<FillN, Seq, Forward, int, int>);
static_assert(!std::invocable<Fill, Seq, IotaIter, IotaIter, int>);
static_assert(!std::invocable<Fill, Seq, std::ranges::iota_view<int, int>, int>);
static_assert(!std::invocable<FillN, Seq, IotaIter, int, int>);
static_assert(!std::invocable<Fill, Seq, int*, int*, Invalid>);
static_assert(!std::invocable<Fill, Seq, Sized, Invalid>);
static_assert(!std::invocable<FillN, Seq, int*, int, Invalid>);

struct Storage {
  int* first;
  int* begin() const { return first; }
  int* end() const { return first + 2; }
};

static_assert(std::same_as<std::invoke_result_t<Fill, Seq, Storage&, int>, int*>);
static_assert(std::same_as<std::invoke_result_t<Fill, Seq, Storage, int>, std::ranges::dangling>);
static_assert(std::same_as<std::invoke_result_t<Fill, Seq, Sized, int>, int*>);

struct Value {
  int value;
  explicit Value(int n) : value(n) {}
  Value(const Value&) = delete;
  void operator&()    = delete;
};

int main(int, char**) {
  test_execution_policies([](auto&& policy) {
    std::allocator<Value> alloc;
    Value* p   = alloc.allocate(3);
    using Iter = random_access_iterator<Value*>;
    auto check = [&](int expected) {
      for (int i = 0; i != 3; ++i)
        assert(p[i].value == expected);
      std::destroy_n(p, 3);
    };

    auto end = std::ranges::uninitialized_fill(policy, Iter(p), sized_sentinel(Iter(p + 3)), 42);
    static_assert(std::same_as<decltype(end), Iter>);
    assert(end == Iter(p + 3));
    check(42);

    auto last = std::ranges::uninitialized_fill(policy, std::ranges::subrange(p, sentinel_wrapper(p + 3), 3), 43);
    assert(last == p + 3);
    check(43);

    auto result = std::ranges::uninitialized_fill_n(policy, Iter(p), 3, 44);
    static_assert(std::same_as<decltype(result), Iter>);
    assert(result == Iter(p + 3));
    check(44);

    assert(std::ranges::uninitialized_fill(policy, p, p, 1) == p);
    auto empty = std::span<Value>(p, 0);
    assert(std::ranges::uninitialized_fill(policy, empty, 1) == empty.end());
    assert(std::ranges::uninitialized_fill_n(policy, p, 0, 1) == p);
    alloc.deallocate(p, 3);
  });

  std::allocator<int> alloc;
  int* p = alloc.allocate(2);
  std::ranges::uninitialized_fill(std::execution::seq, Storage{p}, 7);
  assert(p[0] == 7 && p[1] == 7);
  std::destroy_n(p, 2);

  const int* first = p;
  assert(std::ranges::uninitialized_fill_n(std::execution::seq, first, 2, 8) == first + 2);
  assert(first[0] == 8 && first[1] == 8);
  std::destroy_n(first, 2);
  alloc.deallocate(p, 2);
  return 0;
}
