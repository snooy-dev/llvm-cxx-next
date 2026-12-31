//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// UNSUPPORTED: c++03, c++11, c++14, c++17, c++20, c++23
// REQUIRES: c++experimental

// constexpr void resize(size_type sz);
// constexpr void resize(size_type sz, const T& c);

#include <inplace_vector>

#include <cassert>
#include <concepts>

struct DefaultOnly {
  int value                                  = 42;
  DefaultOnly()                              = default;
  DefaultOnly(const DefaultOnly&)            = delete;
  DefaultOnly& operator=(const DefaultOnly&) = delete;
};

struct CopyOnly {
  int value;
  explicit CopyOnly(int n) : value(n) {}
  CopyOnly(const CopyOnly&)            = default;
  CopyOnly& operator=(const CopyOnly&) = delete;
};

// [inplace.vector.capacity] specifies DefaultInsertable and CopyInsertable as preconditions.
template <class T>
concept HasResize = requires(std::inplace_vector<T, 2>& v, const T& x) {
  { v.resize(1) } -> std::same_as<void>;
  { v.resize(1, x) } -> std::same_as<void>;
};

static_assert(HasResize<DefaultOnly>);
static_assert(HasResize<CopyOnly>);

constexpr bool test() {
  std::inplace_vector<int, 0> empty;
  empty.resize(0);
  empty.resize(0, 1);
  assert(empty.empty());

  std::inplace_vector<int[2], 0> arrays;
  arrays.resize(0);
  assert(arrays.empty());

  std::inplace_vector<int, 1> one;
  one.resize(1);
  assert(one.front() == 0);
  one.resize(0);
  one.resize(1, 8);
  assert(one.front() == 8);
  one.resize(0, 9);
  assert(one.empty());

  std::inplace_vector<int, 4> v;
  static_assert(!noexcept(v.resize(1)));
  static_assert(!noexcept(v.resize(1, 0)));
  v.resize(2, 7);
  assert(v.size() == 2 && v[0] == 7 && v[1] == 7);
  int* first = v.data();
  v[1]       = 9;
  v.resize(4, v.back());
  assert(v.size() == 4 && v[0] == 7 && v[1] == 9 && v[2] == 9 && v[3] == 9);
  v.resize(4, 11);
  v.resize(4);
  assert(v.size() == 4 && v.back() == 9);
  v.resize(1, v.back());
  assert(v.size() == 1 && v.front() == 7);
  v.resize(4);
  assert(v.size() == 4 && v[0] == 7 && v[1] == 0 && v[2] == 0 && v[3] == 0);
  assert(v.data() == first && v.capacity() == 4);
  v.resize(0);
  assert(v.empty());
  return true;
}

int main(int, char**) {
  test();
  static_assert(test());

  std::inplace_vector<DefaultOnly, 2> defaults;
  defaults.resize(2);
  assert(defaults.size() == 2 && defaults[0].value == 42 && defaults[1].value == 42);
  defaults.resize(1);
  assert(defaults.size() == 1 && defaults.front().value == 42);

  std::inplace_vector<CopyOnly, 2> copies;
  copies.resize(2, CopyOnly(3));
  assert(copies.size() == 2 && copies[0].value == 3 && copies[1].value == 3);
  copies.resize(0, copies.front());
  assert(copies.empty());
  return 0;
}
