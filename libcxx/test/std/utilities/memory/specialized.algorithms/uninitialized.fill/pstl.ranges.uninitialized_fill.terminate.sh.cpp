//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// REQUIRES: std-at-least-c++26
// UNSUPPORTED: libcpp-has-no-incomplete-pstl
// UNSUPPORTED: no-exceptions

// <memory>
// [execpol.seq] An exception from element construction must invoke terminate.

// RUN: %{build}
// RUN: %{exec} %t.exe iterator
// RUN: %{exec} %t.exe range
// RUN: %{exec} %t.exe count

#include <cstdlib>
#include <exception>
#include <execution>
#include <memory>
#include <span>

struct Throws {
  static inline int attempts;
  explicit Throws(int) {
    if (++attempts == 2)
      throw 42;
  }
};

int main(int, char** argv) {
  std::allocator<Throws> alloc;
  Throws* p = alloc.allocate(2);
  std::set_terminate([] { std::_Exit(Throws::attempts == 2 ? 0 : 1); });
  try {
    switch (argv[1][0]) {
    case 'i':
      std::ranges::uninitialized_fill(std::execution::seq, p, p + 2, 42);
      break;
    case 'r':
      std::ranges::uninitialized_fill(std::execution::seq, std::span(p, 2), 42);
      break;
    case 'c':
      std::ranges::uninitialized_fill_n(std::execution::seq, p, 2, 42);
      break;
    }
  } catch (...) {
    return 1;
  }
  return 1;
}
