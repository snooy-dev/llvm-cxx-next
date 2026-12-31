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
//   constexpr void assign(InputIterator first, InputIterator last);

#include <inplace_vector>

#include <cassert>
#include <concepts>
#include <iterator>
#include <memory>

#include "forward_iterator.h"
#include "test_iterators.h"

using V = std::inplace_vector<int, 4>;

template <class I, class S>
concept CanAssign = requires(V& v, I first, S last) {
  { v.assign(first, last) } -> std::same_as<void>;
};

using Input = cpp17_input_iterator<int*>;
static_assert(!std::sentinel_for<Input, Input>);
static_assert(CanAssign<Input, Input>);
static_assert(!CanAssign<cpp17_output_iterator<int*>, cpp17_output_iterator<int*>>);
static_assert(!CanAssign<int*, const int*>);

template <class Iter>
constexpr void test_iterators() {
  int a[] = {3, 1, 4, 2};
  std::inplace_vector<long, 4> v;
  for (int initial = 0; initial <= 4; ++initial) {
    for (int n = 0; n <= 4; ++n) {
      v.assign(initial, 9);
      v.assign(Iter(a), Iter(a + n));
      assert(static_cast<int>(v.size()) == n);
      for (int i = 0; i < n; ++i)
        assert(v[i] == a[i]);
    }
  }

  std::inplace_vector<int, 0> zero;
  zero.assign(Iter(a), Iter(a));
  assert(zero.empty());
}

constexpr bool test() {
  test_iterators<int*>();
  test_iterators<Input>();
  test_iterators<forward_iterator<int*>>();
  test_iterators<Forward<false>>();
  test_iterators<bidirectional_iterator<int*>>();
  test_iterators<random_access_iterator<int*>>();

  int a[128] = {};
  a[127]     = 42;
  std::inplace_vector<int, 128> narrow;
  narrow.assign(Forward<true>{a}, Forward<true>{a + 128});
  assert(narrow.size() == 128 && narrow.back() == 42);

  V v;
  v.assign(2, 7);
  assert(v.size() == 2 && v[0] == 7 && v[1] == 7);
  return true;
}

struct Item {
  int value;
  Item(int& n) : value(n) {}
  Item& operator=(int& n) {
    value = n;
    return *this;
  }
  Item(const Item&)            = delete;
  Item& operator=(const Item&) = delete;
};

static_assert(std::convertible_to<int&, Item>);
static_assert(!std::assignable_from<Item&, int&>);

int main(int, char**) {
  test();
  static_assert(test());

  int a[] = {5, 8};
  std::inplace_vector<Item, 2> v;
  v.emplace_back(a[1]);
  v.assign(Input(a), Input(a + 2));
  assert(v.size() == 2 && v[0].value == 5 && v[1].value == 8);
  assert(a[0] == 5 && a[1] == 8);

  std::unique_ptr<int> src[] = {std::make_unique<int>(7), std::make_unique<int>(9)};
  std::inplace_vector<std::unique_ptr<int>, 2> moved;
  moved.emplace_back(std::make_unique<int>(42));
  moved.assign(std::make_move_iterator(src), std::make_move_iterator(src + 2));
  assert(!src[0] && !src[1]);
  assert(moved.size() == 2 && *moved[0] == 7 && *moved[1] == 9);
  return 0;
}
