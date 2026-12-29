// RUN: %check_clang_tidy -std=c++26 %s readability-implicit-bool-conversion %t
// RUN: %clang_cc1 -std=c++26 -fsyntax-only %t.cpp

struct Doubles {
  double a, b;
};

void conflicts(int *p, int *q, int i, bool b) {
  template for (auto x : {p, q}) {
    int n = !x;
    // CHECK-MESSAGES: :[[@LINE-1]]:13: warning: implicit conversion 'bool' -> 'int' [readability-implicit-bool-conversion]
    // CHECK-MESSAGES: :[[@LINE-2]]:14: warning: implicit conversion 'int *' -> 'bool' [readability-implicit-bool-conversion]
    // CHECK-FIXES: int n = !x;
    int tail = b && x;
    // CHECK-MESSAGES: :[[@LINE-1]]:16: warning: implicit conversion 'bool' -> 'int' [readability-implicit-bool-conversion]
    // CHECK-MESSAGES: :[[@LINE-2]]:21: warning: implicit conversion 'int *' -> 'bool' [readability-implicit-bool-conversion]
    // CHECK-FIXES: int tail = b && x;
    int safe = (!x);
    // CHECK-MESSAGES: :[[@LINE-1]]:16: warning: implicit conversion 'bool' -> 'int' [readability-implicit-bool-conversion]
    // CHECK-MESSAGES: :[[@LINE-2]]:18: warning: implicit conversion 'int *' -> 'bool' [readability-implicit-bool-conversion]
    // CHECK-FIXES: int safe = static_cast<int>(x == nullptr);
    bool independent = i;
    // CHECK-MESSAGES: :[[@LINE-1]]:24: warning: implicit conversion 'int' -> 'bool' [readability-implicit-bool-conversion]
    // CHECK-FIXES: bool independent = i != 0;
  }
}

constexpr int sum(Doubles values, bool b) {
  int total = 0;
  template for (auto x : values) {
    int m = !x;
    // CHECK-MESSAGES: :[[@LINE-1]]:13: warning: implicit conversion 'bool' -> 'int' [readability-implicit-bool-conversion]
    // CHECK-MESSAGES: :[[@LINE-2]]:14: warning: implicit conversion 'double' -> 'bool' [readability-implicit-bool-conversion]
    // CHECK-FIXES: int m = !x;
    int independent = b;
    // CHECK-MESSAGES: :[[@LINE-1]]:23: warning: implicit conversion 'bool' -> 'int' [readability-implicit-bool-conversion]
    // CHECK-FIXES: int independent = static_cast<int>(b);
    total += m + independent;
  }
  return total;
}
static_assert(sum({0.5, 0.0}, false) == 1);

struct A {
  bool dst;
  int src;
};
struct B {
  int dst;
  bool src;
};

void directions(A a, B b) {
  template for (auto x : {a, b}) {
    x.dst = x.src;
    // CHECK-MESSAGES: :[[@LINE-1]]:13: warning: implicit conversions to and from 'bool' in an expansion statement [readability-implicit-bool-conversion]
    // CHECK-FIXES: x.dst = x.src;
  }
  template for (auto x : {b, a}) {
    x.dst = x.src;
    // CHECK-MESSAGES: :[[@LINE-1]]:13: warning: implicit conversions to and from 'bool' in an expansion statement [readability-implicit-bool-conversion]
    // CHECK-FIXES: x.dst = x.src;
  }
}

enum Value { Zero, One };
constexpr bool operator!=(Value, int) { return false; }

constexpr bool any() {
  template for (auto x : {Zero, One}) {
    bool result = x;
    // CHECK-MESSAGES: :[[@LINE-1]]:19: warning: implicit conversion 'Value' -> 'bool' [readability-implicit-bool-conversion]
    // CHECK-FIXES: bool result = x;
    if (result)
      return true;
  }
  return false;
}
static_assert(any());

struct Convertible {
  constexpr operator int() const { return 1; }
};
constexpr bool operator!=(Convertible, int) { return false; }

void throughInt() {
  template for (auto x : {Convertible{}, Convertible{}}) {
    bool result = x;
    // CHECK-MESSAGES: :[[@LINE-1]]:19: warning: implicit conversion 'int' -> 'bool' [readability-implicit-bool-conversion]
    // CHECK-FIXES: bool result = x;
  }
  template for (auto x : {1, Convertible{}}) {
    bool converted = x;
    // CHECK-MESSAGES: :[[@LINE-1]]:22: warning: implicit conversion to 'bool' in an expansion statement [readability-implicit-bool-conversion]
    // CHECK-FIXES: bool converted = x;
  }
}

struct Box {
  using Number = int;
  Number dst;
};

void memberAlias(Box a, Box b, bool flag) {
  template for (auto &x : {a, b}) {
    x.dst = flag;
    // CHECK-MESSAGES: :[[@LINE-1]]:13: warning: implicit conversion 'bool' -> 'Number' (aka 'int') [readability-implicit-bool-conversion]
    // CHECK-FIXES: x.dst = flag;
    x.dst = true;
    // CHECK-MESSAGES: :[[@LINE-1]]:13: warning: implicit conversion 'bool' -> 'Number' (aka 'int') [readability-implicit-bool-conversion]
    // CHECK-FIXES: x.dst = 1;
  }
}
