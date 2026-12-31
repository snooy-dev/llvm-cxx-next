//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// <deque>

// deque(const deque&);
// deque(const deque&, const allocator_type&);

#include "asan_testing.h"
#include <deque>
#include <cassert>

#include "test_macros.h"
#include "test_allocator.h"
#include "min_allocator.h"

template <class C>
void test(const C& x) {
  C c(x);
  assert(c == x);
  LIBCPP_ASSERT(is_double_ended_contiguous_container_asan_correct(c));
  LIBCPP_ASSERT(is_double_ended_contiguous_container_asan_correct(x));
}

#if TEST_STD_VER >= 11
// Cross block boundaries with a small number of elements.
struct Large {
  int value;
  char padding[256] = {};

  constexpr explicit Large(int i) : value(i) {}
};

TEST_CONSTEXPR_CXX26 bool test_copy(int n) {
  using A = other_allocator<Large>;
  using C = std::deque<Large, A>;
  C source(A(3));
  for (int i = n; i > 0; --i)
    source.emplace_front(i);

  C copy(source);
  C copy_alloc(source, A(4));
  assert(copy.size() == source.size());
  assert(copy_alloc.size() == source.size());
  assert(source.get_allocator() == A(3));
  assert(copy.get_allocator() == A(-2));
  assert(copy_alloc.get_allocator() == A(4));
  for (int i = 0; i < n; ++i) {
    assert(copy[i].value == i + 1);
    copy[i].value = -1;
    assert(copy_alloc[i].value == i + 1);
    copy_alloc[i].value = -2;
    assert(source[i].value == i + 1);
  }
  return true;
}
#endif

int main(int, char**) {
#if TEST_STD_VER >= 11
  assert(test_copy(0));
  assert(test_copy(17));
#endif
#if TEST_STD_VER >= 26
  static_assert(test_copy(0));
  static_assert(test_copy(17));
#endif
  {
    int ab[] = {3, 4, 2, 8, 0, 1, 44, 34, 45, 96, 80, 1, 13, 31, 45};
    int* an  = ab + sizeof(ab) / sizeof(ab[0]);
    test(std::deque<int>(ab, an));
  }
  {
    std::deque<int, test_allocator<int> > v(3, 2, test_allocator<int>(5));
    std::deque<int, test_allocator<int> > v2 = v;
    assert(v2 == v);
    assert(v2.get_allocator() == v.get_allocator());
    LIBCPP_ASSERT(is_double_ended_contiguous_container_asan_correct(v));
    LIBCPP_ASSERT(is_double_ended_contiguous_container_asan_correct(v2));
  }
#if TEST_STD_VER >= 11
  {
    std::deque<int, other_allocator<int> > v(3, 2, other_allocator<int>(5));
    std::deque<int, other_allocator<int> > v2 = v;
    assert(v2 == v);
    assert(v2.get_allocator() == other_allocator<int>(-2));
    LIBCPP_ASSERT(is_double_ended_contiguous_container_asan_correct(v));
    LIBCPP_ASSERT(is_double_ended_contiguous_container_asan_correct(v2));
  }
  {
    int ab[] = {3, 4, 2, 8, 0, 1, 44, 34, 45, 96, 80, 1, 13, 31, 45};
    int* an  = ab + sizeof(ab) / sizeof(ab[0]);
    test(std::deque<int, min_allocator<int>>(ab, an));
  }
  {
    std::deque<int, min_allocator<int> > v(3, 2, min_allocator<int>());
    std::deque<int, min_allocator<int> > v2 = v;
    assert(v2 == v);
    assert(v2.get_allocator() == v.get_allocator());
    LIBCPP_ASSERT(is_double_ended_contiguous_container_asan_correct(v));
    LIBCPP_ASSERT(is_double_ended_contiguous_container_asan_correct(v2));
  }
#endif

  return 0;
}
