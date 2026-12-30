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

#include <cassert>
#include <inplace_vector>
#include <type_traits>
#include <utility>

struct Failure {
  int position;
  bool move;
};

struct Element {
  static inline int live = 0;
  static inline int attempts;
  static inline int fail_at;
  static inline int destroyed[4];

  int value;
  int position = -1;

  explicit Element(int v) : value(v) { ++live; }
  Element(const Element& other) : value(other.value), position(attempts++) {
    if (position == fail_at)
      throw Failure{position, false};
    ++live;
  }
  Element(Element&& other) : value(std::exchange(other.value, -1)), position(attempts++) {
    if (position == fail_at)
      throw Failure{position, true};
    ++live;
  }
  Element& operator=(const Element&) = delete;
  Element& operator=(Element&&)      = delete;
  ~Element() {
    if (position >= 0)
      ++destroyed[position];
    --live;
  }
};

using V = std::inplace_vector<Element, 4>;
static_assert(!std::is_nothrow_copy_constructible_v<V>);
static_assert(!std::is_nothrow_move_constructible_v<V>);
static_assert(std::is_nothrow_move_constructible_v<std::inplace_vector<Element, 0>>);

void test(int n, int fail_at, bool move) {
  V src;
  for (int i = 0; i < n; ++i)
    src.emplace_back(i);

  Element::attempts = 0;
  Element::fail_at  = fail_at;
  for (int& count : Element::destroyed)
    count = 0;
  try {
    if (move) {
      V dst(std::move(src));
      assert(false);
    } else {
      V dst(std::as_const(src));
      assert(false);
    }
  } catch (const Failure& error) {
    assert(error.position == fail_at && error.move == move);
  }

  assert(Element::attempts == fail_at + 1);
  for (int i = 0; i < n; ++i)
    assert(Element::destroyed[i] == (i < fail_at ? 1 : 0));
  assert(Element::live == static_cast<int>(src.size()));
  if (!move) {
    assert(static_cast<int>(src.size()) == n);
    for (int i = 0; i < n; ++i)
      assert(src[i].value == i);
  }

  src.clear();
  assert(Element::live == 0);
  src.emplace_back(42);
  assert(src.size() == 1 && src.front().value == 42);
}

int main(int, char**) {
  for (int n = 1; n <= 4; ++n)
    for (int fail_at = 0; fail_at < n; ++fail_at) {
      test(n, fail_at, false);
      assert(Element::live == 0);
      test(n, fail_at, true);
      assert(Element::live == 0);
    }
  return 0;
}
