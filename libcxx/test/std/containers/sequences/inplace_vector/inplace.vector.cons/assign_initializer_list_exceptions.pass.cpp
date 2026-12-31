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
#include <initializer_list>
#include <new>

#include "test_macros.h"

struct Failure {};

struct Element {
  static inline int alive       = 0;
  static inline int assignments = 0;
  static inline int copies      = 0;
  static inline int fail_at     = 0;

  int value;
  Element(int n) : value(n) { ++alive; }
  Element(const Element& other) : value(other.value) {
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
  Element(Element&&)            = delete;
  Element& operator=(Element&&) = delete;
  ~Element() { --alive; }
};

void test_exceptions() {
  const std::initializer_list<Element> values = {1, 2, 3, 4};
  std::inplace_vector<Element, 4> v;
  for (int i = 1; i <= 4; ++i) {
    v.clear();
    v.emplace_back(7);
    v.emplace_back(8);
    Element::assignments = Element::copies = 0;
    Element::fail_at                       = i;
    try {
      v.assign(values);
      assert(false);
    } catch (const Failure&) {
    }
    Element::fail_at = 0;
    LIBCPP_ASSERT(Element::assignments == (i <= 2 ? i : 2));
    LIBCPP_ASSERT(Element::copies == (i <= 2 ? 0 : i - 2));
    assert(v.size() <= v.capacity() && Element::alive == 4 + static_cast<int>(v.size()));
    for (int j = 0; j < 4; ++j)
      assert(values.begin()[j].value == j + 1);

    v.assign(values);
    assert(v.size() == 4 && Element::alive == 8);
    for (int j = 0; j < 4; ++j)
      assert(v[j].value == j + 1);
    v.assign({5});
    assert(v.size() == 1 && v.front().value == 5 && Element::alive == 5);
  }
}

void test_overflow() {
  std::inplace_vector<int, 0> zero;
  try {
    zero.assign({1});
    assert(false);
  } catch (const std::bad_alloc&) {
  }
  assert(zero.empty());

  std::inplace_vector<Element, 1> one;
  one.emplace_back(7);
  Element::assignments = Element::copies = 0;
  try {
    one.assign({2, 3});
    assert(false);
  } catch (const std::bad_alloc&) {
  }
  LIBCPP_ASSERT(Element::assignments == 0 && Element::copies == 0);
  LIBCPP_ASSERT(one.size() == 1 && one.front().value == 7);
  one.assign({9});
  assert(one.size() == 1 && one.front().value == 9 && Element::alive == 1);
}

int main(int, char**) {
  test_exceptions();
  assert(Element::alive == 0);
  test_overflow();
  assert(Element::alive == 0);
  return 0;
}
