// RUN: %check_clang_tidy -std=c++23 -check-suffix=PRE26 %s readability-identifier-naming,readability-identifier-length %t -- \
// RUN:   -config='{CheckOptions: {readability-identifier-naming.VariablePrefix: var}}'
// RUN: %check_clang_tidy -std=c++26-or-later %s readability-identifier-naming,readability-identifier-length %t -- \
// RUN:   -config='{CheckOptions: { \
// RUN:     readability-identifier-naming.VariablePrefix: var, \
// RUN:     readability-identifier-naming.MemberPrefix: member, \
// RUN:     readability-identifier-naming.ParameterPrefix: param, \
// RUN:     readability-identifier-naming.LambdaCapturePrefix: capture, \
// RUN:     readability-identifier-length.IgnoredBindingNames: "", \
// RUN:     readability-identifier-length.IgnoredLoopCounterNames: "" \
// RUN:   }}' -- -fexceptions
// RUN: %clang_cc1 -std=c++26 -fcxx-exceptions -fexceptions -fsyntax-only %t.cpp

int sideEffect();

void local() {
  int _ = sideEffect();
  // CHECK-MESSAGES-PRE26: :[[@LINE-1]]:7: warning: invalid case style for variable '_' [readability-identifier-naming]
  // CHECK-MESSAGES-PRE26: :[[@LINE-2]]:7: warning: variable name '_' is too short, expected at least 3 characters [readability-identifier-length]
  // CHECK-FIXES-PRE26: int var_ = sideEffect();
  // CHECK-FIXES: int _ = sideEffect();
}

#if __cplusplus > 202302L
struct Pair {
  int _, _;
  // CHECK-FIXES: int _, _;
};

Pair nextPair();

#define DECLARE(name) int name = sideEffect()

void repeated() {
  int _ = sideEffect();
  DECLARE(_);
  auto [_, _] = nextPair();
  [_ = sideEffect(), _ = sideEffect()] {
    auto [_, _] = nextPair();
  }();
  // CHECK-FIXES: int _ = sideEffect();
  // CHECK-FIXES-NEXT: DECLARE(_);
  // CHECK-FIXES-NEXT: auto [_, _] = nextPair();
  // CHECK-FIXES-NEXT: [_ = sideEffect(), _ = sideEffect()] {
  // CHECK-FIXES-NEXT: auto [_, _] = nextPair();
  if (int _ = sideEffect()) {}
  for (int _ = sideEffect();;) break;
  try {} catch (int _) {}
}

#define SHARED(name) void shared(int name) { { int name = 1; int name = 2; } }
SHARED(_)
// CHECK-MESSAGES: :[[@LINE-1]]:8: warning: invalid case style for parameter '_'; cannot be fixed automatically [readability-identifier-naming]
// CHECK-MESSAGES: :[[@LINE-2]]:8: warning: parameter name '_' is too short, expected at least 3 characters [readability-identifier-length]
// CHECK-FIXES: SHARED(_)

void ordinary(int _) {
  // CHECK-MESSAGES: :[[@LINE-1]]:19: warning: invalid case style for parameter '_' [readability-identifier-naming]
  // CHECK-MESSAGES: :[[@LINE-2]]:19: warning: parameter name '_' is too short, expected at least 3 characters [readability-identifier-length]
  // CHECK-FIXES: void ordinary(int param_) {
  int x = _;
  // CHECK-MESSAGES: :[[@LINE-1]]:7: warning: invalid case style for variable 'x' [readability-identifier-naming]
  // CHECK-MESSAGES: :[[@LINE-2]]:7: warning: variable name 'x' is too short, expected at least 3 characters [readability-identifier-length]
  // CHECK-FIXES: int varx = param_;
}

struct AnonymousUnion {
  union { int _; };
  // CHECK-MESSAGES: :[[@LINE-1]]:15: warning: invalid case style for member '_' [readability-identifier-naming]
  // CHECK-FIXES: union { int member_; };
};

void storage() {
  {
    static int _ = sideEffect();
    // CHECK-MESSAGES: :[[@LINE-1]]:16: warning: invalid case style for variable '_' [readability-identifier-naming]
    // CHECK-MESSAGES: :[[@LINE-2]]:16: warning: variable name '_' is too short, expected at least 3 characters [readability-identifier-length]
    // CHECK-FIXES: static int var_ = sideEffect();
  }
  {
    thread_local int _ = sideEffect();
    // CHECK-MESSAGES: :[[@LINE-1]]:22: warning: invalid case style for variable '_' [readability-identifier-naming]
    // CHECK-MESSAGES: :[[@LINE-2]]:22: warning: variable name '_' is too short, expected at least 3 characters [readability-identifier-length]
    // CHECK-FIXES: thread_local int var_ = sideEffect();
  }
  {
    static auto [_, varOther] = nextPair();
    // CHECK-MESSAGES: :[[@LINE-1]]:18: warning: binding variable name '_' is too short, expected at least 2 characters [readability-identifier-length]
    // CHECK-MESSAGES: :[[@LINE-2]]:18: warning: invalid case style for variable '_' [readability-identifier-naming]
    // CHECK-FIXES: static auto [var_, varOther] = nextPair();
  }
  {
    thread_local auto [_, varOther] = nextPair();
    // CHECK-MESSAGES: :[[@LINE-1]]:24: warning: binding variable name '_' is too short, expected at least 2 characters [readability-identifier-length]
    // CHECK-MESSAGES: :[[@LINE-2]]:24: warning: invalid case style for variable '_' [readability-identifier-naming]
    // CHECK-FIXES: thread_local auto [var_, varOther] = nextPair();
  }
}
#endif
