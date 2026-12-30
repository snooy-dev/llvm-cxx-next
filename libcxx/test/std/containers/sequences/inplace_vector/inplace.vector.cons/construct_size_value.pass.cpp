//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// UNSUPPORTED: c++03, c++11, c++14, c++17, c++20, c++23
// REQUIRES: c++experimental

// constexpr inplace_vector(size_type n, const T& value);

#include <inplace_vector>

#include <cassert>

constexpr bool test() {
  using V = std::inplace_vector<int, 4>;
  static_assert(!noexcept(V(3, 7)));

  V fill(3, 7);
  assert(fill.size() == 3 && fill[0] == 7 && fill[1] == 7 && fill[2] == 7);
  V list{3, 7};
  assert(list.size() == 2 && list[0] == 3 && list[1] == 7);

  V empty(0, 7);
  assert(empty.empty());
  std::inplace_vector<int, 0> zero(0, 7);
  assert(zero.empty());
  V full(4, 9);
  assert(full.size() == full.capacity());
  for (int n : full)
    assert(n == 9);
  return true;
}

struct CopyOnly {
  int value;
  explicit CopyOnly(int n) : value(n) {}
  CopyOnly(const CopyOnly&)            = default;
  CopyOnly& operator=(const CopyOnly&) = delete;
};

int main(int, char**) {
  test();
  static_assert(test());

  const CopyOnly source(42);
  std::inplace_vector<CopyOnly, 2> v = {2, source};
  assert(v.size() == 2 && v[0].value == 42 && v[1].value == 42);
  v[0].value = 1;
  assert(v[1].value == 42 && source.value == 42);
  return 0;
}
