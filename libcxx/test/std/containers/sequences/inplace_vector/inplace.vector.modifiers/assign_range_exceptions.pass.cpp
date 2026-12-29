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
#include <ranges>
#include <span>

#include "test_macros.h"

struct Failure {};
int remaining = -1;

void step() {
  if (remaining == 0)
    throw Failure{};
  if (remaining > 0)
    --remaining;
}

struct Source {
  int value;
};

struct Element : Source {
  static inline int alive       = 0;
  static inline int assignments = 0;

  Element(Source s) : Source(s) {
    step();
    ++alive;
  }
  Element& operator=(Source s) {
    step();
    ++assignments;
    value = s.value;
    return *this;
  }
  Element(const Element&)            = delete;
  Element& operator=(const Element&) = delete;
  ~Element() { --alive; }
};

template <bool Sized>
struct Input {
  int length;
  int pos    = 0;
  int reads  = 0;
  bool begun = false;

  struct Iterator {
    using value_type      = Source;
    using difference_type = std::ptrdiff_t;
    Input* input;

    Source operator*() const {
      step();
      assert(input->reads == input->pos);
      ++input->reads;
      return {input->pos};
    }
    Iterator& operator++() {
      step();
      ++input->pos;
      return *this;
    }
    void operator++(int) { ++*this; }
    bool operator==(std::default_sentinel_t) const {
      step();
      return input->pos == input->length;
    }
  };

  int size() const
    requires Sized
  {
    assert(!begun);
    step();
    return length;
  }
  Iterator begin() {
    assert(!begun);
    step();
    begun = true;
    return {this};
  }
  std::default_sentinel_t end() {
    step();
    return {};
  }
};

static_assert(std::ranges::sized_range<Input<true>>);
static_assert(!std::ranges::sized_range<Input<false>>);
static_assert(!std::ranges::forward_range<Input<true>>);
static_assert(!std::ranges::common_range<Input<false>>);

template <bool Sized>
void test_exceptions(int length) {
  std::inplace_vector<Element, 4> v;
  Source initial[] = {{41}, {42}};
  // Fail each range access, iterator operation, assignment and construction in turn.
  for (int i = 0;; ++i) {
    v.assign_range(initial);
    assert(v.size() == 2 && v[0].value == 41 && v[1].value == 42 && Element::alive == 2);
    Input<Sized> input{length};
    Element::assignments = 0;
    remaining            = i;
    try {
      v.assign_range(input);
      assert(input.pos == length && input.reads == length);
      break;
    } catch (const Failure&) {
      assert(v.size() <= v.capacity() && Element::alive == static_cast<int>(v.size()));
      remaining = -1;
    }
  }
  remaining = -1;
  assert(static_cast<int>(v.size()) == length && Element::alive == length);
  LIBCPP_ASSERT(Element::assignments == (length < 2 ? length : 2));
  for (int i = 0; i < length; ++i)
    assert(v[i].value == i);
}

template <bool Sized, std::size_t N>
void test_overflow() {
  std::inplace_vector<Element, N> v;
  if constexpr (N != 0)
    v.emplace_back(Source{42});
  Input<Sized> input{N + 1};
  try {
    v.assign_range(input);
    assert(false);
  } catch (const std::bad_alloc&) {
  }
  assert(v.size() <= N && Element::alive == static_cast<int>(v.size()));
  if constexpr (Sized) {
    LIBCPP_ASSERT(!input.begun && input.reads == 0);
  } else {
    LIBCPP_ASSERT(input.reads == static_cast<int>(N));
  }
  v.assign_range(Input<Sized>{0});
  assert(v.empty() && Element::alive == 0);
  v.assign_range(Input<Sized>{N});
  assert(v.size() == N && Element::alive == static_cast<int>(N));
}

int main(int, char**) {
  for (int length = 0; length <= 4; ++length) {
    test_exceptions<true>(length);
    test_exceptions<false>(length);
  }
  test_overflow<true, 0>();
  test_overflow<false, 0>();
  test_overflow<true, 3>();
  test_overflow<false, 3>();
  assert(Element::alive == 0);

  int a[]                       = {1, 2, 3};
  std::inplace_vector<int, 2> v = {42};
  try {
    v.assign_range(std::span<int>(a));
    assert(false);
  } catch (const std::bad_alloc&) {
  }
  LIBCPP_ASSERT(v.size() == 1 && v.front() == 42);
  return 0;
}
