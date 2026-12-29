//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// UNSUPPORTED: c++03, c++11, c++14, c++17, c++20, c++23

// P2248R8: Enabling list-initialization for algorithms.
// LWG4444: Fix default template arguments for ranges::replace and ranges::replace_if.

#include <algorithm>
#include <cassert>

#include "test_iterators.h"

struct Key {
  int value;
  constexpr bool operator==(const Key&) const = default;
};

struct Record {
  Key key;
  int payload;
  constexpr bool operator==(const Record&) const = default;
};

struct Output {
  Key key;
  double payload;
  constexpr bool operator==(const Output&) const = default;

  constexpr Output& operator=(const Record& input) {
    key     = input.key;
    payload = input.payload;
    return *this;
  }
};

constexpr bool test_replace() {
  Record records[] = {{{1}, 10}, {{2}, 20}};
  auto* end        = records + 2;
  std::replace(records, end, {{1}, 10}, {{3}, 30});
  assert((records[0] == Record{{3}, 30} && records[1] == Record{{2}, 20}));
  std::replace_if(records, end, [](Record r) { return r.key.value == 3; }, {{4}, 40});
  assert((records[0] == Record{{4}, 40} && records[1] == Record{{2}, 20}));

  assert(std::ranges::replace(records, end, {4}, {{5}, 50}, &Record::key) == end);
  assert((records[0] == Record{{5}, 50} && records[1] == Record{{2}, 20}));
  assert(std::ranges::replace(records, {5}, {{6}, 60}, &Record::key) == end);
  assert((records[0] == Record{{6}, 60} && records[1] == Record{{2}, 20}));
  assert(std::ranges::replace_if(records, end, [](Key k) { return k.value == 6; }, {{7}, 70}, &Record::key) == end);
  assert((records[0] == Record{{7}, 70} && records[1] == Record{{2}, 20}));
  assert(std::ranges::replace_if(records, [](Key k) { return k.value == 7; }, {{8}, 80}, &Record::key) == end);
  assert((records[0] == Record{{8}, 80} && records[1] == Record{{2}, 20}));
  return true;
}

constexpr bool test_replace_copy() {
  const Record records[] = {{{1}, 10}, {{2}, 20}};
  const auto* end        = records + 2;
  Output result[2]       = {};
  auto is_one            = [](Key k) { return k.value == 1; };
  auto* out = std::replace_copy_if(records, end, result, [](Record r) { return r.key.value == 1; }, {{3}, 3.5});
  assert(out == result + 2);
  assert((result[0] == Output{{3}, 3.5} && result[1] == Output{{2}, 20}));

  auto r = std::ranges::replace_copy(records, end, result, {1}, {{4}, 4.5}, &Record::key);
  assert(r.in == end && r.out == result + 2);
  assert((result[0] == Output{{4}, 4.5} && result[1] == Output{{2}, 20}));
  r = std::ranges::replace_copy(records, result, {1}, {{5}, 5.5}, &Record::key);
  assert(r.in == end && r.out == result + 2);
  assert((result[0] == Output{{5}, 5.5} && result[1] == Output{{2}, 20}));
  r = std::ranges::replace_copy_if(records, end, result, is_one, {{6}, 6.5}, &Record::key);
  assert(r.in == end && r.out == result + 2);
  assert((result[0] == Output{{6}, 6.5} && result[1] == Output{{2}, 20}));
  r = std::ranges::replace_copy_if(records, result, is_one, {{7}, 7.5}, &Record::key);
  assert(r.in == end && r.out == result + 2);
  assert((result[0] == Output{{7}, 7.5} && result[1] == Output{{2}, 20}));

  // The old value can be list-initialized even with a write-only output iterator.
  auto output = std::ranges::replace_copy(records, cpp20_output_iterator(result), {1}, Output{{8}, 8.5}, &Record::key);
  assert(output.in == end && base(output.out) == result + 2);
  assert((result[0] == Output{{8}, 8.5} && result[1] == Output{{2}, 20}));
  return true;
}

int main(int, char**) {
  test_replace();
  test_replace_copy();
  static_assert(test_replace());
  static_assert(test_replace_copy());
  return 0;
}
