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
static_assert(std::is_move_constructible_v<V>);
static_assert(!std::is_trivially_move_constructible_v<V>);
static_assert(std::is_move_assignable_v<V>);
static_assert(!std::is_trivially_move_assignable_v<V>);
static_assert(!std::is_nothrow_move_constructible_v<V>);
static_assert(!std::is_nothrow_move_assignable_v<V>);

using A = std::inplace_vector<NontrivialMoveAssignment, 1>;
static_assert(std::is_trivially_move_constructible_v<A>);
static_assert(std::is_nothrow_move_constructible_v<A>);
static_assert(std::is_trivially_copy_assignable_v<A>);
static_assert(std::is_move_assignable_v<A>);
static_assert(!std::is_trivially_move_assignable_v<A>);
static_assert(!std::is_nothrow_move_assignable_v<A>);

using Empty = std::inplace_vector<NontrivialMove, 0>;
static_assert(std::is_trivially_move_constructible_v<Empty>);
static_assert(std::is_trivially_move_assignable_v<Empty>);
static_assert(std::is_nothrow_move_constructible_v<Empty>);
static_assert(std::is_nothrow_move_assignable_v<Empty>);

struct ThrowingMoveConstruction {
  ThrowingMoveConstruction(ThrowingMoveConstruction&&) noexcept(false) {}
  ThrowingMoveConstruction& operator=(ThrowingMoveConstruction&&) = default;
};
static_assert(!std::is_nothrow_move_assignable_v<std::inplace_vector<ThrowingMoveConstruction, 1>>);

struct TrivialMoveConstruction {
  TrivialMoveConstruction(TrivialMoveConstruction&&) noexcept(false) = default;
};
using TrivialCtor = std::inplace_vector<TrivialMoveConstruction, 1>;
static_assert(std::is_trivially_move_constructible_v<TrivialCtor>);
static_assert(std::is_nothrow_move_constructible_v<TrivialCtor> ==
              std::is_nothrow_move_constructible_v<TrivialMoveConstruction>);

struct TrivialMove {
  TrivialMove(TrivialMove&&)                            = default;
  TrivialMove& operator=(TrivialMove&&) noexcept(false) = default;
};
using Trivial = std::inplace_vector<TrivialMove, 1>;
static_assert(std::is_trivially_move_assignable_v<Trivial>);
static_assert(std::is_nothrow_move_assignable_v<Trivial> == std::is_nothrow_move_assignable_v<TrivialMove>);

struct NontrivialCopy {
  NontrivialCopy(const NontrivialCopy&) {}
  NontrivialCopy(NontrivialCopy&&)                 = default;
  NontrivialCopy& operator=(const NontrivialCopy&) = default;
  NontrivialCopy& operator=(NontrivialCopy&&)      = default;
};
using C = std::inplace_vector<NontrivialCopy, 1>;
static_assert(std::is_copy_constructible_v<C>);
static_assert(!std::is_trivially_copy_constructible_v<C>);
static_assert(std::is_trivially_move_constructible_v<C>);
static_assert(std::is_copy_assignable_v<C>);
static_assert(!std::is_trivially_copy_assignable_v<C>);
static_assert(std::is_trivially_move_assignable_v<C>);
static_assert(std::is_nothrow_move_assignable_v<C>);

struct DeletedMove {
  DeletedMove(const DeletedMove&)            = default;
  DeletedMove(DeletedMove&&)                 = delete;
  DeletedMove& operator=(const DeletedMove&) = default;
  DeletedMove& operator=(DeletedMove&&)      = delete;
};
using D = std::inplace_vector<DeletedMove, 1>;
static_assert(std::is_trivially_copy_constructible_v<D>);
static_assert(!std::is_move_constructible_v<D>);
static_assert(std::is_trivially_copy_assignable_v<D>);
static_assert(!std::is_move_assignable_v<D>);

struct NotConstructible {
  NotConstructible(const NotConstructible&)            = delete;
  NotConstructible& operator=(const NotConstructible&) = default;
};
struct NotAssignable {
  NotAssignable(const NotAssignable&)            = default;
  NotAssignable& operator=(const NotAssignable&) = delete;
};
static_assert(!std::is_copy_constructible_v<std::inplace_vector<NotConstructible, 1>>);
static_assert(!std::is_move_constructible_v<std::inplace_vector<NotConstructible, 1>>);
static_assert(std::is_trivially_copy_constructible_v<std::inplace_vector<NotConstructible, 0>>);
static_assert(std::is_trivially_move_constructible_v<std::inplace_vector<NotConstructible, 0>>);
static_assert(std::is_nothrow_move_constructible_v<std::inplace_vector<NotConstructible, 0>>);
static_assert(!std::is_copy_assignable_v<std::inplace_vector<NotConstructible, 1>>);
static_assert(!std::is_move_assignable_v<std::inplace_vector<NotConstructible, 1>>);
static_assert(!std::is_copy_assignable_v<std::inplace_vector<NotAssignable, 1>>);
static_assert(!std::is_move_assignable_v<std::inplace_vector<NotAssignable, 1>>);
static_assert(std::is_trivially_copy_assignable_v<std::inplace_vector<NotAssignable, 0>>);
static_assert(std::is_trivially_move_assignable_v<std::inplace_vector<NotAssignable, 0>>);
static_assert(std::is_nothrow_move_assignable_v<std::inplace_vector<NotAssignable, 0>>);
