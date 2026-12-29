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
#include <iterator>
#include <optional>
#include <ranges>
#include <type_traits>
#include <utility>

template <class V>
concept HasTryAppendRange = requires(V& v) { v.try_append_range(v); };

constexpr bool test() {
  using V = std::inplace_vector<int, 3>;
  static_assert(std::ranges::contiguous_range<V>);
  static_assert(std::ranges::contiguous_range<const V>);
  static_assert(!HasTryAppendRange<V>);
  static_assert(std::is_same_v<decltype(std::declval<V&>().try_push_back(0)), std::optional<int&>>);
  static_assert(std::is_same_v<decltype(std::declval<V&>().try_emplace_back(0)), std::optional<int&>>);
  static_assert(V::capacity() == 3 && V::max_size() == 3);

  V v;
  const V& cv = v;
  assert(v.empty() && v.begin() == v.end());
  V::reserve(3);
  const int first = 42;
  int& ref        = v.push_back(first);
  assert(&ref == v.data() && cv.front() == 42);
  int& second = v.emplace_back(7);
  assert(&second == &v.at(1));
  auto last = v.try_push_back(9);
  assert(last && &*last == &v.back());
  *last = 5;
  V::shrink_to_fit();
  assert(v.size() == 3 && cv[2] == 5 && cv.at(1) == 7);
  assert(cv.data() == &ref && &cv.back() == &cv.front() + 2);
  assert(std::to_address(v.begin()) == v.data());
  assert(cv.cend() - cv.cbegin() == 3 && cv.end() - cv.begin() == 3);
  assert(*v.rbegin() == 5 && *(v.rend() - 1) == 42);
  assert(*cv.crbegin() == 5 && *(cv.crend() - 1) == 42);
  assert(!v.try_push_back(first) && !v.try_emplace_back(11));
  assert(v.size() == 3 && v.back() == 5);
  v.pop_back();
  assert(v.size() == 2 && v.back() == 7);
  auto replacement = v.try_emplace_back(13);
  assert(replacement && &*replacement == &v[2] && v.back() == 13);
  v.clear();
  assert(v.empty());
  int& a = v.unchecked_push_back(first);
  int& b = v.unchecked_push_back(10);
  int& c = v.unchecked_emplace_back(11);
  assert(&a == &v.front() && &b == &v[1] && &c == &v.back());
  assert(v.size() == 3 && v[0] == 42 && v[1] == 10 && v[2] == 11);
  v.clear();
  auto lvalue = v.try_push_back(first);
  assert(lvalue && &*lvalue == &v.front() && *lvalue == first);
  return true;
}

int main(int, char**) {
  test();
  static_assert(test());
  return 0;
}
