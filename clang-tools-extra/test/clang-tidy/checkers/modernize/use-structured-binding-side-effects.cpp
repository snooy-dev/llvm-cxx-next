// RUN: %check_clang_tidy -std=c++17-or-later %s modernize-use-structured-binding %t

#include <tuple>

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
