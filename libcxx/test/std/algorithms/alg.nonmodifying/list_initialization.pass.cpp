//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// UNSUPPORTED: c++03, c++11, c++14, c++17, c++20, c++23

// <algorithm>
//
// P2248R8: Enabling list-initialization for algorithms

#include <algorithm>
#include <cassert>
#include <functional>
#include <iterator>
#include <utility>

using Pair = std::pair<int, int>;

struct Entry {
  Pair key;
};

constexpr bool test() {
  Pair values[]   = {{1, 2}, {3, 4}, {3, 4}, {5, 6}};
  auto last       = std::end(values);
  Entry entries[] = {{{1, 2}}, {{3, 4}}, {{3, 4}}, {{5, 6}}};
  auto entry_last = std::end(entries);

  assert(std::count(values, last, {3, 4}) == 2);
  assert(std::ranges::count(entries, entry_last, {3, 4}, &Entry::key) == 2);
  assert(std::ranges::count(entries, {3, 4}, &Entry::key) == 2);

  assert(std::search_n(values, last, 2, {3, 4}) == values + 1);
  assert(std::search_n(values, last, 2, {3, 4}, std::equal_to{}) == values + 1);

  auto found = std::ranges::search_n(entries, entry_last, 2, {3, 4}, {}, &Entry::key);
  assert(found.begin() == entries + 1 && found.end() == entries + 3);
  found = std::ranges::search_n(entries, 2, {3, 4}, {}, &Entry::key);
  assert(found.begin() == entries + 1 && found.end() == entries + 3);

  assert(std::ranges::contains(entries, entry_last, {3, 4}, &Entry::key));
  assert(!std::ranges::contains(entries, {2, 3}, &Entry::key));

  auto subtract = [](Pair lhs, Pair rhs) { return Pair{lhs.first - rhs.first, lhs.second - rhs.second}; };
  assert((std::ranges::fold_left(values, last, {10, 20}, subtract) == Pair{-2, 4}));
  assert((std::ranges::fold_left(values, {10, 20}, subtract) == Pair{-2, 4}));
  assert((std::ranges::fold_right(values, last, {10, 20}, subtract) == Pair{6, 16}));
  assert((std::ranges::fold_right(values, {10, 20}, subtract) == Pair{6, 16}));

  auto folded = std::ranges::fold_left_with_iter(values, last, {10, 20}, subtract);
  assert((folded.in == last && folded.value == Pair{-2, 4}));
  folded = std::ranges::fold_left_with_iter(values, {10, 20}, subtract);
  assert((folded.in == last && folded.value == Pair{-2, 4}));

  return true;
}

int main(int, char**) {
  test();
  static_assert(test());
  return 0;
}
