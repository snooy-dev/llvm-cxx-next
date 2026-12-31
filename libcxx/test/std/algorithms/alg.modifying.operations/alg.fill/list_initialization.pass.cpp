//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// UNSUPPORTED: c++03, c++11, c++14, c++17, c++20, c++23

// P2248R8: Enabling list-initialization for algorithms.

#include <algorithm>
#include <cassert>

#include "test_iterators.h"

struct Value {
  int first;
  int second;
  constexpr bool operator==(const Value&) const = default;
};

constexpr bool test() {
  Value values[2] = {};
  auto* end       = values + 2;
  std::fill(values, end, {1, 2});
  assert((values[0] == Value{1, 2} && values[1] == Value{1, 2}));
  assert(std::fill_n(values, 1, {3, 4}) == values + 1);
  assert((values[0] == Value{3, 4} && values[1] == Value{1, 2}));
  assert(std::ranges::fill(values, end, {5, 6}) == end);
  assert((values[0] == Value{5, 6} && values[1] == Value{5, 6}));
  assert(std::ranges::fill(values, {7, 8}) == end);
  assert((values[0] == Value{7, 8} && values[1] == Value{7, 8}));
  assert(std::ranges::fill_n(values, 1, {9, 10}) == values + 1);
  assert((values[0] == Value{9, 10} && values[1] == Value{7, 8}));

  // An output iterator without a readable value type can still deduce the value argument.
  assert(base(std::fill_n(cpp17_output_iterator(values), 1, Value{11, 12})) == values + 1);
  assert(base(std::ranges::fill_n(cpp20_output_iterator(values + 1), 1, Value{13, 14})) == end);
  assert((values[0] == Value{11, 12} && values[1] == Value{13, 14}));
  return true;
}

int main(int, char**) {
  test();
  static_assert(test());
  return 0;
}
