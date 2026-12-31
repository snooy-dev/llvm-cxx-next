// RUN: %check_clang_tidy -std=c++17-or-later %s modernize-use-structured-binding %t
// RUN: %clang_cc1 -std=c++26 -pedantic-errors -fsyntax-only %t.cpp

struct Pair { int first, second; };
Pair make();

void local() {
#define _ 42
  auto pair = make();
#undef _
  int _ = pair.first;
  int other = pair.second;
  // CHECK-FIXES: auto pair = make();
  // CHECK-FIXES: int _ = pair.first;
  // CHECK-FIXES-NEXT: int other = pair.second;
}

void range(Pair (&pairs)[2]) {
#define secondName 42
  for (auto pair : pairs) {
#undef secondName
    int _ = pair.first;
    int secondName = pair.second;
    // CHECK-FIXES: for (auto pair : pairs) {
    // CHECK-FIXES: int _ = pair.first;
    // CHECK-FIXES-NEXT: int secondName = pair.second;
  }
}

int between() {
  auto pair = Pair{2, 3};
  int _ = pair.first;
#define _ 42
  int other = pair.second;
  // CHECK-FIXES: int _ = pair.first;
  // CHECK-FIXES-NEXT: #define _ 42
  // CHECK-FIXES-NEXT: int other = pair.second;
  return _ + other;
#undef _
}

void safe() {
#define _(x) x
  auto pair = make();
  // CHECK-MESSAGES: :[[@LINE-1]]:3: warning: use a structured binding to decompose a pair [modernize-use-structured-binding]
  // CHECK-FIXES: auto [_, other] = make();
  int _ = pair.first;
  int other = pair.second;
#undef _
}
