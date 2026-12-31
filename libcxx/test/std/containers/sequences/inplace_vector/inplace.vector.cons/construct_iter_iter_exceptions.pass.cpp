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
#include <memory>
#include <new>
#include <optional>

#include "test_macros.h"

enum class Operation { none, compare, dereference, increment, construct };
struct Failure {};

Operation operation;
int fail_at;
int reads;
int alive;

void check(Operation op, int index) {
  if (op == operation && index == fail_at)
    throw Failure{};
}

struct Proxy {
  int value;
  operator int() const { return value; }
};

// Copies share the cursor, so a distance pass would exhaust the input.
struct Input {
  using iterator_category = std::input_iterator_tag;
  using value_type        = int;
  using difference_type   = std::ptrdiff_t;
  using pointer           = void;
  using reference         = Proxy;

  int* cursor;

  Proxy operator*() const {
    check(Operation::dereference, *cursor);
    assert(*cursor == reads);
    ++reads;
    return {*cursor};
  }
  Input& operator++() {
    check(Operation::increment, *cursor);
    ++*cursor;
    return *this;
  }
  struct Postfix {
    int value;
    Proxy operator*() const { return {value}; }
  };
  Postfix operator++(int) {
    int old = *cursor;
    ++*this;
    return {old};
  }
  friend bool operator==(Input lhs, Input rhs) {
    check(Operation::compare, *lhs.cursor);
    return *lhs.cursor == *rhs.cursor;
  }
};

struct Element {
  int value;
  explicit Element(Proxy&& p) : value(p.value) {
    check(Operation::construct, value);
    ++alive;
  }
  Element(const Element&) = delete;
  ~Element() { --alive; }
};

void test_exceptions() {
  std::optional<std::inplace_vector<Element, 3>> v;
  int end = 3;
  for (Operation op : {Operation::compare, Operation::dereference, Operation::increment, Operation::construct}) {
    operation = op;
    for (fail_at = 0; fail_at < (op == Operation::compare ? 4 : 3); ++fail_at) {
      int pos = 0;
      reads   = 0;
      try {
        v.emplace(Input{&pos}, Input{&end});
        assert(false);
      } catch (const Failure&) {
      }
      assert(!v && alive == 0);
      assert(pos == fail_at);
    }
  }

  operation = Operation::none;
  int pos   = 0;
  reads     = 0;
  v.emplace(Input{&pos}, Input{&end});
  assert(pos == 3 && reads == 3 && alive == 3);
  assert(v->size() == 3 && (*v)[0].value == 0 && (*v)[1].value == 1 && (*v)[2].value == 2);
}

template <std::size_t N>
void test_overflow() {
  int pos = 0;
  int end = 3;
  reads   = 0;
  try {
    std::inplace_vector<Element, N> v(Input{&pos}, Input{&end});
    assert(false);
  } catch (const std::bad_alloc&) {
  }
  assert(alive == 0);
  LIBCPP_ASSERT(pos == N && reads == N);
}

int main(int, char**) {
  test_exceptions();
  assert(alive == 0);
  test_overflow<0>();
  test_overflow<2>();

  std::unique_ptr<int> src[] = {std::make_unique<int>(7), std::make_unique<int>(9)};
  try {
    std::inplace_vector<std::unique_ptr<int>, 1> v(std::make_move_iterator(src), std::make_move_iterator(src + 2));
    assert(false);
  } catch (const std::bad_alloc&) {
  }
  LIBCPP_ASSERT(src[0] && src[1]);
  return 0;
}
