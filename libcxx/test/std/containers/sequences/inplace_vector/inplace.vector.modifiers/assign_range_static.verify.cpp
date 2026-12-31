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

#include <array>
#include <concepts>
#include <span>
#include <type_traits>

struct AdlSize {
  int* begin();
  int* end();
  friend constexpr int size(AdlSize&) { return 3; }
};

// LWG 4396 applies even when assign_range is called at runtime.
// expected-error@inplace_vector:* 4 {{inplace_vector::assign_range: range size exceeds capacity}}
void test_size(int (&a)[3], std::array<int, 3>& arr, std::span<int, 3> s, AdlSize& rg) {
  std::inplace_vector<int, 2> v;
  v.assign_range(a);
  v.assign_range(arr);
  v.assign_range(rg);
  std::inplace_vector<int, 0> zero;
  zero.assign_range(s);
}

struct Source {};
struct Element {
  Element(Source&);
  Element& operator=(Source&);
};

static_assert(std::convertible_to<Source&, Element>);
static_assert(std::is_assignable_v<Element&, Source&>);
static_assert(!std::common_reference_with<const Element&, const Source&>);
static_assert(!std::assignable_from<Element&, Source&>);

// expected-error@inplace_vector:* 2 {{inplace_vector::assign_range: element is not assignable from range reference}}
void test_assignable(Source (&a)[1], std::span<Source> s) {
  std::inplace_vector<Element, 2> v;
  v.assign_range(a);
  std::inplace_vector<Element, 0> zero;
  zero.assign_range(s);
}
