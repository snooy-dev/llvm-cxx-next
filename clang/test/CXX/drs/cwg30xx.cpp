// RUN: %clang_cc1 -std=c++98 -fexceptions -fcxx-exceptions -pedantic-errors -verify-directives -verify=expected %s
// RUN: %clang_cc1 -std=c++11 -fexceptions -fcxx-exceptions -pedantic-errors -verify-directives -verify=expected %s
// RUN: %clang_cc1 -std=c++14 -fexceptions -fcxx-exceptions -pedantic-errors -verify-directives -verify=expected %s
// RUN: %clang_cc1 -std=c++17 -fexceptions -fcxx-exceptions -pedantic-errors -verify-directives -verify=expected %s
// RUN: %clang_cc1 -std=c++20 -fexceptions -fcxx-exceptions -pedantic-errors -verify-directives -verify=expected %s
// RUN: %clang_cc1 -std=c++23 -fexceptions -fcxx-exceptions -pedantic-errors -verify-directives -verify=expected %s
// RUN: %clang_cc1 -std=c++2c -fexceptions -fcxx-exceptions -pedantic-errors -verify-directives -verify=expected %s


namespace cwg3005 { // cwg3005: 21

void f(
    int _, // #cwg3005-first-param
    int _)
    // expected-error@-1 {{redefinition of parameter '_'}}
    //   expected-note@#cwg3005-first-param {{previous declaration is here}}
{
    static int _;
    // expected-error@-1 {{redefinition of '_'}}
    //   expected-note@#cwg3005-first-param {{previous definition is here}}
}

} // namespace cwg3005

namespace cwg3027 { // cwg3027: 24
#if __cplusplus >= 202400L

template<class... T> struct A {
  static constexpr T...[0] f(T...[0]);
};

template<class... U>
constexpr U...[1 - 1] A<U...>::f(U...[0U] x) { return x; }

static_assert(A<int, double>::f(42) == 42);

template<class...> struct Pack {};
template<class T, class U> int select(T, T, U);
template<class... T> char select(T...[0], T...[1 - 1], Pack<T...>);
static_assert(__is_same(decltype(select(1, 2, Pack<int>{})), char));

template<int I, class... T> struct B {
  T...[sizeof(I)] size();
  T...[I + 1] next();
  T...[0] first(); // #cwg3027-first
};

template<int J, class... U>
U...[sizeof(int)] B<J, U...>::size() { return {}; }

template<int J, class... U>
U...[J + 1] B<J, U...>::next() { return {}; }

template<int I, class... T>
T...[1] B<I, T...>::first() { return {}; }
// expected-error@-1 {{return type of out-of-line definition of 'cwg3027::B::first' differs from that in the declaration}}
//   expected-note@#cwg3027-first {{previous declaration is here}}

template<int I, class... T, class... U> void distinct(T...[0]) {}
template<int I, class... T, class... U> void distinct(U...[0]) {}
template<int I, class... T, class... U> void distinct(T...[I]) {}
template<int I, class... T, class... U> void distinct(T...[I + 1]) {}

template<int I, class... T> using At = T...[sizeof(I) - sizeof(int)];
template<int I> using Function = At<I, int()>;
static_assert(__is_same(Function<0>, int()));

#if __SIZEOF_SIZE_T__ > 4
template<class... T> void wide(T...[0]) {}
template<class... T> void wide(T...[4294967296ULL]) {}
#endif

#endif
} // namespace cwg3027

namespace cwg3035 { // cwg3035: no
#if __cplusplus >= 201103L
static union {
  int x = [] { return 42; }();
  // FIXME-error@-1 {{lambda expressions are not allowed in anonymous unions}}
};
#endif
} // namespace cwg3035

// cwg3058: na

// cwg3088 is in cwg3088.cpp
