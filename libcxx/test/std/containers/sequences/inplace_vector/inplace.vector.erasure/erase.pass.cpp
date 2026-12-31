//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// UNSUPPORTED: c++03, c++11, c++14, c++17, c++20, c++23
// REQUIRES: c++experimental

// template<class T, size_t N, class U = T>
//   constexpr size_t erase(inplace_vector<T, N>& c, const U& value);
// template<class T, size_t N, class Predicate>
//   constexpr size_t erase_if(inplace_vector<T, N>& c, Predicate pred);

#include <inplace_vector>

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <memory>
#include <type_traits>
#include <utility>

struct Point {
  int x, y;
  bool operator==(const Point&) const = default;
};

struct Key {
  int value;
  int* calls;

  friend constexpr bool operator==(int x, const Key& key) {
    ++*key.calls;
    return x == key.value;
  }
};

struct Matches {
  int value;
  int* calls;

  constexpr bool operator()(int x) const {
    ++*calls;
    return x == value;
  }
};

template <std::size_t N>
constexpr bool test() {
  using V             = std::inplace_vector<int, N>;
  using Erase         = typename V::size_type (*)(V&, const int&);
  using Heterogeneous = typename V::size_type (*)(V&, const Key&);
  using EraseIf       = typename V::size_type (*)(V&, Matches);
  static_assert(std::is_same_v<decltype(&std::erase<int, N>), Erase>);
  static_assert(std::is_same_v<decltype(&std::erase<int, N, Key>), Heterogeneous>);
  static_assert(std::is_same_v<decltype(&std::erase_if<int, N, Matches>), EraseIf>);

  for (std::size_t n = 0; n <= N; ++n) {
    for (unsigned mask = 0; mask < (1u << n); ++mask) {
      V original;
      V expected;
      for (std::size_t i = 0; i < n; ++i) {
        if ((mask & (1u << i)) != 0)
          original.push_back(-1);
        else {
          original.push_back(static_cast<int>(i));
          expected.push_back(static_cast<int>(i));
        }
      }
      auto check = [&](const V& v) {
        assert(v.capacity() == N && v.size() == expected.size());
        for (std::size_t i = 0; i < v.size(); ++i)
          assert(v[i] == expected[i]);
      };

      for (bool use_predicate : {false, true}) {
        V v          = original;
        int calls    = 0;
        auto removed = use_predicate ? std::erase_if(v, Matches{-1, &calls}) : std::erase(v, Key{-1, &calls});
        assert(removed == n - expected.size());
        assert(calls == static_cast<int>(n));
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
    }
  }
  return true;
}

constexpr bool test_alias() {
  using V = std::inplace_vector<int, 6>;
  for (std::size_t i = 0; i < 6; ++i) {
    V v{1, 2, 1, 3, 2, 1};
    V expected = v;
    auto it    = std::remove(expected.begin(), expected.end(), expected[i]);
    expected.erase(it, expected.end());
    auto old_size = v.size();
    assert(std::erase(v, v[i]) == old_size - expected.size());
    assert(v.size() == expected.size());
    for (std::size_t j = 0; j < v.size(); ++j)
      assert(v[j] == expected[j]);
  }
  return true;
}

void test_owners() {
  std::inplace_vector<std::unique_ptr<int>, 5> v;
  v.emplace_back(nullptr);
  v.push_back(std::make_unique<int>(1));
  v.push_back(std::make_unique<int>(2));
  v.emplace_back(nullptr);
  v.push_back(std::make_unique<int>(3));
  auto* first = v[1].get();
  auto* last  = v[4].get();
  assert(std::erase(v, nullptr) == 2);
  assert(v.size() == 3 && v.front().get() == first && v.back().get() == last);
  assert(std::erase_if(v, [](const auto& p) { return *p == 2; }) == 1);
  assert(v.size() == 2 && v.front().get() == first && v.back().get() == last);
}

int main(int, char**) {
  std::inplace_vector<Point, 3> points{{1, 2}, {3, 4}, {1, 2}};
  assert(std::erase(points, {1, 2}) == 2);
  assert(points.size() == 1 && points.front().x == 3 && points.front().y == 4);

  assert(test<0>() && test<1>() && test<4>() && test_alias());
  static_assert(test<0>() && test<1>() && test<4>() && test_alias());
  test_owners();
  return 0;
}
