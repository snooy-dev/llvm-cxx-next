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
#include <limits>
#include <new>
#include <utility>

enum class Operation { Construct, Copy, Move, CopyAssign, MoveAssign };

struct Element {
  static inline int live     = 0;
  static inline int attempts = 0;
  static inline int fail_at  = 0;
  int value;

  static void check(Operation op) {
    if (++attempts == fail_at)
      throw op;
  }
  explicit Element(int x) : value(x) {
    check(Operation::Construct);
    ++live;
  }
  Element(const Element& x) : value(x.value) {
    check(Operation::Copy);
    ++live;
  }
  Element(Element&& x) : value(std::exchange(x.value, -1)) {
    check(Operation::Move);
    ++live;
  }
  Element& operator=(const Element& x) {
    value = x.value;
    check(Operation::CopyAssign);
    return *this;
  }
  Element& operator=(Element&& x) {
    assert(this != &x);
    value = std::exchange(x.value, -1);
    check(Operation::MoveAssign);
    return *this;
  }
  ~Element() { --live; }
};

template <class Insert>
void test_failures(std::size_t pos, Insert insert) {
  int steps = 0;
  for (int fail = 0; fail <= steps; ++fail) {
    assert(Element::live == 0);
    std::inplace_vector<Element, 8> v;
    for (int i = 0; i < 4; ++i)
      v.emplace_back(i);
    Element x(7);
    Element::attempts = 0;
    Element::fail_at  = fail;
    try {
      insert(v, v.cbegin() + pos, x);
      assert(fail == 0);
      steps = Element::attempts;
    } catch (Operation op) {
      assert(fail != 0 && Element::attempts == fail);
      assert(v.size() >= pos && v.size() <= v.capacity());
      for (std::size_t i = 0; i < pos; ++i)
        assert(v[i].value == static_cast<int>(i));
      if (op == Operation::Construct) {
        assert(v.size() == 4);
        for (std::size_t i = 0; i < v.size(); ++i)
          assert(v[i].value == static_cast<int>(i));
      }
    }
    Element::fail_at = 0;
    assert(Element::live == static_cast<int>(v.size()) + 1);
    v.clear();
    assert(Element::live == 1);
    auto it = v.emplace(v.cend(), 9);
    assert(v.size() == 1 && it->value == 9);
  }
}

template <std::size_t N>
void test_capacity() {
  std::inplace_vector<Element, N> v;
  Element x(42);
  auto overflow = [&](auto insert) {
    auto n            = v.size();
    Element::attempts = 0;
    Element::fail_at  = 1;
    try {
      insert();
      assert(false);
    } catch (const std::bad_alloc&) {
      assert(Element::attempts == 0);
      assert(v.size() == n && x.value == 42);
      assert(Element::live == static_cast<int>(n) + 1);
      for (std::size_t i = 0; i < n; ++i)
        assert(v[i].value == static_cast<int>(i));
    }
    Element::fail_at = 0;
  };

  for (std::size_t n = 0; n <= N; ++n) {
    for (std::size_t i = 0; i <= n; ++i) {
      auto p = v.cbegin() + i;
      overflow([&] { v.insert(p, N - n + 1, x); });
      overflow([&] { v.insert(p, std::numeric_limits<std::size_t>::max(), x); });
      if (n == N) {
        overflow([&] { v.emplace(p, 42); });
        overflow([&] { v.insert(p, x); });
        overflow([&] { v.insert(p, std::move(x)); });
        Element::attempts = 0;
        auto result       = v.insert(p, 0, x);
        assert(result == v.begin() + i && Element::attempts == 0);
      }
    }
    if (n != N)
      v.emplace_back(static_cast<int>(n));
  }
}

template <bool Copyable>
struct ConstructorTemplate {
  static inline int left;
  int value;

  explicit ConstructorTemplate(int v) : value(v) {}
  ConstructorTemplate(const ConstructorTemplate&)
    requires Copyable
  = default;
  template <class = void>
  ConstructorTemplate(ConstructorTemplate&& x) : value(std::exchange(x.value, -1)) {
    if (--left == 0)
      throw 42;
  }
  ConstructorTemplate& operator=(const ConstructorTemplate&)
    requires Copyable
  = default;
  ConstructorTemplate& operator=(ConstructorTemplate&&)      = default;
};

