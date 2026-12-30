//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// <queue>

// void pop(); // constexpr since C++26

#include <queue>
#include <list>
#include <cassert>
#include <memory>

#include "test_macros.h"

template <class Adaptor>
TEST_CONSTEXPR_CXX26 bool test() {
  Adaptor q;
  assert(q.empty());
  assert(q.size() == 0);
  const int first = 1;
  q.push(first);
  q.push(2);
  q.push(3);
  const Adaptor& c = q;
  assert(c.size() == 3);
  assert(c.front() == 1);
  assert(c.back() == 3);
  q.pop();
  assert(q.size() == 2);
  assert(q.front() == 2);
  assert(q.back() == 3);
  q.pop();
  assert(q.size() == 1);
  assert(q.front() == 3);
  assert(q.back() == 3);
  q.pop();
  assert(q.size() == 0);
  assert(q.empty());
#if TEST_STD_VER >= 17
  int& value = q.emplace(4);
  assert(value == 4);
#endif
  return true;
}

int main(int, char**) {
  assert(test<std::queue<int> >());
#if TEST_STD_VER >= 26
  static_assert(std::queue<int>(std::allocator<int>()).empty());
  static_assert(test<std::queue<int>>());
  static_assert(test<std::queue<int, std::list<int>>>());
#endif
  return 0;
}
