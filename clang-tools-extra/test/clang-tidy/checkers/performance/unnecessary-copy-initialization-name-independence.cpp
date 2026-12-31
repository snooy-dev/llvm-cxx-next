// RUN: %check_clang_tidy -std=c++23 -check-suffixes=,CXX23 %s performance-unnecessary-copy-initialization %t
// RUN: %check_clang_tidy -std=c++26 -check-suffixes=,CXX26 %s performance-unnecessary-copy-initialization %t

struct Guard {
  Guard(const Guard &);
  ~Guard();
  void inspect() const;
};

const Guard &acquire();

void fromCall() {
  Guard _ = acquire();
  // CHECK-MESSAGES-CXX23: :[[@LINE-1]]:9: warning: the variable '_' of type 'Guard' is copy-constructed from a const reference but is never used; consider removing the statement [performance-unnecessary-copy-initialization]
  // CHECK-FIXES-CXX23-NOT: Guard _ = acquire();
  // CHECK-FIXES-CXX26: Guard _ = acquire();
}

void ordinaryCopy() {
  Guard copy = acquire();
  // CHECK-MESSAGES: :[[@LINE-1]]:9: warning: the variable 'copy' of type 'Guard' is copy-constructed from a const reference but is never used; consider removing the statement [performance-unnecessary-copy-initialization]
  // CHECK-FIXES-NOT: Guard copy = acquire();
}

#define HOLD(name) Guard name = acquire()

void referenced(const Guard &source) {
  auto _ = acquire();
  // CHECK-MESSAGES: :[[@LINE-1]]:8: warning: the variable '_' of type 'Guard' is copy-constructed from a const reference but is only used as const reference; consider making it a const reference [performance-unnecessary-copy-initialization]
  // CHECK-FIXES: const auto& _ = acquire();
  _.inspect();
#if __cplusplus >= 202400L
  auto _ = source;
  // CHECK-FIXES-CXX26: auto _ = source;
  HOLD(_);
  // CHECK-FIXES-CXX26: HOLD(_);
#endif
}

void staticStorage() {
  static Guard _ = acquire();
  // CHECK-FIXES: static Guard _ = acquire();
}

void threadStorage() {
  thread_local Guard _ = acquire();
  // CHECK-FIXES: thread_local Guard _ = acquire();
}
