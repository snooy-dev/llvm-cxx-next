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
  Pair values[] = {{1, 2}, {3, 4}, {3, 4}, {5, 6}};
  auto last     = std::end(values);
  assert(std::lower_bound(values, last, {3, 4}) == values + 1);
  assert(std::lower_bound(values, last, {3, 4}, std::less{}) == values + 1);
  assert(std::upper_bound(values, last, {3, 4}) == values + 3);
  assert(std::upper_bound(values, last, {3, 4}, std::less{}) == values + 3);
  assert(std::binary_search(values, last, {3, 4}));
  assert(!std::binary_search(values, last, {2, 3}, std::less{}));
  assert(std::equal_range(values, last, {3, 4}) == std::make_pair(values + 1, values + 3));
  assert(std::equal_range(values, last, {3, 4}, std::less{}) == std::make_pair(values + 1, values + 3));

  Entry entries[] = {{{1, 2}}, {{3, 4}}, {{3, 4}}, {{5, 6}}};
  auto entry_last = std::end(entries);
  assert(std::ranges::lower_bound(entries, entry_last, {3, 4}, {}, &Entry::key) == entries + 1);
  assert(std::ranges::lower_bound(entries, {3, 4}, {}, &Entry::key) == entries + 1);
  assert(std::ranges::upper_bound(entries, entry_last, {3, 4}, {}, &Entry::key) == entries + 3);
  assert(std::ranges::upper_bound(entries, {3, 4}, {}, &Entry::key) == entries + 3);
  assert(std::ranges::binary_search(entries, entry_last, {3, 4}, {}, &Entry::key));
  assert(!std::ranges::binary_search(entries, {2, 3}, {}, &Entry::key));
  auto bounds = std::ranges::equal_range(entries, entry_last, {3, 4}, {}, &Entry::key);
  assert(bounds.begin() == entries + 1 && bounds.end() == entries + 3);
  bounds = std::ranges::equal_range(entries, {3, 4}, {}, &Entry::key);
  assert(bounds.begin() == entries + 1 && bounds.end() == entries + 3);

  return true;
}

int main(int, char**) {
  test();
  static_assert(test());
  return 0;
}
