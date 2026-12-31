// RUN: %check_clang_tidy -std=c++26-or-later -check-suffix=NORMAL %s bugprone-reserved-identifier %t
// RUN: %clang_cc1 -std=c++26 -fsyntax-only %t.cpp
// RUN: %check_clang_tidy -std=c++26-or-later -check-suffix=INVERT %s bugprone-reserved-identifier %t -- \
// RUN:   -config='{CheckOptions: {bugprone-reserved-identifier.Invert: true}}'
// RUN: %clang_cc1 -std=c++26 -fsyntax-only %t.cpp

int read() {
  // CHECK-MESSAGES-INVERT: :[[@LINE-1]]:5: warning: declaration uses identifier 'read', which is not a reserved identifier [bugprone-reserved-identifier]
  // CHECK-FIXES-INVERT: int __read() {
  int _ = 1;
  // CHECK-MESSAGES-INVERT: :[[@LINE-1]]:7: warning: declaration uses identifier '_', which is not a reserved identifier; cannot be fixed automatically [bugprone-reserved-identifier]
  int __ = 2;
  // CHECK-MESSAGES-NORMAL: :[[@LINE-1]]:7: warning: declaration uses identifier '__', which is a reserved identifier; cannot be fixed automatically [bugprone-reserved-identifier]
  // CHECK-FIXES-NORMAL: int __ = 2;
  int _ = 3;
  // CHECK-MESSAGES-INVERT: :[[@LINE-1]]:7: warning: declaration uses identifier '_', which is not a reserved identifier; cannot be fixed automatically [bugprone-reserved-identifier]
  // CHECK-FIXES-INVERT: int _ = 3;
  return __;
  // CHECK-FIXES-NORMAL: return __;
}

#define __ 42
// CHECK-MESSAGES-NORMAL: :[[@LINE-1]]:9: warning: declaration uses identifier '__', which is a reserved identifier; cannot be fixed automatically [bugprone-reserved-identifier]
// CHECK-FIXES-NORMAL: #define __ 42
#define __Safe 3
// CHECK-MESSAGES-NORMAL: :[[@LINE-1]]:9: warning: declaration uses identifier '__Safe', which is a reserved identifier [bugprone-reserved-identifier]
// CHECK-FIXES-NORMAL: #define Safe 3

int fromMacro() {
  // CHECK-MESSAGES-INVERT: :[[@LINE-1]]:5: warning: declaration uses identifier 'fromMacro', which is not a reserved identifier [bugprone-reserved-identifier]
  int _ = __;
  // CHECK-MESSAGES-INVERT: :[[@LINE-1]]:7: warning: declaration uses identifier '_', which is not a reserved identifier; cannot be fixed automatically [bugprone-reserved-identifier]
  // CHECK-FIXES-NORMAL: int _ = __;
  return _ + __Safe;
  // CHECK-FIXES-NORMAL: return _ + Safe;
}
