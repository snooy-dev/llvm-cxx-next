//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// UNSUPPORTED: c++03, c++11, c++14, c++17, c++20, c++23
// REQUIRES: c++experimental

// constexpr void assign(size_type n, const T& u);

#include <inplace_vector>

#include <cassert>
#include <cstddef>
#include <type_traits>

template <std::size_t N>
constexpr bool test() {
  using V = std::inplace_vector<int, N>;
  V v;
  static_assert(std::is_same_v<decltype(v.assign(0, 1)), void>);
  static_assert(!noexcept(v.assign(0, 1)));

  for (std::size_t initial = 0; initial <= N; ++initial) {
    for (std::size_t n = 0; n <= N; ++n) {
      v.clear();
      v.resize(initial, 1);
      v.assign(n, 7);
      assert(v.size() == n);
      for (int x : v)
        assert(x == 7);
    }
  }
  return true;
}

struct CopyOnly {
  int value;
  explicit CopyOnly(int n) : value(n) {}
  explicit CopyOnly(const CopyOnly&)   = default;
  CopyOnly& operator=(const CopyOnly&) = default;
};

static_assert(!std::is_convertible_v<const CopyOnly&, CopyOnly>);

int main(int, char**) {
  test<0>();
  test<1>();
  test<4>();
  static_assert(test<0>());
  static_assert(test<1>());
  static_assert(test<4>());

  const CopyOnly source(42);
  std::inplace_vector<CopyOnly, 3> v;
  v.emplace_back(1);
  v.assign(3, source);
  assert(v.size() == 3 && v[0].value == 42 && v[1].value == 42 && v[2].value == 42);
  v[0].value = 2;
  assert(v[1].value == 42 && source.value == 42);
  v.assign(1, source);
  assert(v.size() == 1 && v.front().value == 42);
  v.assign(0, source);
  assert(v.empty() && source.value == 42);
  return 0;
}
