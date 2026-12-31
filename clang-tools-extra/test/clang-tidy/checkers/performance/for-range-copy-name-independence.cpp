// RUN: %check_clang_tidy -std=c++23 -check-suffixes=,CXX23 %s performance-for-range-copy %t
// RUN: %check_clang_tidy -std=c++26 -check-suffixes=,CXX26 %s performance-for-range-copy %t
// RUN: %check_clang_tidy -std=c++26 -check-suffixes=,CXX26 %s performance-for-range-copy %t -- \
// RUN:   -config="{CheckOptions: {performance-for-range-copy.WarnOnAllAutoCopies: true}}"

struct Guard {
  Guard(const Guard &);
  ~Guard();
  int value;
};

void copies(Guard (&guards)[2]) {
  for (const auto _ : guards) {}
  // CHECK-MESSAGES-CXX23: :[[@LINE-1]]:19: warning: the loop variable's type is not a reference type
  // CHECK-FIXES-CXX23: for (const auto& _ : guards) {}
  // CHECK-FIXES-CXX26: for (const auto _ : guards) {}

  for (const auto [_] : guards) {}
  // CHECK-MESSAGES-CXX23: :[[@LINE-1]]:19: warning: the loop variable's type is not a reference type
  // CHECK-FIXES-CXX23: for (const auto& [_] : guards) {}
  // CHECK-FIXES-CXX26: for (const auto [_] : guards) {}

  for (const auto _ : guards) (void)_;
  // CHECK-MESSAGES: :[[@LINE-1]]:19: warning: the loop variable's type is not a reference type
  // CHECK-FIXES: for (const auto& _ : guards) (void)_;

  for (const auto [_] : guards) (void)_;
  // CHECK-MESSAGES: :[[@LINE-1]]:19: warning: the loop variable's type is not a reference type
  // CHECK-FIXES: for (const auto& [_] : guards) (void)_;

  for (const auto named : guards) {}
  // CHECK-MESSAGES: :[[@LINE-1]]:19: warning: the loop variable's type is not a reference type
  // CHECK-FIXES: for (const auto& named : guards) {}
}

struct Pair {
  Pair(const Pair &);
  ~Pair();
  int x, y;
};

void bindings(Pair (&pairs)[2]) {
  for (const auto [_, y] : pairs) {}
  // CHECK-MESSAGES: :[[@LINE-1]]:19: warning: the loop variable's type is not a reference type
  // CHECK-FIXES: for (const auto& [_, y] : pairs) {}

#if __cplusplus >= 202400L
  for (const auto [_, _] : pairs) {}
  // CHECK-FIXES-CXX26: for (const auto [_, _] : pairs) {}

  for (auto _ : pairs) {}
  // CHECK-FIXES-CXX26: for (auto _ : pairs) {}

  for (auto [_, _] : pairs) {}
  // CHECK-FIXES-CXX26: for (auto [_, _] : pairs) {}
#endif
}
