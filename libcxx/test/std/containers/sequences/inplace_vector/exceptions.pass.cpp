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
#include <new>
#include <stdexcept>
#include <utility>

struct Failure {};

struct Element {
  int value;
  explicit Element(int n) : value(n) {
    if (n < 0)
      throw Failure{};
  }
  Element(const Element&) { throw Failure{}; }
  Element(Element&&) { throw Failure{}; }
};

template <class Exception, class F>
void expect_throw(F f) {
  try {
    f();
    assert(false);
  } catch (const Exception&) {
  }
}

template <std::size_t N>
void check_full(std::inplace_vector<Element, N>& v) {
  Element e(1);
  expect_throw<std::bad_alloc>([&] { v.reserve(N + 1); });
  expect_throw<std::bad_alloc>([&] { v.push_back(e); });
  expect_throw<std::bad_alloc>([&] { v.push_back(std::move(e)); });
  expect_throw<std::bad_alloc>([&] { v.emplace_back(-1); });
  assert(!v.try_emplace_back(-1));
  assert(!v.try_push_back(e));
  assert(!v.try_push_back(std::move(e)));
  expect_throw<std::out_of_range>([&] { (void)v.at(N); });
  expect_throw<std::out_of_range>([&] { (void)std::as_const(v).at(N); });
  assert(v.size() == N);
}

int main(int, char**) {
  std::inplace_vector<Element, 0> empty;
  check_full(empty);

  std::inplace_vector<Element, 2> v;
  Element& first = v.emplace_back(42);
  expect_throw<std::out_of_range>([&] { (void)v.at(1); });
  expect_throw<Failure>([&] { v.emplace_back(-1); });
  expect_throw<Failure>([&] { v.push_back(first); });
  expect_throw<Failure>([&] { (void)v.try_push_back(Element(7)); });
  expect_throw<Failure>([&] { (void)v.try_emplace_back(-1); });
  expect_throw<Failure>([&] { v.unchecked_emplace_back(-1); });
  assert(v.size() == 1 && &v.front() == &first && v.front().value == 42);
  v.emplace_back(8);
  check_full(v);
  assert(v[0].value == 42 && v[1].value == 8);
  return 0;
}
