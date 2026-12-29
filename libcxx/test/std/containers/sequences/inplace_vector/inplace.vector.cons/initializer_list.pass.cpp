//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// UNSUPPORTED: c++03, c++11, c++14, c++17, c++20, c++23
// REQUIRES: c++experimental

// constexpr inplace_vector(initializer_list<T> il);

#include <inplace_vector>

#include <cassert>
#include <initializer_list>
#include <type_traits>

constexpr bool test() {
  using V = std::inplace_vector<int, 4>;
  static_assert(noexcept(V{}));
  static_assert(!noexcept(V({})));
  static_assert(std::is_convertible_v<std::initializer_list<int>, V>);

  V empty = {};
  assert(empty.empty());
  V from_empty(std::initializer_list<int>{});
  assert(from_empty.empty());
  std::inplace_vector<int, 0> zero(std::initializer_list<int>{});
  assert(zero.empty());

  V one{3};
  assert(one.size() == 1 && one[0] == 3);
  V two = {3, 7};
  assert(two.size() == 2 && two[0] == 3 && two[1] == 7);
  V full{9, 2, 8, 1};
  assert(full.size() == full.capacity() && full[0] == 9 && full[1] == 2 && full[2] == 8 && full[3] == 1);
  return true;
}

struct CopyOnly {
  int value;
  explicit CopyOnly(int n) : value(n) {}
  CopyOnly(const CopyOnly&)            = default;
  CopyOnly(CopyOnly&&)                 = delete;
  CopyOnly& operator=(const CopyOnly&) = delete;
};

struct NonCopyable {
  NonCopyable(const NonCopyable&) = delete;
};

int main(int, char**) {
  test();
  static_assert(test());

  std::inplace_vector<NonCopyable, 1> empty{};
  assert(empty.empty());

  std::initializer_list<CopyOnly> input = {CopyOnly(3), CopyOnly(7)};
  std::inplace_vector<CopyOnly, 3> v    = input;
  assert(v.size() == 2 && v[0].value == 3 && v[1].value == 7);
  v[0].value = 8;
  assert(input.begin()->value == 3);
  return 0;
}
