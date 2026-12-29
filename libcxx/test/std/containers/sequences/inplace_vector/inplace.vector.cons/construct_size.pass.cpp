//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// UNSUPPORTED: c++03, c++11, c++14, c++17, c++20, c++23
// REQUIRES: c++experimental

// constexpr explicit inplace_vector(size_type n);

#include <inplace_vector>

#include <cassert>
#include <cstddef>
#include <type_traits>

constexpr bool test() {
  using V = std::inplace_vector<int, 4>;
  static_assert(std::is_constructible_v<V, std::size_t>);
  static_assert(!std::is_convertible_v<std::size_t, V>);
  static_assert(!noexcept(V(0)));

  V empty(0);
  assert(empty.empty());
  V count(3);
  assert(count.size() == 3 && count[0] == 0 && count[1] == 0 && count[2] == 0);
  V list{3};
  assert(list.size() == 1 && list.front() == 3);
  V full(4);
  assert(full.size() == full.capacity());
  for (int n : full)
    assert(n == 0);

  using Zero = std::inplace_vector<int, 0>;
  static_assert(!std::is_convertible_v<std::size_t, Zero>);
  Zero zero(0);
  assert(zero.empty());
  std::inplace_vector<int[2], 0> arrays(0);
  assert(arrays.empty());
  return true;
}

struct DefaultOnly {
  int value                       = 42;
  explicit DefaultOnly()          = default;
  DefaultOnly(const DefaultOnly&) = delete;
  DefaultOnly(DefaultOnly&&)      = delete;
};

int main(int, char**) {
  test();
  static_assert(test());

  std::inplace_vector<DefaultOnly, 2> v(2);
  assert(v.size() == 2 && v[0].value == 42 && v[1].value == 42);
  return 0;
}
