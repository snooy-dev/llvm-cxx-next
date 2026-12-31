//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// REQUIRES: std-at-least-c++26

// <functional>

// template<auto f, class... Args>
//   constexpr unspecified bind_back(Args&&...);

#include <functional>

struct X {};

void test() {
  auto _ = std::bind_back<static_cast<void (*)()>(nullptr)>();
  // expected-error@*:* {{static assertion failed due to requirement 'nullptr != nullptr': bind_back: f cannot be equal to nullptr}}

  auto _ = std::bind_back<static_cast<int X::*>(nullptr)>(X{});
  // expected-error@*:* {{static assertion failed due to requirement 'nullptr != nullptr': bind_back: f cannot be equal to nullptr}}

  auto _ = std::bind_back<static_cast<void (X::*)()>(nullptr)>();
  // expected-error@*:* {{static assertion failed due to requirement 'nullptr != nullptr': bind_back: f cannot be equal to nullptr}}

  struct NoCopy {
    NoCopy()         = default;
    NoCopy(NoCopy&&) = default;
  };
  NoCopy x;
  auto _ = std::bind_back<[](NoCopy) {}>(x);
  // expected-error-re@*:* {{static assertion failed{{.*}}bind_back requires all decay_t<Args> to be constructible from respective Args}}
  // expected-error@*:* {{call to implicitly-deleted copy constructor of 'NoCopy'}}
  // expected-error@*:* {{no matching constructor for initialization}}

  struct NoMove {
    NoMove()              = default;
    NoMove(const NoMove&) = default;
    NoMove(NoMove&&)      = delete;
  };
  NoMove y;
  auto _ = std::bind_back<[](NoMove) {}>(y);
  // expected-error-re@*:* {{static assertion failed{{.*}}bind_back requires all decay_t<Args> to be move constructible}}
}
