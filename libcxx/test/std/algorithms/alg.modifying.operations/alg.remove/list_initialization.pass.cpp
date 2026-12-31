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
#include <iterator>
#include <utility>

using Pair = std::pair<int, int>;

struct Entry {
  Pair key;
};

constexpr bool test() {
  Pair values[] = {{1, 2}, {3, 4}, {5, 6}, {3, 4}};
  Pair result[4];
  assert(std::remove_copy(values, std::end(values), result, {3, 4}) == result + 2);
  assert((result[0] == Pair{1, 2} && result[1] == Pair{5, 6}));
  assert(std::remove(values, std::end(values), {3, 4}) == values + 2);
  assert((values[0] == Pair{1, 2} && values[1] == Pair{5, 6}));

  Entry entries[] = {{{1, 2}}, {{3, 4}}, {{5, 6}}, {{3, 4}}};
  Entry copy[4];
  auto copied = std::ranges::remove_copy(entries, std::end(entries), copy, {3, 4}, &Entry::key);
  assert(copied.in == std::end(entries) && copied.out == copy + 2);
  assert((copy[0].key == Pair{1, 2} && copy[1].key == Pair{5, 6}));
  copied = std::ranges::remove_copy(entries, copy, {1, 2}, &Entry::key);
  assert(copied.in == std::end(entries) && copied.out == copy + 3);
  assert((copy[0].key == Pair{3, 4} && copy[1].key == Pair{5, 6} && copy[2].key == Pair{3, 4}));

  auto removed = std::ranges::remove(entries, std::end(entries), {3, 4}, &Entry::key);
  assert(removed.begin() == entries + 2 && removed.end() == std::end(entries));
  assert((entries[0].key == Pair{1, 2} && entries[1].key == Pair{5, 6}));

  auto remaining = std::ranges::subrange(entries, removed.begin());
  removed        = std::ranges::remove(remaining, {1, 2}, &Entry::key);
  assert(removed.begin() == entries + 1 && removed.end() == entries + 2);
  assert((entries[0].key == Pair{5, 6}));

  return true;
}

int main(int, char**) {
  test();
  static_assert(test());
  return 0;
}