template <bool Persistent = false>
struct ThrowingArgument {
  static inline int left;

  static int argument() {
    if (Persistent && left == 1)
      throw 42;
    if (--left == 0)
      throw 42;
    return 0;
  }
};

struct DefaultArgument : ThrowingArgument<> {
  int value;

  explicit DefaultArgument(int v) : value(v) {}
  DefaultArgument(const DefaultArgument& x, int = argument()) noexcept : value(x.value) {}
  DefaultArgument(DefaultArgument&& x) : value(std::exchange(x.value, -1)) {}
  DefaultArgument& operator=(const DefaultArgument&) = default;
  DefaultArgument& operator=(DefaultArgument&&)      = default;
};

// The default argument can throw before the body of operator= is entered.
template <bool Persistent>
struct ByValue : ThrowingArgument<Persistent> {
  int value;

  explicit ByValue(int v) : value(v) {}
  ByValue(const ByValue& x, int = ThrowingArgument<Persistent>::argument()) noexcept : value(x.value) {}
  ByValue& operator=(ByValue x) noexcept {
    value = x.value;
    return *this;
  }
};

// [inplace.vector.modifiers] Neither exception comes from a special member.
// An implementation can avoid the throwing operation altogether.
template <class T, class Insert>
void test_no_effects(int size, int count, Insert insert) {
  int steps = 0;
  for (int fail = 0; fail <= steps; ++fail) {
    std::inplace_vector<T, 6> v;
    for (int i = 0; i < size; ++i)
      v.emplace_back(11 + i);
    T x(22);
    T::left = fail;
    try {
      auto it = insert(v, v.cbegin(), x);
      if (fail == 0)
        steps = -T::left;
      assert(it == v.begin() && static_cast<int>(v.size()) == size + count);
      for (int i = 0; i < count; ++i)
        assert(v[i].value == 22);
      for (int i = 0; i < size; ++i)
        assert(v[count + i].value == 11 + i);
    } catch (int e) {
      assert(fail != 0 && e == 42);
      assert(static_cast<int>(v.size()) == size);
      for (int i = 0; i < size; ++i)
        assert(v[i].value == 11 + i);
    }
    v.clear();
    v.emplace_back(7);
    assert(v.size() == 1 && v.front().value == 7);
  }
}

template <class T>
void test_no_effects() {
  for (int size = 1; size <= 3; ++size) {
    test_no_effects<T>(size, 1, [](auto& v, auto p, auto&) { return v.emplace(p, 22); });
    test_no_effects<T>(size, 1, [](auto& v, auto p, auto& x) { return v.insert(p, x); });
    test_no_effects<T>(size, 1, [](auto& v, auto p, auto& x) { return v.insert(p, std::move(x)); });
    for (int n = 1; n <= 3; ++n)
      test_no_effects<T>(size, n, [n](auto& v, auto p, auto& x) { return v.insert(p, n, x); });
  }
}

int main(int, char**) {
  test_no_effects<ConstructorTemplate<true>>();
  test_no_effects<ConstructorTemplate<false>>(3, 1, [](auto& v, auto p, auto&) { return v.emplace(p, 22); });
  test_no_effects<ConstructorTemplate<false>>(3, 1, [](auto& v, auto p, auto& x) { return v.insert(p, std::move(x)); });
  test_no_effects<DefaultArgument>();
  test_no_effects<ByValue<false>>();
  // Once the argument throws, using another assignment to roll back also fails.
  test_no_effects<ByValue<true>>();

  for (std::size_t pos = 0; pos <= 4; ++pos) {
    test_failures(pos, [](auto& v, auto p, auto&) { v.emplace(p, 7); });
    test_failures(pos, [](auto& v, auto p, auto&) { v.insert(p, v.back()); });
    test_failures(pos, [](auto& v, auto p, auto& x) { v.insert(p, std::move(x)); });
    for (int n = 1; n <= 4; ++n)
      test_failures(pos, [n](auto& v, auto p, auto&) { v.insert(p, n, v.back()); });
  }
  test_capacity<0>();
  test_capacity<1>();
  test_capacity<5>();
  assert(Element::live == 0);
  return 0;
}
