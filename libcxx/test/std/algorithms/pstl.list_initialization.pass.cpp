//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// UNSUPPORTED: c++03, c++11, c++14, c++17, c++20, c++23
// UNSUPPORTED: libcpp-has-no-incomplete-pstl

// <algorithm>
// P2248R8: Enabling list-initialization for algorithms

#include <algorithm>
#include <cassert>
#include <execution>
#include <functional>

struct Point {
  int x, y;
  bool operator==(const Point&) const = default;
};

int main(int, char**) {
  const auto& policy = std::execution::seq;
  Point a[]          = {{}, {1, 2}, {1, 2}};
  Point out[3];
  auto last = a + 3;
  assert(std::find(policy, a, last, {1, 2}) == a + 1);
  assert(std::count(policy, a, last, {1, 2}) == 2);
  assert(std::search_n(policy, a, last, 2, {1, 2}) == a + 1);
  assert(std::search_n(policy, a, last, 2, {1, 2}, std::equal_to{}) == a + 1);

  std::fill(policy, a, last, {3, 4});
  assert(std::fill_n(policy, a, 1, {1, 2}) == a + 1);
  std::replace(policy, a, last, {3, 4}, {5, 6});
  auto is_first = [](Point p) { return p.x == 1; };
  std::replace_copy_if(policy, a, last, out, is_first, {7, 8});
  assert((out[0] == Point{7, 8} && out[1] == Point{5, 6} && out[2] == Point{5, 6}));
  std::replace_if(policy, a, last, is_first, {9, 10});
  assert(std::remove_copy(policy, a, last, out, {5, 6}) == out + 1);
  assert((out[0] == Point{9, 10}));
  assert(std::remove(policy, a, last, {5, 6}) == a + 1);
  assert((a[0] == Point{9, 10}));
  return 0;
}
