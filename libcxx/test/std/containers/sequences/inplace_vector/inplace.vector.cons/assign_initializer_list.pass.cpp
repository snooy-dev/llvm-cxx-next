//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// UNSUPPORTED: c++03, c++11, c++14, c++17, c++20, c++23
// REQUIRES: c++experimental

// constexpr void assign(initializer_list<T> il);

#include <inplace_vector>

#include <cassert>
#include <initializer_list>
#include <type_traits>

constexpr bool test() {
  std::inplace_vector<int, 4> v;
  const std::initializer_list<int> values = {4, 1, 3, 2};
  static_assert(std::is_same_v<decltype(v.assign(values)), void>);
  static_assert(std::is_same_v<decltype(v.assign({2, 7})), void>);

  v.assign({2, 7});
  assert(v.size() == 2 && v[0] == 2 && v[1] == 7);
  v.assign(2, 7);
  assert(v.size() == 2 && v[0] == 7 && v[1] == 7);
  v.assign(values);
  assert(v.size() == 4 && v[0] == 4 && v[1] == 1 && v[2] == 3 && v[3] == 2);
  v.assign({8, 9});
  assert(v.size() == 2 && v[0] == 8 && v[1] == 9);
  v.assign({});
  assert(v.empty());

  std::inplace_vector<int, 1> one;
  one.assign({5});
  assert(one.size() == 1 && one[0] == 5);
  one.assign({6});
  assert(one.size() == 1 && one[0] == 6);
  one.assign({});
  assert(one.empty());

  std::inplace_vector<int, 0> zero;
  zero.assign({});
  assert(zero.empty());
  return true;
}

struct CopyOnly {
  int value;
  CopyOnly(int n) : value(n) {}
  CopyOnly(const CopyOnly& x) : value(x.value) {}
  CopyOnly& operator=(const CopyOnly& x) {
    value = x.value;
    return *this;
  }
  CopyOnly(CopyOnly&&)            = delete;
  CopyOnly& operator=(CopyOnly&&) = delete;
};

int main(int, char**) {
  test();
  static_assert(test());

  const std::initializer_list<CopyOnly> values = {1, 2, 3};
  std::inplace_vector<CopyOnly, 3> v;
  v.emplace_back(9);
  v.assign(values);
  assert(v.size() == 3 && v[0].value == 1 && v[1].value == 2 && v[2].value == 3);
  v.assign({8});
  assert(v.size() == 1 && v.front().value == 8);
  assert(values.begin()->value == 1);
  return 0;
}
