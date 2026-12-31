//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// UNSUPPORTED: c++03, c++11, c++14, c++17, c++20, c++23
// REQUIRES: c++experimental

// constexpr iterator erase(const_iterator position);
// constexpr iterator erase(const_iterator first, const_iterator last);

#include <cassert>
#include <cstddef>
#include <inplace_vector>
#include <memory>
#include <type_traits>
#include <utility>

template <std::size_t N>
constexpr void test_case(std::size_t n, std::size_t first, std::size_t last, bool single) {
  using V = std::inplace_vector<int, N>;
  V v;
  for (std::size_t i = 0; i < n; ++i)
    v.push_back(static_cast<int>(i));

  auto begin            = v.begin();
  decltype(auto) result = single ? v.erase(v.cbegin() + first) : v.erase(v.cbegin() + first, v.cbegin() + last);
  static_assert(std::is_same_v<decltype(result), typename V::iterator>);
  assert(v.capacity() == N);
  assert(result == v.begin() + first);
  if (first != 0)
    assert(begin == v.begin() && *begin == 0);
  if (last == n)
    assert(result == v.end());
  else {
    assert(*result == static_cast<int>(last));
    *result = -1;
    assert(v[first] == -1);
    *result = static_cast<int>(last);
  }

  auto check = [=](const V& x) {
    assert(x.size() == n - (last - first));
    for (std::size_t i = 0; i < x.size(); ++i)
      assert(x[i] == static_cast<int>(i < first ? i : i + (last - first)));
  };
  check(v);
  V copy(v);
  check(copy);
  V assigned;
  assigned = v;
  check(assigned);
  V moved(std::move(v));
  check(moved);
  assigned = std::move(copy);
  check(assigned);
}

template <std::size_t N>
constexpr bool test() {
  using V      = std::inplace_vector<int, N>;
  using Single = typename V::iterator (V::*)(typename V::const_iterator);
  using Range  = typename V::iterator (V::*)(typename V::const_iterator, typename V::const_iterator);
  static_assert(std::is_same_v<decltype(static_cast<Single>(&V::erase)), Single>);
  static_assert(std::is_same_v<decltype(static_cast<Range>(&V::erase)), Range>);
  for (std::size_t n = 0; n <= N; ++n) {
    for (std::size_t first = 0; first <= n; ++first) {
      if (first < n)
        test_case<N>(n, first, first + 1, true);
      for (std::size_t last = first; last <= n; ++last)
        test_case<N>(n, first, last, false);
    }
  }
  return true;
}

struct AssignOnly {
  static inline int assignments;
  static inline int destructions;
  int value;

  explicit AssignOnly(int v) : value(v) {}
  AssignOnly(const AssignOnly&) = delete;
  AssignOnly(AssignOnly&&)      = delete;
  AssignOnly& operator=(AssignOnly&& other) {
    assert(this != &other);
    value = std::exchange(other.value, -1);
    ++assignments;
    return *this;
  }
  ~AssignOnly() { ++destructions; }
};

void test_counts() {
  for (int first = 0; first <= 5; ++first) {
    for (int last = first; last <= 5; ++last) {
      std::inplace_vector<AssignOnly, 5> v;
      for (int i = 0; i < 5; ++i)
        v.emplace_back(i);
      AssignOnly::assignments = AssignOnly::destructions = 0;
      auto it                                            = v.erase(v.cbegin() + first, v.cbegin() + last);
      assert(it == v.begin() + first);
      assert(AssignOnly::assignments == (first == last ? 0 : 5 - last));
      assert(AssignOnly::destructions == last - first);
      assert(static_cast<int>(v.size()) == 5 - (last - first));
      for (int i = 0; i < static_cast<int>(v.size()); ++i)
        assert(v[i].value == (i < first ? i : i + last - first));
    }
  }
  std::inplace_vector<AssignOnly, 5> v;
  for (int i = 0; i < 4; ++i)
    v.emplace_back(i);
  AssignOnly& prefix      = v.front();
  auto it                 = v.begin();
  AssignOnly::assignments = AssignOnly::destructions = 0;
  auto next                                          = v.erase(v.cbegin() + 1);
  assert(next == v.begin() + 1 && next->value == 2);
  assert(AssignOnly::assignments == 2 && AssignOnly::destructions == 1);
  assert(&prefix == &v.front() && prefix.value == 0 && it == v.begin());
}

void test_owners() {
  std::inplace_vector<std::unique_ptr<int>, 4> v;
  for (int i = 0; i < 4; ++i)
    v.push_back(std::make_unique<int>(i));
  int* last = v.back().get();
  auto next = v.erase(v.begin() + 1, v.begin() + 3);
  assert(v.size() == 2 && *v.front() == 0 && next->get() == last);
  next = v.erase(v.begin());
  assert(next == v.begin());
  assert(v.size() == 1 && v.front().get() == last && *v.front() == 3);
}

int main(int, char**) {
  assert(test<0>() && test<1>() && test<4>());
  static_assert(test<0>() && test<1>() && test<4>());
  test_counts();
  test_owners();
  return 0;
}
