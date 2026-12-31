//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#ifndef TEST_INPLACE_VECTOR_FORWARD_ITERATOR_H
#define TEST_INPLACE_VECTOR_FORWARD_ITERATOR_H

#include <climits>
#include <iterator>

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

#endif // TEST_INPLACE_VECTOR_FORWARD_ITERATOR_H
