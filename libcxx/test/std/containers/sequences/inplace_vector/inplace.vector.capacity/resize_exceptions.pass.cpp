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

struct Element {
  static inline int attempts;
  static inline int destroyed;
  static inline int throw_on;

  int value;
  explicit Element(int n = 0) : value(n) {
    if (++attempts == throw_on)
      throw Failure{};
  }
  Element(const Element& other) : Element(other.value) {}
  ~Element() { ++destroyed; }
};

template <class Exception, class F>
void expect_throw(F f) {
  try {
    f();
    assert(false);
  } catch (const Exception&) {
  }
}

template <class Resize>
void test_rollback(Resize resize, int expected) {
  std::inplace_vector<Element, 5> v;
  v.emplace_back(17);
  v.emplace_back(23);
  Element* first = v.data();

  for (int fail = 1; fail <= 3; ++fail) {
    Element::attempts  = 0;
    Element::destroyed = 0;
    Element::throw_on  = fail;
    expect_throw<Failure>([&] { resize(v, 5); });
    assert(Element::attempts == fail && Element::destroyed == fail - 1);
    assert(v.size() == 2 && v.data() == first);
    assert(v[0].value == 17 && v[1].value == 23);
  }

  Element::attempts  = 0;
  Element::destroyed = 0;
  Element::throw_on  = 1;
  resize(v, 2);
  expect_throw<std::bad_alloc>([&] { resize(v, 6); });
  expect_throw<std::bad_alloc>([&] { resize(v, static_cast<std::size_t>(-1)); });
  assert(Element::attempts == 0 && Element::destroyed == 0);
  assert(v.size() == 2 && v.data() == first && v[0].value == 17 && v[1].value == 23);

  Element::throw_on = 0;
  resize(v, 5);
  assert(Element::attempts == 3 && Element::destroyed == 0);
  assert(v.size() == 5 && v[2].value == expected && v[3].value == expected && v[4].value == expected);
  resize(v, 1);
  assert(Element::attempts == 3 && Element::destroyed == 4);
  assert(v.size() == 1 && v.data() == first && v.front().value == 17);
}

int main(int, char**) {
  std::inplace_vector<int, 0> empty;
  expect_throw<std::bad_alloc>([&] { empty.resize(1); });
  expect_throw<std::bad_alloc>([&] { empty.resize(1, 42); });
  assert(empty.empty());

  std::inplace_vector<int[2], 0> arrays;
  expect_throw<std::bad_alloc>([&] { arrays.resize(1); });
  assert(arrays.empty());

  test_rollback([](auto& v, std::size_t n) { v.resize(n); }, 0);
  assert(Element::destroyed == 5);
  test_rollback([](auto& v, std::size_t n) { v.resize(n, v.back()); }, 23);
  assert(Element::destroyed == 5);
  return 0;
}
