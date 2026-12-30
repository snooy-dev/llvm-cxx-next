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
#include <initializer_list>
#include <new>

struct Failure {};

struct alignas(64) Element {
  static inline int alive;
  static inline int attempts;
  static inline int throw_on;

  int value;
  explicit Element(int n) : value(n) { ++alive; }
  Element(const Element& other) : value(other.value) {
    if (++attempts == throw_on)
      throw Failure{};
    ++alive;
  }
  ~Element() { --alive; }
};

template <std::size_t N>
void test_overflow(std::initializer_list<Element> input) {
  Element::attempts = 0;
  Element::throw_on = 1;
  try {
    std::inplace_vector<Element, N> v(input);
    assert(false);
  } catch (const std::bad_alloc&) {
  }
  assert(Element::attempts == 0 && Element::alive == 3);
}

void test() {
  using V = std::inplace_vector<Element, 3>;
  static_assert(alignof(V) >= alignof(Element));
  std::initializer_list<Element> input = {Element(2), Element(5), Element(9)};
  assert(Element::alive == 3);
  test_overflow<0>(input);
  test_overflow<2>(input);

  for (int fail = 1; fail <= 3; ++fail) {
    Element::attempts = 0;
    Element::throw_on = fail;
    try {
      V v(input);
      assert(false);
    } catch (const Failure&) {
    }
    assert(Element::attempts == fail && Element::alive == 3);
  }

  Element::throw_on = 0;
  {
    V v(input);
    assert(Element::alive == 6);
    assert(v.size() == 3 && v[0].value == 2 && v[1].value == 5 && v[2].value == 9);
  }
  assert(Element::alive == 3);
}

int main(int, char**) {
  test();
  assert(Element::alive == 0);
  return 0;
}
