// RUN: %check_clang_tidy -std=c++23 -check-suffix=PRE26 %s readability-identifier-naming %t -- \
// RUN:   -config='{CheckOptions: {readability-identifier-naming.VariableCase: lower_case, readability-identifier-naming.MacroDefinitionCase: lower_case}}'
// RUN: %clang_cc1 -std=c++23 -fsyntax-only %t.cpp
// RUN: %check_clang_tidy -std=c++26-or-later %s readability-identifier-naming %t -- \
// RUN:   -config='{CheckOptions: {readability-identifier-naming.VariableCase: lower_case, readability-identifier-naming.MacroDefinitionCase: lower_case}}'
// RUN: %clang_cc1 -std=c++26 -fsyntax-only %t.cpp

int local() {
#if __cplusplus > 202302L
  int _ = 1;
#endif
  int __ = 2;
  // CHECK-MESSAGES-PRE26: :[[@LINE-1]]:7: warning: invalid case style for variable '__' [readability-identifier-naming]
  // CHECK-MESSAGES: :[[@LINE-2]]:7: warning: invalid case style for variable '__'; cannot be fixed automatically [readability-identifier-naming]
  // CHECK-FIXES-PRE26: int _ = 2;
  // CHECK-FIXES: int __ = 2;
  return __;
  // CHECK-FIXES-PRE26: return _;
  // CHECK-FIXES: return __;
}

#define __ 42
// CHECK-MESSAGES-PRE26: :[[@LINE-1]]:9: warning: invalid case style for macro definition '__' [readability-identifier-naming]
// CHECK-MESSAGES: :[[@LINE-2]]:9: warning: invalid case style for macro definition '__'; cannot be fixed automatically [readability-identifier-naming]
// CHECK-FIXES-PRE26: #define _ 42
// CHECK-FIXES: #define __ 42
#define __Safe 3
// CHECK-MESSAGES-PRE26: :[[@LINE-1]]:9: warning: invalid case style for macro definition '__Safe' [readability-identifier-naming]
// CHECK-MESSAGES: :[[@LINE-2]]:9: warning: invalid case style for macro definition '__Safe' [readability-identifier-naming]
// CHECK-FIXES-PRE26: #define safe 3
// CHECK-FIXES: #define safe 3

int fromMacro() {
#if __cplusplus > 202302L
  int _ = __;
  // CHECK-FIXES: int _ = __;
  return _ + __Safe;
  // CHECK-FIXES: return _ + safe;
#else
  return __ + __Safe;
  // CHECK-FIXES-PRE26: return _ + safe;
#endif
}
