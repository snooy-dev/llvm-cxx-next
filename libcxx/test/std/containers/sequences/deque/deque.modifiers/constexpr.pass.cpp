//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// UNSUPPORTED: c++03, c++11, c++14, c++17, c++20, c++23

// <deque>

#include <cassert>
#include <deque>

#include "test_allocator.h"

constexpr bool test() {
  {
    std::deque<int> d;
    assert(d.empty());
    assert(d.size() == 0);
  }
  test_allocator_statistics stats;
  {
    std::deque<int, test_allocator<int>> d{test_allocator<int>(&stats)};
    const int n = 42;
    d.push_back(n);
    d.push_front(1);
    assert(d.front() == 1);
    assert(d.back() == 42);
    d[1] = 2;
    d.push_front(n);
    d.push_back(3);
    const auto& c = d;
    assert(c.size() == 4);
    assert(c.front() == 42);
    assert(c[1] == 1);
    assert(c[2] == 2);
    assert(c.back() == 3);
    assert(stats.alloc_count > 0);
  }
  assert(stats.alloc_count == 0);
  assert(stats.allocated_bytes == 0);
  return true;
}

// Grow across block boundaries with relatively few elements.
struct Large {
  int value;
  int& live;
  char padding[256] = {};

  constexpr Large(int v, int& count) : value(v), live(count) { ++live; }
  constexpr ~Large() { --live; }
};

constexpr bool test_growth() {
  int live = 0;
  {
    std::deque<Large> d;
    for (int i = 0; i < 120; ++i)
      d.emplace_back(i, live);
    for (int i = 1; i <= 17; ++i)
      d.emplace_front(-i, live);
    for (int i = 120; i < 210; ++i)
      d.emplace_back(i, live);
    assert(d.size() == 227);
    assert(live == 227);
    for (int i = 0; i < 227; ++i)
      assert(d[i].value == i - 17);
    for (int i = 0; i < 70; ++i) {
      d.pop_front();
      d.pop_back();
    }
    assert(live == 87);
    assert(d.front().value == 53);
    assert(d.back().value == 139);
    d.clear();
    assert(live == 0);
    assert(d.empty());
    d.emplace_front(42, live);
    assert(d.back().value == 42);
  }
  assert(live == 0);
  return true;
}

int main(int, char**) {
  assert(test());
  static_assert(test());
  assert(test_growth());
  static_assert(test_growth());
  return 0;
}
