//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// UNSUPPORTED: c++03, c++11, c++14, c++17, c++20, c++23

// <memory>
// P3787R2: List-initialization for uninitialized_fill and uninitialized_fill_n.

#include <cassert>
#include <memory>
#include <ranges>

#include "../counted.h"
#include "test_iterators.h"
#include "test_macros.h"

struct Value {
  int first;
  int second;
  constexpr bool operator==(const Value&) const = default;
};

#ifndef TEST_HAS_NO_EXCEPTIONS
struct ThrowOnCopy {
  static inline int destroyed;
  Counted first;
  int second;

  ThrowOnCopy(int x, int y) : first(x), second(y) {}
  ThrowOnCopy(const ThrowOnCopy&) = default;
  ~ThrowOnCopy() { ++destroyed; }
};
#endif

constexpr void test_fill(auto fill) {
  std::allocator<Value> alloc;
  Value* out = alloc.allocate(3);
  fill(out);
  for (int i = 0; i != 3; ++i)
    assert((out[i] == Value{1, 2}));
  std::destroy_n(out, 3);
  alloc.deallocate(out, 3);

#ifndef TEST_HAS_NO_EXCEPTIONS
  if !consteval {
    Counted::reset();
    Counted::throw_on      = 3; // The braced temporary and two copies succeed.
    ThrowOnCopy::destroyed = 0;
    std::allocator<ThrowOnCopy> throwing_alloc;
    ThrowOnCopy* storage = throwing_alloc.allocate(3);
    try {
      fill(storage);
      assert(false);
    } catch (int e) {
      assert(e == 1);
      assert(Counted::total_objects == 3);
      assert(Counted::total_copies == 2);
      assert(Counted::current_objects == 0);
      assert(ThrowOnCopy::destroyed == 3);
    }
    throwing_alloc.deallocate(storage, 3);
  }
#endif
}

constexpr bool test() {
  test_fill([](auto* first) { std::uninitialized_fill(first, first + 3, {1, 2}); });
  test_fill([](auto* first) { assert(std::uninitialized_fill_n(first, 3, {1, 2}) == first + 3); });
  test_fill([](auto* first) {
    assert(std::ranges::uninitialized_fill(first, sentinel_wrapper(first + 3), {1, 2}) == first + 3);
  });
  test_fill([](auto* first) {
    assert(std::ranges::uninitialized_fill(std::ranges::subrange(first, first + 3), {1, 2}) == first + 3);
  });
  test_fill([](auto* first) { assert(std::ranges::uninitialized_fill_n(first, 3, {1, 2}) == first + 3); });
  return true;
}

int main(int, char**) {
  test();
  static_assert(test());
  return 0;
}
