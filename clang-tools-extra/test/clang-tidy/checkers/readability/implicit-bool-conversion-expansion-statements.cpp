// RUN: %check_clang_tidy -std=c++26 %s readability-implicit-bool-conversion %t

struct Mixed {
  int i;
  int *p;
};

void consume(bool);

void enumerating(Mixed m, int n, bool b) {
  template for (auto x : {m.i, m.p,}) {
    consume(x);
    // CHECK-MESSAGES: :[[@LINE-1]]:13: warning: implicit conversion to 'bool' in an expansion statement [readability-implicit-bool-conversion]
    // CHECK-FIXES: consume(x);
    consume(n);
    // CHECK-MESSAGES: :[[@LINE-1]]:13: warning: implicit conversion 'int' -> 'bool' [readability-implicit-bool-conversion]
    // CHECK-FIXES: consume(n != 0);
    consume(x != 0);
    // CHECK-FIXES: consume(x != 0);
  }

  template for (auto x : {m.p, b}) {
    consume(x);
    // CHECK-MESSAGES: :[[@LINE-1]]:13: warning: implicit conversion to 'bool' in an expansion statement [readability-implicit-bool-conversion]
    // CHECK-FIXES: consume(x);
  }

  template for (auto x : {n, 1.0}) {
    x = b;
    // CHECK-MESSAGES: :[[@LINE-1]]:9: warning: implicit conversion from 'bool' in an expansion statement [readability-implicit-bool-conversion]
    // CHECK-FIXES: x = b;
  }
}

void destructuring(Mixed m, int (&values)[2]) {
  template for (auto x : m) {
    consume(x);
    // CHECK-MESSAGES: :[[@LINE-1]]:13: warning: implicit conversion to 'bool' in an expansion statement [readability-implicit-bool-conversion]
    // CHECK-FIXES: consume(x);
  }

  template for (auto x : values) {
    consume(x);
    // CHECK-MESSAGES: :[[@LINE-1]]:13: warning: implicit conversion 'int' -> 'bool' [readability-implicit-bool-conversion]
    // CHECK-FIXES: consume(x != 0);
  }

  struct Empty {};
  static constexpr Empty empty;
  template for (constexpr auto x : empty) {
    consume(x);
  }
}

void initializers(Mixed m) {
  template for (bool x : m) { consume(x); }
  // CHECK-FIXES: template for (bool x : m) { consume(x); }
  template for (bool x : {m.i, m.p}) { consume(x); }
  // CHECK-MESSAGES: :[[@LINE-1]]:27: warning: implicit conversion 'int' -> 'bool' [readability-implicit-bool-conversion]
  // CHECK-MESSAGES: :[[@LINE-2]]:32: warning: implicit conversion 'int *' -> 'bool' [readability-implicit-bool-conversion]
  // CHECK-FIXES: template for (bool x : {m.i != 0, m.p != nullptr}) { consume(x); }
}

void nested(Mixed m, int n) {
  template for (auto x : {m.i, m.p}) {
    template for (bool y : {x}) { consume(y); }
    // CHECK-MESSAGES: :[[@LINE-1]]:29: warning: implicit conversion to 'bool' in an expansion statement [readability-implicit-bool-conversion]
    // CHECK-FIXES: template for (bool y : {x}) { consume(y); }
    if constexpr (__is_same(decltype(x), int))
      consume(n);
    // CHECK-MESSAGES: :[[@LINE-1]]:15: warning: implicit conversion 'int' -> 'bool' [readability-implicit-bool-conversion]
    // CHECK-FIXES: consume(n != 0);
  }
}
