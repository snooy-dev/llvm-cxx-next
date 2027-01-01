//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// UNSUPPORTED: c++03, c++11, c++14, c++17, c++20, c++23
// REQUIRES: c++experimental

// constexpr iterator emplace(const_iterator position, Args&&... args);
// constexpr iterator insert(const_iterator position, const T& x);
// constexpr iterator insert(const_iterator position, T&& x);
// constexpr iterator insert(const_iterator position, size_type n, const T& x);

#include <inplace_vector>

#include <cassert>
#include <cstddef>
#include <memory>
#include <type_traits>
#include <utility>

#include "test_macros.h"

enum class Kind { Emplace, Copy, Move, Fill };

template <std::size_t N>
constexpr bool test() {
  using V    = std::inplace_vector<int, N>;
  using I    = typename V::iterator;
  using C    = typename V::const_iterator;
  using Copy = I (V::*)(C, const int&);
  using Move = I (V::*)(C, int&&);
  using Fill = I (V::*)(C, typename V::size_type, const int&);
  static_assert(std::is_same_v<decltype(&V::template emplace<int>), Move>);
  static_assert(std::is_same_v<decltype(static_cast<Copy>(&V::insert)), Copy>);
  static_assert(std::is_same_v<decltype(static_cast<Move>(&V::insert)), Move>);
  static_assert(std::is_same_v<decltype(static_cast<Fill>(&V::insert)), Fill>);

  for (std::size_t size = 0; size <= N; ++size) {
    for (std::size_t pos = 0; pos <= size; ++pos) {
      for (std::size_t count = 0; count <= N - size; ++count) {
        for (Kind kind : {Kind::Emplace, Kind::Copy, Kind::Move, Kind::Fill}) {
          if (kind != Kind::Fill && count != 1)
            continue;
          V v;
          for (std::size_t i = 0; i < size; ++i)
            v.push_back(static_cast<int>(i));
          auto first      = v.begin();
          auto p          = v.cbegin() + pos;
          const int value = 42;
          I result;
          switch (kind) {
          case Kind::Emplace:
            result = v.emplace(p, 42);
            break;
          case Kind::Copy:
            result = v.insert(p, value);
            break;
          case Kind::Move:
            result = v.insert(p, 42);
            break;
          case Kind::Fill:
            result = v.insert(p, count, value);
            break;
          }
          assert(result == v.begin() + pos);
          assert(v.size() == size + count && v.capacity() == N);
          if (pos != 0)
            assert(first == v.begin() && *first == 0);
          for (std::size_t i = 0; i < v.size(); ++i)
            assert(v[i] == (i < pos ? static_cast<int>(i) : i < pos + count ? value : static_cast<int>(i - count)));
          if (count != 0) {
            *result = 43;
            assert(v[pos] == 43);
          }
        }
      }
    }
  }
  return true;
}

template <bool ThrowingSwap>
struct Element {
  static inline int operations;
  int value;

  explicit Element(int v) : value(v) { ++operations; }
  explicit Element(const int* v, int add) : Element(*v + add) {}
  Element(const Element& x) : Element(x.value) {}
  Element(Element&& x) : Element(std::exchange(x.value, -1)) {}
  Element& operator=(const Element& x) {
    value = x.value;
    ++operations;
    return *this;
  }
  Element& operator=(Element&& x) {
    assert(this != &x);
    value = std::exchange(x.value, -1);
    ++operations;
    return *this;
  }

  friend void swap(Element&, Element&)
    requires(!ThrowingSwap)
  = delete;
  friend void swap(Element&, Element&)
    requires ThrowingSwap
  {
#ifndef TEST_HAS_NO_EXCEPTIONS
    throw 1;
#else
    assert(false);
#endif
  }
};

template <bool ThrowingSwap>
void test_aliases() {
  using T = Element<ThrowingSwap>;
  using V = std::inplace_vector<T, 8>;
  static_assert(std::is_swappable_v<T> == ThrowingSwap);
  for (int pos = 0; pos <= 4; ++pos) {
    for (int source = 0; source < 4; ++source) {
      auto check = [&](int count, auto insert) {
        V v;
        for (int i = 0; i < 4; ++i)
          v.emplace_back(i);
        T::operations = 0;
        auto result   = insert(v, v.cbegin() + pos);
        assert(result == v.begin() + pos);
        assert(static_cast<int>(v.size()) == 4 + count);
        for (int i = 0; i < 4 + count; ++i)
          assert(v[i].value == (i < pos ? i : i < pos + count ? source : i - count));
        if (count == 0)
          assert(T::operations == 0);
        LIBCPP_ASSERT(T::operations <= 1 + count + (4 - pos));
      };
      check(1, [&](V& v, auto p) { return v.emplace(p, v[source]); });
      check(1, [&](V& v, auto p) { return v.emplace(p, v[source].value); });
      check(1, [&](V& v, auto p) { return v.emplace(p, &v[source].value, 0); });
      check(1, [&](V& v, auto p) { return v.insert(p, v[source]); });
      T external(source);
      check(1, [&](V& v, auto p) { return v.insert(p, std::move(external)); });
      for (int n = 0; n <= 4; ++n)
        check(n, [&](V& v, auto p) { return v.insert(p, n, v[source]); });
    }
  }
}

struct Owner {
  std::unique_ptr<int> ptr;
  explicit Owner(int& n, std::unique_ptr<int>&& p) : ptr(std::move(p)) { *ptr += n; }
};

void test_forwarding() {
  std::inplace_vector<Owner, 3> v;
  int n = 2;
  v.emplace(v.cend(), n, std::make_unique<int>(1));
  auto* original = v.front().ptr.get();
  auto p         = std::make_unique<int>(4);
  auto* inserted = p.get();
  auto it        = v.emplace(v.cbegin(), n, std::move(p));
  assert(!p && it->ptr.get() == inserted && *it->ptr == 6);
  Owner other(n, std::make_unique<int>(5));
  auto* moved = other.ptr.get();
  it          = v.insert(v.cbegin() + 1, std::move(other));
  assert(!other.ptr && it->ptr.get() == moved && *it->ptr == 7);
  assert(v.front().ptr.get() == inserted && v.back().ptr.get() == original);
}

int main(int, char**) {
  assert(test<0>() && test<1>() && test<6>());
  static_assert(test<0>() && test<1>() && test<6>());
  test_aliases<false>();
  test_aliases<true>();
  test_forwarding();
  return 0;
}
