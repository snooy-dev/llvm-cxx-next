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
#include <type_traits>
#include <utility>

int main(int, char**) {
  using V = std::inplace_vector<int, 2>;
  static_assert(std::is_trivially_copy_constructible_v<V>);
  static_assert(std::is_trivially_move_constructible_v<V>);
  static_assert(std::is_trivially_copy_assignable_v<V>);
  static_assert(std::is_trivially_move_assignable_v<V>);
  static_assert(std::is_trivially_destructible_v<V>);
  static_assert(std::is_nothrow_default_constructible_v<V>);

  V v;
  v.push_back(1);
  V copy  = v;
  copy[0] = 2;
  assert(v[0] == 1 && copy.size() == 1 && copy[0] == 2);
  V moved = std::move(copy);
  assert(moved.size() == 1 && moved[0] == 2);
  moved.push_back(3);
  v = moved;
  assert(v.size() == 2 && v[0] == 2 && v[1] == 3);
  moved.pop_back();
  v = std::move(moved);
  assert(v.size() == 1 && v[0] == 2);
  return 0;
}
