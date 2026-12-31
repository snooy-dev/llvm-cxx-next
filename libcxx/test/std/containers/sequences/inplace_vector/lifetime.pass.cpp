//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// UNSUPPORTED: c++03, c++11, c++14, c++17, c++20, c++23
// REQUIRES: c++experimental

#include <inplace_vector>

#include <cassert>
#include <type_traits>
#include <utility>

struct alignas(64) Element {
  int& alive;

  explicit Element(int& count) : alive(count) { ++alive; }
  Element(const Element&) = delete;
  Element(Element&& other) : alive(other.alive) {
    ++alive;
    other.moved = true;
  }
  ~Element() { --alive; }

  bool moved = false;
};

int main(int, char**) {
  using Empty = std::inplace_vector<Element, 0>;
  static_assert(std::is_empty_v<Empty>);
  static_assert(std::is_trivially_default_constructible_v<Empty>);
  static_assert(std::is_trivially_copyable_v<Empty>);
  static_assert(Empty::capacity() == 0 && Empty::max_size() == 0);
  Empty empty;
  assert(empty.empty() && empty.size() == 0 && empty.begin() == empty.end());
  Empty::reserve(0);
  Empty::shrink_to_fit();
  empty.clear();

  int alive = 0;
  assert(!empty.try_emplace_back(alive));
  assert(alive == 0);
  {
    using V = std::inplace_vector<Element, 2>;
    static_assert(alignof(V) >= alignof(Element));
    static_assert(!std::is_trivially_destructible_v<V>);
    V v;
    assert(alive == 0);
    Element& first = v.emplace_back(alive);
    assert(alive == 1);
    assert(!empty.try_push_back(std::move(first)) && !first.moved);
    Element other(alive);
    Element& second = v.push_back(std::move(other));
    assert(&second == &v.back());
    assert(other.moved && alive == 3);
    assert(!v.try_push_back(std::move(first)) && !first.moved);
    v.pop_back();
    assert(alive == 2 && &v.front() == &first);
    v.unchecked_emplace_back(alive);
    assert(alive == 3);
    v.clear();
    assert(alive == 1);
    v.clear();
    assert(alive == 1);
    v.emplace_back(alive);
    assert(alive == 2);
  }
  assert(alive == 0);
  return 0;
}
