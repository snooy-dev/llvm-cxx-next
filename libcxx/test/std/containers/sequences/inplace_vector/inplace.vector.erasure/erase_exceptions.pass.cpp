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
#include <utility>

enum class Operation { None, Equal, Predicate, Assign };

struct Element {
  static inline int live;
  static inline int destroyed;
  static inline int calls;
  static inline int assignments;
  static inline Operation failure;
  static inline int fail_at;
  int value;

  explicit Element(int v) : value(v) { ++live; }
  Element(const Element&) = delete;
  Element(Element&&)      = delete;
  ~Element() {
    --live;
    ++destroyed;
  }

  Element& operator=(Element&& other) {
    assert(this != &other);
    value = std::exchange(other.value, -1);
    ++assignments;
    if (failure == Operation::Assign && assignments == fail_at)
      throw Operation::Assign;
    return *this;
  }

  friend bool operator==(const Element& e, int key) {
    ++calls;
    if (failure == Operation::Equal && calls == fail_at)
      throw Operation::Equal;
    return e.value == key;
  }
};

void test(bool use_predicate, int key, Operation failure, int fail_at) {
  std::inplace_vector<Element, 6> v;
  const int values[] = {1, 1, 2, 1, 3, 4};
  for (int x : values)
    v.emplace_back(x);
  Element::destroyed = Element::calls = Element::assignments = 0;
  Element::failure                                           = failure;
  Element::fail_at                                           = fail_at;
  auto pred                                                  = [key](const Element& e) {
    ++Element::calls;
    if (Element::failure == Operation::Predicate && Element::calls == Element::fail_at)
      throw Operation::Predicate;
    return e.value == key;
  };

  try {
    auto removed = use_predicate ? std::erase_if(v, pred) : std::erase(v, key);
    assert(failure == Operation::None);
    assert(Element::calls == 6);
    assert(Element::destroyed == static_cast<int>(removed));
    if (key == 1) {
      assert(removed == 3 && v.size() == 3);
      assert(v[0].value == 2 && v[1].value == 3 && v[2].value == 4);
    } else {
      assert(removed == 0 && v.size() == 6 && Element::assignments == 0);
      for (int i = 0; i < 6; ++i)
        assert(v[i].value == values[i]);
    }
  } catch (Operation op) {
    assert(op == failure);
    assert((op == Operation::Assign ? Element::assignments : Element::calls) == fail_at);
  }

  assert(Element::live == static_cast<int>(v.size()));
  v.clear();
  assert(Element::live == 0 && Element::destroyed == 6);
  Element::failure = Operation::None;
  v.emplace_back(7);
  assert(std::erase(v, 7) == 1 && v.empty());
}

int main(int, char**) {
  for (bool pred : {false, true}) {
    test(pred, 0, Operation::None, 0);
    test(pred, 1, Operation::None, 0);
    for (int i = 1; i <= 6; ++i)
      test(pred, 1, pred ? Operation::Predicate : Operation::Equal, i);
    for (int i = 1; i <= 3; ++i)
      test(pred, 1, Operation::Assign, i);
    assert(Element::live == 0);
  }
  return 0;
}
