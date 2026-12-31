//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// UNSUPPORTED: c++03, c++11, c++14, c++17, c++20, c++23
// UNSUPPORTED: libcpp-has-no-incomplete-pstl

// <memory>
// P3787R2: List-initialization for uninitialized_fill and uninitialized_fill_n.

#include <cassert>
#include <execution>
#include <memory>

struct Value {
  int first;
  int second;
  bool operator==(const Value&) const = default;
};

int main(int, char**) {
  std::allocator<Value> alloc;
  Value* out = alloc.allocate(2);
  std::uninitialized_fill(std::execution::seq, out, out + 2, {1, 2});
  assert((out[0] == Value{1, 2} && out[1] == Value{1, 2}));
  std::destroy_n(out, 2);

  assert(std::uninitialized_fill_n(std::execution::seq, out, 2, {3, 4}) == out + 2);
  assert((out[0] == Value{3, 4} && out[1] == Value{3, 4}));
  std::destroy_n(out, 2);
  alloc.deallocate(out, 2);
  return 0;
}
