//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// UNSUPPORTED: c++03, c++11, c++14, c++17, c++20, c++23
// REQUIRES: c++experimental

// constexpr inplace_vector(const inplace_vector&);
// constexpr inplace_vector(inplace_vector&&) noexcept(N == 0 || is_nothrow_move_constructible_v<T>);

#include <cassert>
#include <cstddef>
#include <inplace_vector>
#include <type_traits>
#include <utility>

struct CopyOnly {
  int value;

  explicit CopyOnly(int v) : value(v) {}
  explicit CopyOnly(const CopyOnly& other) : value(other.value) {}
  CopyOnly(CopyOnly&&)                 = delete;
  CopyOnly& operator=(const CopyOnly&) = delete;
};

struct MoveOnly {
  int value;

  explicit MoveOnly(int v) : value(v) {}
  MoveOnly(MoveOnly&& other) noexcept : value(std::exchange(other.value, -1)) {}
  MoveOnly& operator=(MoveOnly&&) = delete;
};

template <std::size_t N>
void test_copy(std::size_t n) {
  using V = std::inplace_vector<CopyOnly, N>;
  static_assert(std::is_convertible_v<const V&, V>);
  static_assert(std::is_copy_assignable_v<V> == (N == 0));
  V src;
  for (std::size_t i = 0; i < n; ++i)
    src.emplace_back(static_cast<int>(i));

  const V& original = src;
  V direct(original);
  V copy = original;
  assert(direct.size() == n && copy.size() == n && original.size() == n);
  for (std::size_t i = 0; i < n; ++i) {
    assert(direct[i].value == static_cast<int>(i));
    direct[i].value = -1;
    assert(copy[i].value == static_cast<int>(i));
    copy[i].value = -2;
    assert(original[i].value == static_cast<int>(i));
  }
}

template <std::size_t N>
void test_move(std::size_t n) {
  using V = std::inplace_vector<MoveOnly, N>;
  static_assert(std::is_convertible_v<V&&, V>);
  static_assert(std::is_nothrow_move_constructible_v<V>);
  static_assert(std::is_copy_constructible_v<V> == (N == 0));
  static_assert(std::is_move_assignable_v<V> == (N == 0));
  V src;
  for (std::size_t i = 0; i < n; ++i)
    src.emplace_back(static_cast<int>(i));
  V direct(std::move(src));
  assert(direct.size() == n);
  for (std::size_t i = 0; i < n; ++i)
    assert(direct[i].value == static_cast<int>(i));
  src.clear();
  if constexpr (N != 0) {
    src.emplace_back(42);
    assert(src.front().value == 42);
  }
  V moved = std::move(direct);
  assert(moved.size() == n);
  for (std::size_t i = 0; i < n; ++i)
    assert(moved[i].value == static_cast<int>(i));
}

struct Mixed {
  static inline int moves = 0;
  int value;

  explicit Mixed(int v) : value(v) {}
  Mixed(const Mixed&) = default;
  Mixed(Mixed&& other) : value(other.value) { ++moves; }
};

void test_mixed() {
  using V = std::inplace_vector<Mixed, 2>;
  static_assert(std::is_trivially_copy_constructible_v<V>);
  static_assert(!std::is_trivially_move_constructible_v<V>);
  static_assert(!std::is_nothrow_move_constructible_v<V>);
  V src;
  src.emplace_back(3);
  src.emplace_back(4);
  V copy(src);
  assert(Mixed::moves == 0);
  V moved(std::move(copy));
  assert(Mixed::moves == 2);
  assert(moved.size() == 2 && moved[0].value == 3 && moved[1].value == 4);
}

constexpr bool test_scalar() {
  using V = std::inplace_vector<int, 3>;
  V src{1, 2, 3};
  src.resize(1);
  V copy  = src;
  V moved = std::move(src);
  assert(copy.size() == 1 && copy.front() == 1);
  assert(moved.size() == 1 && moved.front() == 1);
  moved.clear();
  V empty_copy(moved);
  V empty_move(std::move(moved));
  assert(empty_copy.empty() && empty_move.empty());
  return true;
}

int main(int, char**) {
  test_copy<0>(0);
  test_move<0>(0);
  for (std::size_t n = 0; n <= 1; ++n) {
    test_copy<1>(n);
    test_move<1>(n);
  }
  for (std::size_t n = 0; n <= 4; ++n) {
    test_copy<4>(n);
    test_move<4>(n);
  }
  test_mixed();
  assert(test_scalar());
  static_assert(test_scalar());
  return 0;
}
