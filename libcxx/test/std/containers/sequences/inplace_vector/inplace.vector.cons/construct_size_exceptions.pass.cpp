//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// UNSUPPORTED: c++03, c++11, c++14, c++17, c++20, c++23
// REQUIRES: c++experimental
// UNSUPPORTED: no-exceptions

#include <inplace_vector>

#include <cassert>
#include <cstddef>
#include <new>

struct Failure {};

struct alignas(64) Element {
  static inline int attempts;
  static inline int destroyed;
  static inline int throw_on;

  Element() {
    if (++attempts == throw_on)
      throw Failure{};
  }
  Element(const Element&) = delete;
  ~Element() { ++destroyed; }
};

template <std::size_t N>
void test_overflow(std::size_t n) {
  Element::throw_on = 1;
  try {
    std::inplace_vector<Element, N> v(n);
    assert(false);
  } catch (const std::bad_alloc&) {
  }
  assert(Element::attempts == 0 && Element::destroyed == 0);
}

int main(int, char**) {
  test_overflow<0>(1);
  test_overflow<3>(4);
  test_overflow<3>(static_cast<std::size_t>(-1));

  using V = std::inplace_vector<Element, 3>;
  for (int fail = 1; fail <= 3; ++fail) {
    Element::attempts  = 0;
    Element::destroyed = 0;
    Element::throw_on  = fail;
    try {
      V v(3);
      assert(false);
    } catch (const Failure&) {
    }
    assert(Element::attempts == fail && Element::destroyed == fail - 1);
  }

  Element::attempts  = 0;
  Element::destroyed = 0;
  Element::throw_on  = 0;
  {
    V v(2);
    assert(v.size() == 2 && Element::attempts == 2 && Element::destroyed == 0);
  }
  assert(Element::destroyed == 2);
  return 0;
}
