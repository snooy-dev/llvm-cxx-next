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

#include <cassert>
#include <inplace_vector>
#include <utility>

struct Element {
  static inline int live = 0;
  static inline int attempts;
  static inline int fail_at;
  int value;

  explicit Element(int v) : value(v) { ++live; }
  Element(const Element&) = delete;
  Element(Element&&)      = delete;
  Element& operator=(Element&& other) {
    assert(this != &other);
    value = std::exchange(other.value, -1);
    if (attempts++ == fail_at)
      throw fail_at;
    return *this;
  }
  ~Element() { --live; }
};

void test(int first, int last, int fail_at, bool single) {
  std::inplace_vector<Element, 5> v;
  for (int i = 0; i < 5; ++i)
    v.emplace_back(i);
  Element::attempts = 0;
  Element::fail_at  = fail_at;
  try {
    if (single)
      v.erase(v.cbegin() + first);
    else
      v.erase(v.cbegin() + first, v.cbegin() + last);
    assert(false);
  } catch (int e) {
    assert(e == fail_at);
  }
  assert(Element::attempts == fail_at + 1);
  assert(Element::live == static_cast<int>(v.size()));
  v.clear();
  assert(Element::live == 0);
  Element::fail_at = -1;
  v.emplace_back(6);
  v.emplace_back(7);
  auto it = v.erase(v.cbegin());
  assert(it == v.begin() && it->value == 7 && Element::live == 1);
}

int main(int, char**) {
  for (int first = 0; first < 5; ++first)
    for (int last = first + 1; last <= 5; ++last)
      for (int fail_at = 0; fail_at < 5 - last; ++fail_at) {
        test(first, last, fail_at, false);
        assert(Element::live == 0);
        if (last == first + 1) {
          test(first, last, fail_at, true);
          assert(Element::live == 0);
        }
      }
  return 0;
}
