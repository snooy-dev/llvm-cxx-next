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
#include <optional>

struct Failure {};

struct alignas(64) Element {
  static inline int attempts;
  static inline int destroyed;
  static inline int throw_on;

  int value;
  explicit Element(int n) : value(n) {}
  Element(const Element& other) : value(other.value) {
    if (++attempts == throw_on)
      throw Failure{};
  }
  Element& operator=(const Element&) = delete;
  ~Element() { ++destroyed; }
};

template <std::size_t N>
void test_overflow(std::size_t n, const Element& source) {
  Element::throw_on = 1;
  try {
    std::inplace_vector<Element, N> v(n, source);
    assert(false);
  } catch (const std::bad_alloc&) {
  }
  assert(Element::attempts == 0 && Element::destroyed == 0 && source.value == 42);
}

int main(int, char**) {
  const Element source(42);
  test_overflow<0>(1, source);
  test_overflow<3>(4, source);
  test_overflow<3>(static_cast<std::size_t>(-1), source);

  std::optional<std::inplace_vector<Element, 3>> v;
  v.emplace(0, source);
  assert(v->empty() && Element::attempts == 0);
  for (int fail = 1; fail <= 3; ++fail) {
    Element::attempts  = 0;
    Element::destroyed = 0;
    Element::throw_on  = fail;
    try {
      v.emplace(3, source);
      assert(false);
    } catch (const Failure&) {
    }
    assert(!v && Element::attempts == fail && Element::destroyed == fail - 1);
    assert(source.value == 42);
  }

  Element::attempts  = 0;
  Element::destroyed = 0;
  Element::throw_on  = 0;
  v.emplace(3, source);
  assert(v->size() == 3 && Element::attempts == 3 && Element::destroyed == 0);
  for (const Element& e : *v)
    assert(e.value == 42);
  v.reset();
  assert(Element::destroyed == 3 && source.value == 42);
  return 0;
}
