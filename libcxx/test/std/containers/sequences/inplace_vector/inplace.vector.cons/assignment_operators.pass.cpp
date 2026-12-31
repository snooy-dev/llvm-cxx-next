//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// UNSUPPORTED: c++03, c++11, c++14, c++17, c++20, c++23
// REQUIRES: c++experimental

// constexpr inplace_vector& operator=(const inplace_vector&);
// constexpr inplace_vector& operator=(inplace_vector&&) noexcept(see below);
// constexpr inplace_vector& operator=(initializer_list<T>);

#include <cassert>
#include <cstddef>
#include <initializer_list>
#include <inplace_vector>
#include <memory>
#include <type_traits>
#include <utility>

template <class T, std::size_t N>
constexpr void check_signatures() {
  using V                = std::inplace_vector<T, N>;
  constexpr bool nothrow = N == 0 || (std::is_nothrow_move_assignable_v<T> && std::is_nothrow_move_constructible_v<T>);
  using Copy             = V& (V::*)(const V&);
  using Move             = V& (V::*)(V&&) noexcept(nothrow);
  using List             = V& (V::*)(std::initializer_list<T>);
  static_assert(std::is_same_v<decltype(static_cast<Copy>(&V::operator=)), Copy>);
  static_assert(std::is_same_v<decltype(static_cast<Move>(&V::operator=)), Move>);
  static_assert(std::is_same_v<decltype(static_cast<List>(&V::operator=)), List>);
  static_assert(std::is_nothrow_move_assignable_v<V> == nothrow);
  static_assert(std::is_void_v<decltype(std::declval<V&>().assign(std::initializer_list<T>{}))>);
}

template <std::size_t N>
constexpr void test_sizes() {
  check_signatures<int, N>();
  using V = std::inplace_vector<int, N>;
  for (std::size_t n = 0; n <= N; ++n) {
    for (std::size_t m = 0; m <= N; ++m) {
      const V src(m, 42);
      V dst(n, -1);
      assert(&(dst = src) == &dst);
      assert(dst.size() == m && src.size() == m);
      for (std::size_t i = 0; i < m; ++i)
        assert(dst[i] == 42 && src[i] == 42);

      V other(n, -1);
      assert(&(other = std::move(dst)) == &other);
      assert(other.size() == m);
      for (int x : other)
        assert(x == 42);
      assert(&(dst = {}) == &dst);
      assert(dst.empty());
    }
  }
}

template <class... Args>
constexpr void test_after_shrink(Args... args) {
  using V                           = std::inplace_vector<int, 2>;
  std::initializer_list<int> values = {args...};
  V a{3, 4}, b{3, 4};
  a = {args...};
  b = values;

  auto check = [values](const V& v) {
    assert(v.size() == values.size());
    for (std::size_t i = 0; i < v.size(); ++i)
      assert(v[i] == values.begin()[i]);
  };
  V copy(a);
  check(copy);
  V dst;
  dst = a;
  check(dst);
  V moved(std::move(a));
  check(moved);
  V move_dst{3, 4};
  move_dst = std::move(b);
  check(move_dst);
}

constexpr bool test() {
  test_sizes<0>();
  test_sizes<1>();
  test_sizes<4>();
  test_after_shrink(5);
  test_after_shrink();
  std::inplace_vector<int, 4> a, b;
  assert(&(a = b = {2, 7}) == &a);
  assert(a.size() == 2 && a[0] == 2 && a[1] == 7);
  assert(b.size() == 2 && b[0] == 2 && b[1] == 7);
  std::initializer_list<int> values = {1};
  assert(&(a = values) == &a);
  assert(a.size() == 1 && a[0] == 1);
  assert(&(a = {}) == &a);
  assert(a.empty());
  return true;
}

struct Mixed {
  int value;

  explicit Mixed(int v) : value(v) {}
  Mixed(const Mixed&)            = default;
  Mixed& operator=(const Mixed&) = default;
  Mixed(Mixed&& other) noexcept : value(std::exchange(other.value, -1)) {}
  Mixed& operator=(Mixed&& other) noexcept {
    value = std::exchange(other.value, -1);
    return *this;
  }
};

void test_mixed() {
  check_signatures<Mixed, 2>();
  using V = std::inplace_vector<Mixed, 2>;
  static_assert(std::is_trivially_copy_assignable_v<V>);
  static_assert(!std::is_trivially_move_assignable_v<V>);
  V a, b;
  a.emplace_back(1);
  a.emplace_back(2);
  b.emplace_back(0);
  assert(&(b = std::move(a)) == &b);
  assert(b.size() == 2 && b[0].value == 1 && b[1].value == 2);
  for (const Mixed& x : a)
    assert(x.value == -1);
  assert(&(a = b) == &a);
  assert(a.size() == 2 && a[0].value == 1 && a[1].value == 2);
}

void test_move_only() {
  using V = std::inplace_vector<std::unique_ptr<int>, 2>;
  static_assert(!std::is_copy_assignable_v<V>);
  static_assert(std::is_nothrow_move_assignable_v<V>);
  V a, b;
  a.push_back(std::make_unique<int>(3));
  a.push_back(std::make_unique<int>(5));
  b.push_back(std::make_unique<int>(0));
  assert(&(b = std::move(a)) == &b);
  assert(b.size() == 2 && *b[0] == 3 && *b[1] == 5);
  a.clear();
  a.push_back(std::make_unique<int>(7));
  assert(&(b = std::move(a)) == &b);
  assert(b.size() == 1 && *b[0] == 7);
  V& alias = b;
  assert(&(b = std::move(alias)) == &b);
  b.clear();
  b.push_back(std::make_unique<int>(9));
  assert(*b.front() == 9);
}

int main(int, char**) {
  assert(test());
  static_assert(test());
  test_mixed();
  test_move_only();
  return 0;
}
