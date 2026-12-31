// RUN: %check_clang_tidy -std=c++23 -check-suffixes=,CXX23,DEFAULT %s performance-for-range-copy %t
// RUN: %check_clang_tidy -std=c++26 -check-suffixes=,CXX26,DEFAULT %s performance-for-range-copy %t
// RUN: %check_clang_tidy -std=c++26 -check-suffixes=,CXX26,ALL %s performance-for-range-copy %t -- \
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
  // CHECK-FIXES-CXX23: for (const auto& [_, y] : pairs) {}
  // CHECK-FIXES-CXX26: for (const auto [_, y] : pairs) {}

  for (const auto [_, y] : pairs) (void)y;
  // CHECK-MESSAGES: :[[@LINE-1]]:19: warning: the loop variable's type is not a reference type
  // CHECK-FIXES-CXX23: for (const auto& [_, y] : pairs) (void)y;
  // CHECK-FIXES-CXX26: for (const auto [_, y] : pairs) (void)y;

  for (auto [x, _] : pairs) (void)x;
  // CHECK-MESSAGES-DEFAULT: :[[@LINE-1]]:13: warning: loop variable is copied but only used as const reference
  // CHECK-MESSAGES-ALL: :[[@LINE-2]]:13: warning: the loop variable's type is not a reference type
  // CHECK-FIXES-CXX23: for (const auto& [x, _] : pairs) (void)x;
  // CHECK-FIXES-CXX26: for (auto [x, _] : pairs) (void)x;

  for (auto [_, y] : pairs) (void)_;
  // CHECK-MESSAGES-DEFAULT: :[[@LINE-1]]:13: warning: loop variable is copied but only used as const reference
  // CHECK-MESSAGES-ALL: :[[@LINE-2]]:13: warning: the loop variable's type is not a reference type
  // CHECK-FIXES-CXX23: for (const auto& [_, y] : pairs) (void)_;
  // CHECK-FIXES-CXX26: for (auto [_, y] : pairs) (void)_;

  for (const auto [_, y] : pairs) (void)(_ + y);
  // CHECK-MESSAGES: :[[@LINE-1]]:19: warning: the loop variable's type is not a reference type
  // CHECK-FIXES-CXX23: for (const auto& [_, y] : pairs) (void)(_ + y);
  // CHECK-FIXES-CXX26: for (const auto [_, y] : pairs) (void)(_ + y);

  for (const auto [x, y] : pairs) (void)y;
  // CHECK-MESSAGES: :[[@LINE-1]]:19: warning: the loop variable's type is not a reference type
  // CHECK-FIXES: for (const auto& [x, y] : pairs) (void)y;

#if __cplusplus >= 202400L
  for (const auto [_, _] : pairs) {}
  // CHECK-FIXES-CXX26: for (const auto [_, _] : pairs) {}

  for (auto _ : pairs) {}
  // CHECK-FIXES-CXX26: for (auto _ : pairs) {}

  for (auto [_, _] : pairs) {}
  // CHECK-FIXES-CXX26: for (auto [_, _] : pairs) {}
#endif
}

#if __cplusplus >= 202400L
template <class T> void packs(T (&pairs)[2]) {
  for (const auto [x, ..._] : pairs) (void)x;
  // CHECK-MESSAGES-CXX26: :[[@LINE-1]]:19: warning: the loop variable's type is not a reference type
  // CHECK-FIXES-CXX26: for (const auto [x, ..._] : pairs) (void)x;

  for (const auto [..._, y] : pairs) ((void)_, ...);
  // CHECK-MESSAGES-CXX26: :[[@LINE-1]]:19: warning: the loop variable's type is not a reference type
  // CHECK-FIXES-CXX26: for (const auto [..._, y] : pairs) ((void)_, ...);
}
template void packs(Pair (&)[2]);
#endif
