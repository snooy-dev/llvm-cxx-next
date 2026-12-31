// RUN: %check_clang_tidy -std=c++26-or-later -check-suffix=NORMAL %s bugprone-reserved-identifier %t
// RUN: %check_clang_tidy -std=c++26-or-later -check-suffix=INVERT %s bugprone-reserved-identifier %t -- \
// RUN:   -config='{CheckOptions: {bugprone-reserved-identifier.Invert: true}}'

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
