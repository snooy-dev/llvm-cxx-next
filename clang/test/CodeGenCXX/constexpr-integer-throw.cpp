// RUN: %clang_cc1 -triple x86_64-unknown-linux-gnu -std=c++26 -fcxx-exceptions -fexceptions -emit-llvm -o - %s | FileCheck %s
// RUN: %clang_cc1 -triple x86_64-unknown-linux-gnu -std=c++26 -fcxx-exceptions -fexceptions -fexperimental-new-constant-interpreter -emit-llvm -o - %s | FileCheck %s

struct Guard {
  int &state;
  constexpr ~Guard() { ++state; }
};

constexpr int f(int x) {
  int state = 0;
  try {
    Guard g{state};
    if (x)
      throw x;
  } catch (int i) {
    return i + state;
  }
  return state;
}

static_assert(f(42) == 43);
static_assert(f(0) == 1);
int call(int x) { return f(x); }

// CHECK-LABEL: define linkonce_odr {{.*}} @_Z1fi(
// CHECK: invoke void @__cxa_throw({{.*}}ptr @_ZTIi,
// CHECK-NEXT: to label %{{.*}} unwind label %[[PAD:[a-zA-Z0-9.]+]]
// CHECK: [[PAD]]:
// CHECK: landingpad
// CHECK: catch ptr @_ZTIi
// CHECK: call void @_ZN5GuardD1Ev(
// CHECK: call ptr @__cxa_begin_catch(
// CHECK: call void @__cxa_end_catch()

constexpr int by_ref(int x) {
  int state = 0;
  try {
    Guard g{state};
    throw x;
  } catch (int &n) {
    ++n;
    return n + x + state;
  }
}

static_assert(by_ref(20) == 42);
int call_by_ref(int x) { return by_ref(x); }

// CHECK-LABEL: define linkonce_odr {{.*}} @_Z6by_refi(
// CHECK: invoke void @__cxa_throw({{.*}}ptr @_ZTIi,
// CHECK: landingpad
// CHECK: catch ptr @_ZTIi
// CHECK: call void @_ZN5GuardD1Ev(
// CHECK: [[OBJ:%.*]] = call ptr @__cxa_begin_catch(
// CHECK: store ptr [[OBJ]], ptr
// CHECK: call void @__cxa_end_catch()

constexpr int rethrow(int x) {
  try {
    try {
      throw x;
    } catch (int &n) {
      Guard g{n};
      throw;
    }
  } catch (int n) {
    return n;
  }
}

static_assert(rethrow(41) == 42);
int call_rethrow(int x) { return rethrow(x); }

// CHECK-LABEL: define linkonce_odr {{.*}} @_Z7rethrowi(
// CHECK: invoke void @__cxa_throw({{.*}}ptr @_ZTIi,
// CHECK: call ptr @__cxa_begin_catch(
// CHECK: invoke void @__cxa_rethrow()
// CHECK-NEXT: to label %{{.*}} unwind label %[[CLEANUP:[a-zA-Z0-9.]+]]
// CHECK: [[CLEANUP]]:
// CHECK: landingpad
// CHECK: call void @_ZN5GuardD1Ev(
// CHECK: call void @__cxa_end_catch()
// CHECK: call ptr @__cxa_begin_catch(
// CHECK: call void @__cxa_end_catch()

constexpr void raise_int(int x, int &state) {
  Guard callee{state};
  if (x)
    throw x;
}

constexpr int catch_call(int x) {
  int state = 0;
  try {
    Guard caller{state};
    raise_int(x, state);
    state += 10;
  } catch (int n) {
    return n + state;
  }
  return state;
}
static_assert(catch_call(0) == 12);
static_assert(catch_call(40) == 42);
int call_direct(int x) { return catch_call(x); }

// CHECK-LABEL: define linkonce_odr {{.*}} @_Z10catch_calli(
// CHECK: invoke void @_Z9raise_intiRi(
// CHECK-NEXT: to label %{{.*}} unwind label %[[CALLER:[a-zA-Z0-9.]+]]
// CHECK: [[CALLER]]:
// CHECK: landingpad
// CHECK: catch ptr @_ZTIi
// CHECK: call void @_ZN5GuardD1Ev(
// CHECK: call ptr @__cxa_begin_catch(
// CHECK: call void @__cxa_end_catch()

// CHECK-LABEL: define linkonce_odr {{.*}} @_Z9raise_intiRi(
// CHECK: invoke void @__cxa_throw({{.*}}ptr @_ZTIi,
// CHECK-NEXT: to label %{{.*}} unwind label %[[CALLEE:[a-zA-Z0-9.]+]]
// CHECK: [[CALLEE]]:
// CHECK: landingpad
// CHECK: cleanup
// CHECK: call void @_ZN5GuardD1Ev(
// CHECK: resume
