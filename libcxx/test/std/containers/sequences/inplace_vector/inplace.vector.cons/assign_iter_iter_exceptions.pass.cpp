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
#include <iterator>
#include <new>

#include "test_macros.h"

enum class Operation { none, compare, dereference, increment, assign, construct };
struct Failure {};

Operation operation;
int fail_at;
int reads;
int alive;

void check(Operation op, int pos) {
  if (operation == op && fail_at == pos)
    throw Failure{};
}

// Copies share the cursor. Measuring the distance first would consume the input.
struct Input {
  using iterator_category = std::input_iterator_tag;
  using value_type        = int;
  using difference_type   = std::ptrdiff_t;
  using pointer           = void;
  using reference         = int;

  int* pos;
  int operator*() const {
    check(Operation::dereference, *pos);
    assert(*pos == reads);
    ++reads;
    return *pos;
  }
  Input& operator++() {
    check(Operation::increment, *pos);
    ++*pos;
    return *this;
  }
  struct Postfix {
    int value;
    int operator*() const { return value; }
  };
  Postfix operator++(int) {
    int old = *pos;
    ++*this;
    return {old};
  }
  friend bool operator==(Input a, Input b) {
    check(Operation::compare, *a.pos);
    return *a.pos == *b.pos;
  }
};

struct Element {
  int value;
  Element(int n) : value(n) {
    check(Operation::construct, n);
    ++alive;
  }
  Element& operator=(int n) {
    value = n;
    check(Operation::assign, n);
    return *this;
  }
  Element(const Element&) = delete;
  ~Element() { --alive; }
};

void test_exceptions() {
  std::inplace_vector<Element, 4> v;
  int end           = 4;
  auto test_failure = [&](Operation op, int first, int last) {
    for (fail_at = first; fail_at < last; ++fail_at) {
      v.clear();
      v.emplace_back(7);
      v.emplace_back(8);
      int pos   = 0;
      reads     = 0;
      operation = op;
      try {
        v.assign(Input{&pos}, Input{&end});
        assert(false);
      } catch (const Failure&) {
      }
      assert(v.size() <= v.capacity() && static_cast<int>(v.size()) == alive);

      operation = Operation::none;
      pos = reads = 0;
      v.assign(Input{&pos}, Input{&end});
      assert(reads == 4 && pos == 4 && alive == 4 && v.size() == 4);
      for (int i = 0; i < 4; ++i)
        assert(v[i].value == i);
    }
  };
  test_failure(Operation::compare, 0, 5);
  test_failure(Operation::dereference, 0, 4);
  test_failure(Operation::increment, 0, 4);
  test_failure(Operation::assign, 0, 2);
  test_failure(Operation::construct, 2, 4);
}

template <std::size_t N>
void test_overflow() {
  std::inplace_vector<Element, N> v;
  if constexpr (N != 0)
    v.emplace_back(42);
  int a[] = {0, 1, 2};
  try {
    v.assign(a, a + 3);
    assert(false);
  } catch (const std::bad_alloc&) {
  }
  LIBCPP_ASSERT(N == 0 ? v.empty() : (v.size() == 1 && v.front().value == 42));

  int pos = 0;
  int end = 3;
  reads   = 0;
  try {
    v.assign(Input{&pos}, Input{&end});
    assert(false);
  } catch (const std::bad_alloc&) {
  }
  LIBCPP_ASSERT(pos == N && reads == N);
  assert(v.size() <= N && static_cast<int>(v.size()) == alive);
  v.assign(a, a);
  assert(v.empty() && alive == 0);
  v.assign(a, a + N);
  assert(v.size() == N && alive == N);
}

int main(int, char**) {
  test_exceptions();
  assert(alive == 0);
  test_overflow<0>();
  test_overflow<2>();
  assert(alive == 0);
  return 0;
}
