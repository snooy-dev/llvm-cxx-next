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
#include <cstddef>
#include <initializer_list>
#include <inplace_vector>
#include <new>
#include <utility>

enum class Operation { CopyAssign, MoveAssign, CopyConstruct, MoveConstruct };

struct Element {
  static inline int live      = 0;
  static inline int remaining = -1;
  int value;

  static void check(Operation op) {
    if (remaining == 0)
      throw op;
    if (remaining > 0)
      --remaining;
  }

  Element(int v) : value(v) { ++live; }
  Element(const Element& other) : value(other.value) {
    check(Operation::CopyConstruct);
    ++live;
  }
  Element(Element&& other) : value(std::exchange(other.value, -1)) {
    check(Operation::MoveConstruct);
    ++live;
  }
  Element& operator=(const Element& other) {
    assert(this != &other);
    check(Operation::CopyAssign);
    value = other.value;
    return *this;
  }
  Element& operator=(Element&& other) {
    assert(this != &other);
    check(Operation::MoveAssign);
    value = std::exchange(other.value, -1);
    return *this;
  }
  ~Element() { --live; }
};

using V = std::inplace_vector<Element, 4>;
static_assert(!noexcept(std::declval<V&>() = std::declval<V&&>()));

enum class Input { Copy, Move, List };

void test_case(Input input, int old_size, std::initializer_list<Element> values, int fail_at) {
  const int n = static_cast<int>(values.size());
  V src, dst;
  for (const Element& x : values)
    src.emplace_back(x.value);
  for (int i = 0; i < old_size; ++i)
    dst.emplace_back(99);

  Element::remaining = fail_at;
  try {
    if (input == Input::Copy)
      assert(&(dst = std::as_const(src)) == &dst);
    else if (input == Input::Move)
      assert(&(dst = std::move(src)) == &dst);
    else
      assert(&(dst = values) == &dst);
    assert(fail_at == -1);
    assert(dst.size() == values.size());
    for (std::size_t i = 0; i < dst.size(); ++i)
      assert(dst[i].value == values.begin()[i].value);
  } catch (Operation op) {
    assert(fail_at >= 0);
    if (fail_at < old_size)
      assert(op == (input == Input::Move ? Operation::MoveAssign : Operation::CopyAssign));
    else
      assert(op == (input == Input::Move ? Operation::MoveConstruct : Operation::CopyConstruct));
  }
  Element::remaining = -1;

  if (input != Input::Move) {
    assert(src.size() == values.size());
    for (std::size_t i = 0; i < src.size(); ++i)
      assert(src[i].value == values.begin()[i].value);
  }
  assert(Element::live == n + static_cast<int>(src.size() + dst.size()));
  src.clear();
  dst.clear();
  assert(Element::live == n);
  src.emplace_back(7);
  dst.emplace_back(8);
  assert(&(dst = src) == &dst);
  assert(src.front().value == 7 && dst.front().value == 7);
}

void test_sizes(std::initializer_list<Element> values) {
  const int n = static_cast<int>(values.size());
  for (Input input : {Input::Copy, Input::Move, Input::List})
    for (int old_size = 0; old_size <= 4; ++old_size)
      for (int fail_at = -1; fail_at < n; ++fail_at) {
        test_case(input, old_size, values, fail_at);
        assert(Element::live == n);
      }
}

void test_self() {
  V v;
  v.emplace_back(42);
  V& alias = v;
  assert(&(v = std::as_const(alias)) == &v);
  assert(v.size() == 1 && v[0].value == 42);
  assert(&(v = std::move(alias)) == &v);
  v.clear();
  assert(Element::live == 0);
  v.emplace_back(1);
  assert(v.front().value == 1);
}

template <std::size_t N>
void test_overflow() {
  std::inplace_vector<Element, N> v;
  if constexpr (N != 0)
    v.emplace_back(1);
  try {
    v = {2, 3};
    assert(false);
  } catch (const std::bad_alloc&) {
    assert(Element::live == static_cast<int>(v.size()));
  }
  assert(&(v = {}) == &v);
  assert(v.empty() && Element::live == 0);
}

int main(int, char**) {
  test_sizes({});
  test_sizes({1});
  test_sizes({1, 2});
  test_sizes({1, 2, 3});
  test_sizes({1, 2, 3, 4});
  assert(Element::live == 0);
  test_self();
  test_overflow<0>();
  test_overflow<1>();
  assert(Element::live == 0);
  return 0;
}
