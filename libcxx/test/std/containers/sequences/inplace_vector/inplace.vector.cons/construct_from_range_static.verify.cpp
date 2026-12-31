//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// UNSUPPORTED: c++03, c++11, c++14, c++17, c++20, c++23
// REQUIRES: c++experimental

// LWG 4396 applies even when the constructor is called at runtime.

#include <inplace_vector>

#include <array>
#include <span>

struct AdlSize {
  int* begin();
  int* end();
  friend constexpr int size(AdlSize&) { return 3; }
};

// expected-error@inplace_vector:* 4 {{inplace_vector: range size exceeds capacity}}
void test(int (&a)[3], std::array<int, 3>& arr, std::span<int, 3> s, AdlSize& rg) {
  std::inplace_vector<int, 2> raw(std::from_range, a);
  std::inplace_vector<int, 2> array(std::from_range, arr);
  std::inplace_vector<int, 0> span(std::from_range, s);
  std::inplace_vector<int, 2> adl(std::from_range, rg);
}
