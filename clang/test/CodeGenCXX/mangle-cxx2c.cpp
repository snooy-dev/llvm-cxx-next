// RUN: %clang_cc1 -emit-llvm %s -o - -triple=%itanium_abi_triple -std=c++2c | FileCheck %s

namespace GH112003 {

// CHECK-LABEL: define {{.*}} @_ZN8GH1120033fooILi0ETpTnDaJLi0ELi0EEEEDTsyT0_T_Ev
// CHECK-LABEL: define {{.*}} @_ZN8GH1120033fooILi1ETpTnDaJLi0ELi0EEEEDTsyT0_T_Ev
// CHECK-LABEL: define {{.*}} @_ZN8GH1120033fooILi0ETpTnDaJLl1EEEEDTsyT0_T_Ev
template <int I, auto...V>
decltype(V...[I]) foo() {return {};}

// CHECK-LABEL: define {{.*}} @_ZN8GH1120033barILi0EJilEEEDyT0_T_v
// CHECK-LABEL: define {{.*}} @_ZN8GH1120033barILi1EJilEEEDyT0_T_v
template <int I, typename...V>
V...[I] bar() {return {};}


template <int I, typename... T>
using First = T...[0];

template <int I, typename... T>
using Other = T...[0U];

// CHECK-LABEL: define {{.*}} @_ZN8GH1120033bazILi0EJiEEEvDyu9type_packIiDpT0_ELi0E(
// CHECK-LABEL: define {{.*}} @_ZN8GH1120033bazILi0EJiEEEvDyu9type_packIlDpT0_ELi0E(
template <int I, typename...V>
void baz(First<I, int, V...>){};
template <int I, typename... V>
void baz(Other<I, long, V...>) {}

// CHECK-LABEL: define {{.*}} @_ZN8GH1120035twiceILi0EJiEEEvDyu9type_packIDpT0_ELi0ES4_(
template <int I, typename... V>
void twice(First<I, V...>, Other<I, V...>) {}

void fn() {
    foo<0, 0, 0>();
    foo<1, 0, 0>();
    foo<0, 1L>();
    bar<0, int, long>();
    bar<1, int, long>();
    baz<0, int>(0);
    baz<0, int>(0L);
    twice<0, int>(0, 0);
}
}

namespace CWG3027 {
template<class... T> using Earlier = T...[1U];

template<class... T> int get(T...[1] x) { return x; }
template<class... T> int other(T...[2 - 1] x) { return x; }

// CHECK-DAG: define {{.*}} @_ZN7CWG30273getIJsiEEEiDyT_Li1E(
// CHECK-DAG: define {{.*}} @_ZN7CWG30275otherIJsiEEEiDyT_Li1E(
template int get<short, int>(int);
template int other<short, int>(int);

template <class...> struct Pack {};
template <int...> struct Seq {};
template <class... T, int... I, int... J>
void left(Seq<I...>, Seq<J...>, Pack<T...[sizeof(I) - sizeof(int)]...>) {}
template <class... T, int... I, int... J>
void right(Seq<I...>, Seq<J...>, Pack<T...[sizeof(J) - sizeof(int)]...>) {}

// CHECK-DAG: define {{.*}} @_ZN7CWG30274left{{.*}}DpDyT_miszT0_
// CHECK-DAG: define {{.*}} @_ZN7CWG30275right{{.*}}DpDyT_miszT1_
void use() {
  left<int>(Seq<0>{}, Seq<0, 1>{}, Pack<int>{});
  right<int>(Seq<0>{}, Seq<0, 1>{}, Pack<int, int>{});
}
} // namespace CWG3027
