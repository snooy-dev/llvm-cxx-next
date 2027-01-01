//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// UNSUPPORTED: c++03, c++11, c++14, c++17, c++20, c++23
// REQUIRES: c++experimental
// REQUIRES: can-test-hardening-assertions-fast

#include <inplace_vector>

#include "check_assertion.h"

int main(int, char**) {
  std::inplace_vector<int, 1> v;
  TEST_LIBCPP_ASSERT_FAILURE(v.front(), "inplace_vector::front called on an empty vector");
  TEST_LIBCPP_ASSERT_FAILURE(v.back(), "inplace_vector::back called on an empty vector");
  TEST_LIBCPP_ASSERT_FAILURE(v[0], "inplace_vector::operator[] index out of bounds");
  TEST_LIBCPP_ASSERT_FAILURE(v.pop_back(), "inplace_vector::pop_back called on an empty vector");
  TEST_LIBCPP_ASSERT_FAILURE(v.emplace(v.cbegin() + 1, 1), "inplace_vector::emplace called with invalid position");
  TEST_LIBCPP_ASSERT_FAILURE(v.insert(v.cbegin() + 1, 0, 1), "inplace_vector::insert called with invalid position");
  v.push_back(1);
  TEST_LIBCPP_ASSERT_FAILURE(
      v.erase(v.cend()), "inplace_vector::erase(iterator) called with a non-dereferenceable iterator");
  TEST_LIBCPP_ASSERT_FAILURE(
      v.erase(v.cend(), v.cbegin()), "inplace_vector::erase(first, last) called with invalid range");
  TEST_LIBCPP_ASSERT_FAILURE(
      v.unchecked_push_back(2), "inplace_vector::unchecked_emplace_back called on a full vector");
  std::inplace_vector<int, 0> empty;
  TEST_LIBCPP_ASSERT_FAILURE(
      empty.erase(empty.cbegin()), "inplace_vector::erase(iterator) called with a non-dereferenceable iterator");
  TEST_LIBCPP_ASSERT_FAILURE(
      empty.unchecked_emplace_back(3), "inplace_vector::unchecked_emplace_back called on a full vector");
  return 0;
}
