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
#include <limits>
#include <new>

#include "test_macros.h"

struct Failure {};

struct Element {
  static inline int alive       = 0;
  static inline int assignments = 0;
  static inline int copies      = 0;
  static inline int fail_at     = 0;

  int value;
  explicit Element(int n) : value(n) { ++alive; }
  explicit Element(const Element& other) : value(other.value) {
    ++copies;
    if (assignments + copies == fail_at)
      throw Failure{};
    ++alive;
  }
  Element& operator=(const Element& other) {
    value = other.value;
    ++assignments;
    if (assignments + copies == fail_at)
      throw Failure{};
    return *this;
  }
  ~Element() { --alive; }
};

template <std::size_t N>
void test_overflow() {
  const Element source(7);
  std::inplace_vector<Element, N> v;
  if constexpr (N != 0)
    v.emplace_back(1);

  for (std::size_t n : {N + 1, std::numeric_limits<std::size_t>::max()}) {
    Element::assignments = Element::copies = 0;
    try {
      v.assign(n, source);
      assert(false);
    } catch (const std::bad_alloc&) {
    }
    LIBCPP_ASSERT(Element::assignments == 0 && Element::copies == 0);
    LIBCPP_ASSERT(N == 0 ? v.empty() : (v.size() == 1 && v.front().value == 1));
    assert(source.value == 7 && Element::alive == static_cast<int>(v.size()) + 1);
  }
  v.assign(N, source);
  assert(v.size() == N && Element::alive == static_cast<int>(N) + 1);
}

void test_exceptions(int n) {
  const Element source(7);
  std::inplace_vector<Element, 4> v;
  for (int i = 1; i <= n; ++i) {
    v.clear();
    v.emplace_back(1);
    v.emplace_back(2);
    Element::assignments = Element::copies = 0;
    Element::fail_at                       = i;
    try {
      v.assign(n, source);
      assert(false);
    } catch (const Failure&) {
    }
    Element::fail_at = 0;
    LIBCPP_ASSERT(Element::assignments == (i <= 2 ? i : 2));
    LIBCPP_ASSERT(Element::copies == (i <= 2 ? 0 : i - 2));
    assert(source.value == 7 && v.size() <= v.capacity());
    assert(Element::alive == static_cast<int>(v.size()) + 1);

    v.assign(4, source);
    assert(v.size() == 4 && Element::alive == 5);
    for (const auto& x : v)
      assert(x.value == 7);
  }
}

int main(int, char**) {
  test_overflow<0>();
  test_overflow<3>();
  assert(Element::alive == 0);
  for (int n = 1; n <= 4; ++n) {
    test_exceptions(n);
    assert(Element::alive == 0);
  }
  return 0;
}
