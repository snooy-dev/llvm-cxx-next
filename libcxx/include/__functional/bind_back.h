// -*- C++ -*-
//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#ifndef _LIBCPP___FUNCTIONAL_BIND_BACK_H
#define _LIBCPP___FUNCTIONAL_BIND_BACK_H

#include <__config>
#include <__functional/invoke.h>
#include <__functional/perfect_forward.h>
#include <__type_traits/decay.h>
#include <__utility/forward.h>
#include <__utility/integer_sequence.h>
#include <tuple>

#if _LIBCPP_STD_VER >= 26
#  include <__functional/bind_front.h>
#  include <__type_traits/is_constructible.h>
#  include <__type_traits/is_member_pointer.h>
#  include <__type_traits/is_pointer.h>
#endif

#if !defined(_LIBCPP_HAS_NO_PRAGMA_SYSTEM_HEADER)
#  pragma GCC system_header
#endif

_LIBCPP_BEGIN_NAMESPACE_STD

#if _LIBCPP_STD_VER >= 20

template <size_t _NBound, class = make_index_sequence<_NBound>>
struct __bind_back_op;

template <size_t _NBound, size_t... _Ip>
struct __bind_back_op<_NBound, index_sequence<_Ip...>> {
  template <class _BoundArgs, class... _Args>
  static constexpr auto operator()(_BoundArgs&& __bound_args, _Args&&... __args) noexcept(noexcept(std::invoke(
      std::get<0>(std::forward<_BoundArgs>(__bound_args)),
      std::forward<_Args>(__args)...,
      std::get<_Ip + 1>(std::forward<_BoundArgs>(__bound_args))...)))
      -> decltype(std::invoke(std::get<0>(std::forward<_BoundArgs>(__bound_args)),
                              std::forward<_Args>(__args)...,
                              std::get<_Ip + 1>(std::forward<_BoundArgs>(__bound_args))...)) {
    return std::invoke(std::get<0>(std::forward<_BoundArgs>(__bound_args)),
                       std::forward<_Args>(__args)...,
                       std::get<_Ip + 1>(std::forward<_BoundArgs>(__bound_args))...);
  }
};

template <class _Fn, class... _Args>
struct __bind_back_t : __perfect_forward<__bind_back_op<sizeof...(_Args)>, tuple<_Fn, _Args...>> {
  using __perfect_forward<__bind_back_op<sizeof...(_Args)>, tuple<_Fn, _Args...>>::__perfect_forward;
};

template <class _Fn, class... _Args>
  requires is_constructible_v<decay_t<_Fn>, _Fn> && is_move_constructible_v<decay_t<_Fn>> &&
           (is_constructible_v<decay_t<_Args>, _Args> && ...) && (is_move_constructible_v<decay_t<_Args>> && ...)
constexpr auto __bind_back(_Fn&& __f, _Args&&... __args) noexcept(
    noexcept(__bind_back_t<decay_t<_Fn>, decay_t<_Args>...>(std::forward<_Fn>(__f), std::forward<_Args>(__args)...)))
    -> decltype(__bind_back_t<decay_t<_Fn>, decay_t<_Args>...>(
        std::forward<_Fn>(__f), std::forward<_Args>(__args)...)) {
  return __bind_back_t<decay_t<_Fn>, decay_t<_Args>...>(std::forward<_Fn>(__f), std::forward<_Args>(__args)...);
}

#  if _LIBCPP_STD_VER >= 23
template <class _Fn, class... _Args>
[[nodiscard]] constexpr auto bind_back(_Fn&& __f, _Args&&... __args) {
  static_assert(is_constructible_v<decay_t<_Fn>, _Fn>, "bind_back requires decay_t<F> to be constructible from F");
  static_assert(is_move_constructible_v<decay_t<_Fn>>, "bind_back requires decay_t<F> to be move constructible");
  static_assert((is_constructible_v<decay_t<_Args>, _Args> && ...),
                "bind_back requires all decay_t<Args> to be constructible from respective Args");
  static_assert((is_move_constructible_v<decay_t<_Args>> && ...),
                "bind_back requires all decay_t<Args> to be move constructible");
  return __bind_back_t<decay_t<_Fn>, decay_t<_Args>...>(std::forward<_Fn>(__f), std::forward<_Args>(__args)...);
}
#  endif // _LIBCPP_STD_VER >= 23

#endif // _LIBCPP_STD_VER >= 20

#if _LIBCPP_STD_VER >= 26

template <auto _Fn, class _Indices, class... _BoundArgs>
struct __nttp_bind_back_t;

template <auto _Fn, size_t... _Indices, class... _BoundArgs>
struct __nttp_bind_back_t<_Fn, index_sequence<_Indices...>, _BoundArgs...> {
  tuple<_BoundArgs...> __bound_args_;

  template <class _Self, class... _Args>
  constexpr auto operator()(this _Self&& __self, _Args&&... __args) noexcept(noexcept(std::invoke(
      _Fn, std::forward<_Args>(__args)..., std::get<_Indices>(std::forward<_Self>(__self).__bound_args_)...)))
      -> decltype(std::invoke(
          _Fn, std::forward<_Args>(__args)..., std::get<_Indices>(std::forward<_Self>(__self).__bound_args_)...)) {
    return std::invoke(
        _Fn, std::forward<_Args>(__args)..., std::get<_Indices>(std::forward<_Self>(__self).__bound_args_)...);
  }
};

template <auto _Fn, class... _Args>
[[nodiscard]] constexpr auto bind_back(_Args&&... __args) {
  static_assert((is_constructible_v<decay_t<_Args>, _Args> && ...),
                "bind_back requires all decay_t<Args> to be constructible from respective Args");
  static_assert((is_move_constructible_v<decay_t<_Args>> && ...),
                "bind_back requires all decay_t<Args> to be move constructible");
  if constexpr (using _Ty = decltype(_Fn); is_pointer_v<_Ty> || is_member_pointer_v<_Ty>)
    static_assert(_Fn != nullptr, "bind_back: f cannot be equal to nullptr");

  if constexpr (sizeof...(_Args) == 0)
    return __nttp_bind_without_bound_args_t<_Fn>{};
  else
    return __nttp_bind_back_t<_Fn, index_sequence_for<_Args...>, decay_t<_Args>...>{
        .__bound_args_{std::forward<_Args>(__args)...}};
}

#endif // _LIBCPP_STD_VER >= 26

_LIBCPP_END_NAMESPACE_STD

#endif // _LIBCPP___FUNCTIONAL_BIND_BACK_H
