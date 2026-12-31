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

struct Aggregate {
  int value;
};

struct Element {
  constexpr explicit Element(int) {}
  constexpr ~Element() {}
};

// Non-scalar storage must be activated at runtime until P3726R2 is supported.
// expected-error@+1 {{variable does not have a constant initializer}}
constinit std::inplace_vector<Aggregate, 2> aggregate;
// expected-error@+1 {{variable does not have a constant initializer}}
constinit std::inplace_vector<Element, 2> element{};

constinit std::inplace_vector<int, 2> scalar;
constinit std::inplace_vector<Element, 0> empty;

// expected-error@*:* 3 {{experimental inplace_vector requires a cv-unqualified element type for nonzero capacity}}
std::inplace_vector<const int, 1> const_int;
std::inplace_vector<const Element, 1> const_element;
std::inplace_vector<volatile int, 1> volatile_int;
std::inplace_vector<const Element, 0> empty_const;
