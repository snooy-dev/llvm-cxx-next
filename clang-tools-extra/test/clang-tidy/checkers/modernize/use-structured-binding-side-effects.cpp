// RUN: %check_clang_tidy -std=c++17-or-later %s modernize-use-structured-binding %t

struct Guard {
  Guard(const Guard &);
  ~Guard();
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
void repeat() {
  auto pair = get();
  Guard _ = pair.first;
  Guard _ = pair.second;
  // CHECK-FIXES: auto pair = get();
  // CHECK-FIXES-NEXT: Guard _ = pair.first;
  // CHECK-FIXES-NEXT: Guard _ = pair.second;
}
#endif

void takeReferences(Pair &source) {
  auto &pair = source;
  // CHECK-MESSAGES: :[[@LINE-1]]:3: warning: use a structured binding to decompose a pair [modernize-use-structured-binding]
  // CHECK-FIXES: auto& [_, other] = source;
  Guard &_ = pair.first;
  Guard &other = pair.second;
}
