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
#include <utility>

struct Aggregate {
  int value;
};

struct alignas(64) Element {
  static inline int alive = 0;
  int value;

  explicit Element(int n) : value(n) { ++alive; }
  Element(const Element&) = delete;
  ~Element() { --alive; }
};

std::inplace_vector<Aggregate, 2> aggregates;
std::inplace_vector<Element, 2> elements{};
constinit std::inplace_vector<int, 2> scalars;
constinit std::inplace_vector<Element, 0> empty;

int main(int, char**) {
  assert(aggregates.empty() && elements.empty() && scalars.empty() && empty.empty());
  assert(Element::alive == 0);
  assert(!empty.try_emplace_back(1));
  scalars.push_back(42);
  assert(scalars.front() == 42);

  aggregates.emplace_back(1);
  aggregates.push_back({2});
  auto copy = aggregates;
  aggregates.clear();
  assert(copy[0].value == 1 && copy[1].value == 2);
  aggregates = std::move(copy);
  assert(aggregates.size() == 2 && aggregates.back().value == 2);

  elements.emplace_back(3);
  elements.emplace_back(4);
  assert(Element::alive == 2 && elements.data() + 1 == &elements.back());
  elements.pop_back();
  assert(Element::alive == 1 && elements.front().value == 3);
  elements.emplace_back(5);
  assert(Element::alive == 2 && elements.back().value == 5);
  elements.clear();
  assert(Element::alive == 0);
  return 0;
}
