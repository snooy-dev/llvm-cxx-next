// RUN: %clang_cc1 -std=c++26 -triple x86_64-unknown-linux-gnu -emit-llvm -o - %s | FileCheck %s
// RUN: %clang_cc1 -std=c++26 -triple x86_64-unknown-linux-gnu -fexperimental-new-constant-interpreter -emit-llvm -o - %s | FileCheck %s

struct Guard {
  ~Guard();
};
struct Range {
  int data[1] = {7};
  constexpr auto begin() const { return data; }
  constexpr auto end() const { return data + 1; }
};
constexpr Range make(const Guard &) { return {}; }
void consume(int);

// A by-value range does not extend the lifetime of the argument temporary.
// CHECK-LABEL: define {{.*}} @_Z6directv(
// CHECK: call {{.*}} @_Z4makeRK5Guard(
// CHECK: call void @_ZN5GuardD1Ev(
// CHECK: call {{.*}} @_ZNK5Range5beginEv(
// CHECK: call void @_Z7consumei(
// CHECK-NOT: @_ZN5GuardD1Ev
// CHECK: ret void
void direct() {
  template for (auto x : make(Guard{}))
    consume(x);
}

struct Temp {
  constexpr ~Temp() {
    if !consteval {
      consume(0);
    }
  }
};
constexpr Range values;
constexpr Range val(const Temp &) { return values; }
constexpr const Range &ref(const Temp &) { return values; }

// Check both a known range and a dependent initializer during substitution.
// CHECK-LABEL: define {{.*}} @_Z11instantiateI4TempEvv(
// CHECK: call {{.*}} @_Z3valRK4Temp(
// CHECK: call void @_ZN4TempD1Ev(
// CHECK: call {{.*}} @_ZNK5Range5beginEv(
// CHECK: call void @_Z7consumei(
// CHECK: call {{.*}} @_Z3valRK4Temp(
// CHECK: call void @_ZN4TempD1Ev(
// CHECK: call {{.*}} @_ZNK5Range5beginEv(
// CHECK: call void @_Z7consumei(
// CHECK: call {{.*}} @_Z3refRK4Temp(
// CHECK-NOT: @_ZN4TempD1Ev
// CHECK: call {{.*}} @_ZNK5Range5beginEv(
// CHECK: call void @_Z7consumei(
// CHECK: call void @_ZN4TempD1Ev(
// CHECK: ret void
template <class T> void instantiate() {
  template for (auto x : val(Temp{}))
    consume(x);
  template for (auto x : val(T{}))
    consume(x);
  template for (auto x : ref(T{}))
    consume(x);
}
template void instantiate<Temp>();
