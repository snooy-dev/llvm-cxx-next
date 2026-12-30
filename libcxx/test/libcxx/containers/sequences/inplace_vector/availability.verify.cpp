//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// REQUIRES: !c++experimental || c++03 || c++11 || c++14 || c++17 || c++20 || c++23

#include <inplace_vector>
#include <cstddef>

std::inplace_vector<int, 1> v; // expected-error {{no template named 'inplace_vector' in namespace 'std'}}
