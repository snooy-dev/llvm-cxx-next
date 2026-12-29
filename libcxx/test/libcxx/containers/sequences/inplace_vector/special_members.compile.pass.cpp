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
#include <type_traits>

struct NontrivialMove {
  NontrivialMove(const NontrivialMove&) = default;
  NontrivialMove(NontrivialMove&&) noexcept(false) {}
  NontrivialMove& operator=(const NontrivialMove&) = default;
  NontrivialMove& operator=(NontrivialMove&&) noexcept(false) { return *this; }
};

struct NontrivialMoveAssignment {
  NontrivialMoveAssignment(const NontrivialMoveAssignment&)            = default;
  NontrivialMoveAssignment(NontrivialMoveAssignment&&)                 = default;
  NontrivialMoveAssignment& operator=(const NontrivialMoveAssignment&) = default;
  NontrivialMoveAssignment& operator=(NontrivialMoveAssignment&&) { return *this; }
};

using V = std::inplace_vector<NontrivialMove, 1>;
static_assert(std::is_trivially_copy_constructible_v<V>);
static_assert(std::is_trivially_copy_assignable_v<V>);
static_assert(!std::is_move_constructible_v<V>);
static_assert(!std::is_move_assignable_v<V>);
static_assert(!std::is_nothrow_move_constructible_v<V>);
static_assert(!std::is_nothrow_move_assignable_v<V>);

using A = std::inplace_vector<NontrivialMoveAssignment, 1>;
static_assert(std::is_trivially_move_constructible_v<A>);
static_assert(std::is_trivially_copy_assignable_v<A>);
static_assert(!std::is_move_assignable_v<A>);

using Empty = std::inplace_vector<NontrivialMove, 0>;
static_assert(std::is_trivially_move_constructible_v<Empty>);
static_assert(std::is_trivially_move_assignable_v<Empty>);
static_assert(std::is_nothrow_move_constructible_v<Empty>);
static_assert(std::is_nothrow_move_assignable_v<Empty>);
