// RUN: %check_clang_tidy -std=c++17-or-later %s modernize-use-structured-binding %t

#include <tuple>

int bump(int &value) { return ++value; }

int firstCall() {
  int _ = 0;
  int x = bump(_);
  int y = 0;
  std::tie(x, y) = std::pair<int, int>{3, 4};
  // CHECK-FIXES: int x = bump(_);
  // CHECK-FIXES-NEXT: int y = 0;
  // CHECK-FIXES-NEXT: std::tie(x, y) = std::pair<int, int>{3, 4};
  return _;
}

void secondCall(int &value) {
  int x = 0;
  int y = 1 + bump(value);
  std::tie(x, y) = std::pair<int, int>{3, 4};
  // CHECK-FIXES: int x = 0;
  // CHECK-FIXES-NEXT: int y = 1 + bump(value);
  // CHECK-FIXES-NEXT: std::tie(x, y) = std::pair<int, int>{3, 4};
}

int calls;
struct Counter {
  int count;
  Counter(int) : count(bump(calls)) {}
};

void memberInitializer() {
  Counter x(1);
  Counter y(2);
  std::tie(x, y) = std::pair<Counter, Counter>{3, 4};
  // CHECK-FIXES: Counter x(1);
  // CHECK-FIXES-NEXT: Counter y(2);
  // CHECK-FIXES-NEXT: std::tie(x, y) = std::pair<Counter, Counter>{3, 4};
}

int pure() {
  int x = 0;
  int y = 0;
  std::tie(x, y) = std::pair<int, int>{3, 4};
  // CHECK-MESSAGES: :[[@LINE-1]]:3: warning: use a structured binding to decompose a pair [modernize-use-structured-binding]
  // CHECK-FIXES: auto [x, y] = std::pair<int, int>{3, 4};
  return x + y;
}

struct Pure {
  int value;
  Pure(int n) : value(n) {}
};

void construct() {
  Pure left = Pure(1);
  Pure right = Pure(2);
  std::tie(left, right) = std::pair<Pure, Pure>{8, 9};
  // CHECK-MESSAGES: :[[@LINE-1]]:3: warning: use a structured binding to decompose a pair [modernize-use-structured-binding]
  // CHECK-FIXES: auto [left, right] = std::pair<Pure, Pure>{8, 9};
}

void tie(int &events) {
  int _ = ++events;
  int value = ++events;
  std::tie(_, value) = std::pair<int, int>{3, 4};
  // CHECK-FIXES: int _ = ++events;
  // CHECK-FIXES-NEXT: int value = ++events;
  // CHECK-FIXES-NEXT: std::tie(_, value) = std::pair<int, int>{3, 4};
}

struct Guard {
  Guard(const Guard &);
};

struct Pair { Guard first, second; };
Pair get();

void copyMembers() {
  auto pair = get();
  Guard _ = pair.first;
  Guard other = pair.second;
  // CHECK-FIXES: auto pair = get();
  // CHECK-FIXES-NEXT: Guard _ = pair.first;
  // CHECK-FIXES-NEXT: Guard other = pair.second;
}

#if __cplusplus >= 202400L
struct Assigned {
  Assigned &operator=(const Assigned &);
};

void assign() {
  Assigned _;
  Assigned value;
  std::tie(_, value) = std::pair<Assigned, Assigned>{};
  // CHECK-FIXES: Assigned _;
  // CHECK-FIXES-NEXT: Assigned value;
  // CHECK-FIXES-NEXT: std::tie(_, value) = std::pair<Assigned, Assigned>{};
}

void repeat() {
  auto pair = get();
  Guard _ = pair.first;
  Guard _ = pair.second;
  // CHECK-FIXES: auto pair = get();
  // CHECK-FIXES-NEXT: Guard _ = pair.first;
  // CHECK-FIXES-NEXT: Guard _ = pair.second;
}
#endif

struct Owner { ~Owner(); };
struct Owners { Owner first, second; };
Owners acquire();

void destructors() {
  auto pair = acquire();
  Owner first = pair.first;
  Owner second = pair.second;
  // CHECK-FIXES: auto pair = acquire();
  // CHECK-FIXES-NEXT: Owner first = pair.first;
  // CHECK-FIXES-NEXT: Owner second = pair.second;
}

void takeReferences(Pair &source) {
  auto &pair = source;
  // CHECK-MESSAGES: :[[@LINE-1]]:3: warning: use a structured binding to decompose a pair [modernize-use-structured-binding]
  // CHECK-FIXES: auto& [_, other] = source;
  Guard &_ = pair.first;
  Guard &other = pair.second;
}
