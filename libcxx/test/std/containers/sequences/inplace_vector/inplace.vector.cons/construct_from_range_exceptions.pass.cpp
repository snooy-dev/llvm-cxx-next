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
#include <optional>
#include <ranges>
#include <span>

#include "test_macros.h"

enum class Operation { none, size, begin, end, compare, dereference, increment, construct };
struct Failure {};

Operation operation;
int fail_at;
int alive;

void check(Operation op, int index) {
  if (operation == op && fail_at == index)
    throw Failure{};
}

struct Token {
  int value;
};

struct Element {
  int value;
  Element(Token&& t) : value(t.value) {
    check(Operation::construct, value);
    ++alive;
  }
  Element(const Element&) = delete;
  ~Element() { --alive; }
};

template <bool Sized>
struct Input {
  int length;
  int pos    = 0;
  int reads  = 0;
  bool begun = false;

  struct Iterator {
    using value_type      = Token;
    using difference_type = std::ptrdiff_t;

    Input* input;

    Token operator*() const {
      check(Operation::dereference, input->pos);
      assert(input->reads == input->pos);
      ++input->reads;
      return {input->pos};
    }
    Iterator& operator++() {
      check(Operation::increment, input->pos);
      ++input->pos;
      return *this;
    }
    void operator++(int) { ++*this; }
    bool operator==(std::default_sentinel_t) const {
      check(Operation::compare, input->pos);
      return input->pos == input->length;
    }
  };

  int size() const
    requires Sized
  {
    assert(!begun);
    check(Operation::size, 0);
    return length;
  }
  Iterator begin() {
    assert(!begun);
    check(Operation::begin, 0);
    begun = true;
    return {this};
  }
  std::default_sentinel_t end() {
    check(Operation::end, 0);
    return {};
  }
};

static_assert(std::ranges::sized_range<Input<true>>);
static_assert(!std::ranges::sized_range<Input<false>>);
static_assert(!std::ranges::forward_range<Input<true>>);
static_assert(!std::ranges::common_range<Input<false>>);

template <bool Sized>
void test_exceptions() {
  std::optional<std::inplace_vector<Element, 3>> v;
  auto test_failure = [&](Operation op, int steps) {
    operation = op;
    for (fail_at = 0; fail_at < steps; ++fail_at) {
      Input<Sized> input{3};
      try {
        v.emplace(std::from_range, input);
        assert(false);
      } catch (const Failure&) {
      }
      assert(!v && alive == 0);
    }
  };
  if constexpr (Sized)
    test_failure(Operation::size, 1);
  test_failure(Operation::begin, 1);
  test_failure(Operation::end, 1);
  test_failure(Operation::compare, 4);
  test_failure(Operation::dereference, 3);
  test_failure(Operation::increment, 3);
  test_failure(Operation::construct, 3);

  operation = Operation::none;
  Input<Sized> empty{0};
  std::inplace_vector<Element, 0> zero(std::from_range, empty);
  assert(zero.empty() && empty.reads == 0);

  Input<Sized> input{3};
  v.emplace(std::from_range, input);
  assert(input.reads == 3 && input.pos == 3 && alive == 3);
  assert(v->size() == 3 && (*v)[0].value == 0 && (*v)[1].value == 1 && (*v)[2].value == 2);
}

template <bool Sized, std::size_t N>
void test_overflow() {
  Input<Sized> input{3};
  try {
    std::inplace_vector<Element, N> v(std::from_range, input);
    assert(false);
  } catch (const std::bad_alloc&) {
  }
  assert(alive == 0);
  if constexpr (Sized)
    LIBCPP_ASSERT(!input.begun && input.reads == 0);
  else
    LIBCPP_ASSERT(input.reads == N);
}

int main(int, char**) {
  test_exceptions<true>();
  assert(alive == 0);
  test_exceptions<false>();
  assert(alive == 0);

  test_overflow<true, 0>();
  test_overflow<true, 2>();
  test_overflow<false, 0>();
  test_overflow<false, 2>();

  int a[] = {1, 2, 3};
  try {
    std::inplace_vector<int, 2> v(std::from_range, std::span<int>(a));
    assert(false);
  } catch (const std::bad_alloc&) {
  }
  return 0;
}
