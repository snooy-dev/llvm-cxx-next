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
#include <ranges>
#include <span>

#include "test_macros.h"

struct Failure {
  bool conversion;
};
int remaining = -1;

void step(bool conversion = false) {
  if (remaining == 0)
    throw Failure{conversion};
  if (remaining > 0)
    --remaining;
}

struct Element {
  static inline int alive = 0;
  int value;

  Element(int i) : value(i) {
    step(true);
    ++alive;
  }
  Element(const Element& other) : Element(other.value) {}
  ~Element() { --alive; }
};

template <bool Sized>
struct Input {
  int pos    = 0;
  int reads  = 0;
  bool begun = false;

  struct Iterator {
    using value_type      = int;
    using difference_type = std::ptrdiff_t;

    Input* input;

    int operator*() const {
      step();
      assert(input->reads == input->pos);
      ++input->reads;
      return input->pos;
    }
    Iterator& operator++() {
      step();
      ++input->pos;
      return *this;
    }
    void operator++(int) { ++*this; }
    bool operator==(std::default_sentinel_t) const {
      step();
      return input->pos == 3;
    }
  };

  int size() const
    requires Sized
  {
    assert(!begun);
    step();
    return 3;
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
void test_exceptions() {
  std::inplace_vector<Element, 4> v;
  auto* first = &v.emplace_back(42);
  // Fail each range access, iterator operation and element conversion in turn.
  for (int i = 0;; ++i) {
    Input<Sized> input;
    remaining = i;
    try {
      v.append_range(input);
      assert(input.pos == 3 && input.reads == 3);
      break;
    } catch (const Failure& failure) {
      assert(v.size() >= 1 && &v.front() == first && v.front().value == 42);
      if (failure.conversion)
        assert(v.size() == 1);
      LIBCPP_ASSERT(v.size() == 1 && Element::alive == 1);
      while (v.size() > 1)
        v.pop_back();
      assert(Element::alive == 1);
    }
  }
  remaining = -1;
  assert(v.size() == 4 && Element::alive == 4 && &v.front() == first && v.front().value == 42);
  assert(v[1].value == 0 && v[2].value == 1 && v[3].value == 2);
}

template <class V, class R>
void check_overflow(V& v, R& input) {
  auto n = v.size();
  try {
    v.append_range(input);
    assert(false);
  } catch (const std::bad_alloc&) {
  }
  assert(v.size() == n);
}

template <bool Sized>
void test_overflow() {
  std::inplace_vector<Element, 3> v;
  auto* first = &v.emplace_back(42);
  Input<Sized> input;
  check_overflow(v, input);
  assert(&v.front() == first && v.front().value == 42 && Element::alive == 1);
  if constexpr (Sized)
    LIBCPP_ASSERT(!input.begun && input.reads == 0);
  else
    LIBCPP_ASSERT(input.pos == 2 && input.reads == 2);

  int a[] = {5, 6};
  v.append_range(a);
  assert(v.size() == 3 && v[1].value == 5 && v[2].value == 6 && Element::alive == 3);
  Input<Sized> full;
  check_overflow(v, full);
  LIBCPP_ASSERT(full.reads == 0);

  std::inplace_vector<Element, 0> zero;
  Input<Sized> nonempty;
  check_overflow(zero, nonempty);
  LIBCPP_ASSERT(nonempty.reads == 0);
}

int main(int, char**) {
  test_exceptions<false>();
  test_exceptions<true>();
  test_overflow<false>();
  test_overflow<true>();
  assert(Element::alive == 0);

  // LWG 4396 does not impose a static size mandate on append_range.
  int a[]                       = {1, 2, 3};
  std::inplace_vector<int, 2> v = {42};
  check_overflow(v, a);
  std::span<int> dynamic(a);
  check_overflow(v, dynamic);
  assert(v.front() == 42);

  std::unique_ptr<int> owners[] = {std::make_unique<int>(1), std::make_unique<int>(2)};
  auto moves                    = owners | std::views::filter([](const auto&) { return true; }) | std::views::as_rvalue;
  static_assert(!std::ranges::sized_range<decltype(moves)>);
  std::inplace_vector<std::unique_ptr<int>, 2> pointers;
  pointers.emplace_back(std::make_unique<int>(42));
  check_overflow(pointers, moves);
  assert(*pointers.front() == 42);
  LIBCPP_ASSERT(!owners[0] && owners[1] && *owners[1] == 2);

  Element src[] = {1, 2, 3};
  std::inplace_vector<Element, 4> dest;
  dest.emplace_back(42);
  for (int i = 0; i < 3; ++i) {
    remaining = i;
    try {
      dest.append_range(src);
      assert(false);
    } catch (const Failure&) {
    }
    assert(dest.size() >= 1 && dest.front().value == 42);
    LIBCPP_ASSERT(dest.size() == 1);
    while (dest.size() > 1)
      dest.pop_back();
    assert(Element::alive == 4);
  }
  return 0;
}
