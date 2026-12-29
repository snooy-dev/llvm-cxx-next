//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// UNSUPPORTED: c++03, c++11, c++14, c++17, c++20, c++23
// REQUIRES: c++experimental

// template<class InputIterator>
//   constexpr inplace_vector(InputIterator first, InputIterator last);

#include <inplace_vector>

#include <cassert>
#include <climits>
#include <iterator>
#include <memory>
#include <type_traits>

#include "test_iterators.h"

using V = std::inplace_vector<int, 3>;
static_assert(!std::is_constructible_v<V, cpp17_output_iterator<int*>, cpp17_output_iterator<int*>>);
static_assert(!std::is_constructible_v<V, int*, const int*>);

// Forward iteration neither requires subtraction nor guarantees that a range's
// length fits in difference_type.
template <bool Sized>
struct Forward {
  int* p = nullptr;

  constexpr int& operator*() const { return *p; }
  constexpr int* operator->() const { return p; }
  constexpr Forward& operator++() {
    ++p;
    return *this;
  }
  constexpr Forward operator++(int) {
    auto old = *this;
    ++*this;
    return old;
  }
  friend constexpr bool operator==(Forward, Forward) = default;

  template <class Offset>
  constexpr auto operator-(Offset n) const {
    return Forward{p - n};
  }

  friend constexpr signed char operator-(Forward x, Forward y)
    requires Sized
  {
    auto n = x.p - y.p;
    return n > SCHAR_MAX ? -1 : static_cast<signed char>(n);
  }
};

template <bool Sized>
struct std::iterator_traits<Forward<Sized>> {
  using iterator_category = std::forward_iterator_tag;
  using value_type        = int;
  using difference_type   = signed char;
  using pointer           = int*;
  using reference         = int&;
};

static_assert(std::forward_iterator<Forward<false>>);
static_assert(std::forward_iterator<Forward<true>>);
static_assert(std::sized_sentinel_for<Forward<true>, Forward<true>>);

template <class Iter>
constexpr void test_iterators() {
  int a[] = {3, 1, 4};
  V v     = {Iter(a), Iter(a + 3)};
  assert(v.size() == 3 && v[0] == 3 && v[1] == 1 && v[2] == 4);
  V empty(Iter(a + 1), Iter(a + 1));
  assert(empty.empty());
  std::inplace_vector<int, 0> zero(Iter(a + 3), Iter(a + 3));
  assert(zero.empty());
}

constexpr bool test() {
  test_iterators<int*>();
  test_iterators<forward_iterator<int*>>();
  test_iterators<Forward<false>>();
  test_iterators<cpp17_input_iterator<int*>>();

  int a[128] = {};
  a[127]     = 42;
  std::inplace_vector<int, 128> narrow(Forward<true>{a}, Forward<true>{a + 128});
  assert(narrow.size() == 128 && narrow.back() == 42);

  V count(2);
  V fill(2, 9);
  V list{2, 9};
  assert(count.size() == 2 && count[0] == 0 && count[1] == 0);
  assert(fill.size() == 2 && fill[0] == 9 && fill[1] == 9);
  assert(list.size() == 2 && list[0] == 2 && list[1] == 9);
  return true;
}

struct Element {
  int value;
  explicit Element(int& n) : value(n) {}
  Element(const Element&)            = delete;
  Element& operator=(const Element&) = delete;
};

int main(int, char**) {
  test();
  static_assert(test());

  int a[] = {5, 8};
  std::inplace_vector<Element, 3> v(a, a + 2);
  assert(v.size() == 2 && v[0].value == 5 && v[1].value == 8);
  assert(a[0] == 5 && a[1] == 8);

  std::unique_ptr<int> src[] = {std::make_unique<int>(7), std::make_unique<int>(9)};
  std::inplace_vector<std::unique_ptr<int>, 2> moved(std::make_move_iterator(src), std::make_move_iterator(src + 2));
  assert(!src[0] && !src[1]);
  assert(moved.size() == 2 && *moved[0] == 7 && *moved[1] == 9);
  return 0;
}
