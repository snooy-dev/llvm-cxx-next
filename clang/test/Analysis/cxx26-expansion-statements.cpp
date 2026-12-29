// RUN: %clang_analyze_cc1 -std=c++26 -analyzer-checker=core,debug.ExprInspection -verify %s

void clang_analyzer_eval(bool);

void unsafeBody() {
  int *p = nullptr;
  template for (auto i : {1, 2}) {
    *p = 1; // expected-warning {{Dereference of null pointer (loaded from variable 'p')}}
  }
}

void assignInBody() {
  int *p = nullptr;
  int v = 0;
  template for (auto i : {1}) {
    p = &v;
  }
  *p = 1;
  clang_analyzer_eval(v == 1); // expected-warning {{TRUE}}
}

void unsafeAfterExpansion() {
  int v = 0;
  int *p = &v;
  template for (auto i : {1, 2}) {
    *p = i;
    if (i == 2)
      p = nullptr;
  }
  *p = 1; // expected-warning {{Dereference of null pointer (loaded from variable 'p')}}
}

void emptyExpansion() {
  int *p = nullptr;
  int v = 0;
  template for (p = &v; auto i : {}) {
    p = nullptr;
  }
  clang_analyzer_eval(p == &v); // expected-warning {{TRUE}}
}

void destructure() {
  struct Pair {
    int a, b;
  };
  Pair pair{1, 2};
  int n = 0;
  template for (auto i : pair) {
    n = 10 * n + i;
  }
  clang_analyzer_eval(n == 12); // expected-warning {{TRUE}}
}

void emptyDestructuring() {
  struct Empty {};
  int n = 0;
  template for (auto i : (++n, Empty{})) {
    n = 99;
  }
  clang_analyzer_eval(n == 1); // expected-warning {{TRUE}}
}

struct Base {
  Base(int x) : value(x) {}
  int value;
};
struct Derived : Base {};

void aggregateInitialization() {
  template for (auto i : {1}) {
    Derived object{{i}};
    clang_analyzer_eval(object.value == 1); // expected-warning {{TRUE}}
  }
}

void jumps() {
  int n = 0;
  template for (auto i : {1, 2, 3, 4, 5}) {
    if (i == 2)
      continue;
    if (i == 4)
      break;
    n = 10 * n + i;
  }
  clang_analyzer_eval(n == 13); // expected-warning {{TRUE}}
}

void nested() {
  int n = 0;
  template for (auto i : {1, 2}) {
    template for (auto j : {3, 4}) {
      n += i + j;
      break;
    }
    continue;
  }
  clang_analyzer_eval(n == 9); // expected-warning {{TRUE}}
}

struct Increment {
  int &n;
  ~Increment() { ++n; }
};

void cleanups() {
  int n = 0;
  template for (Increment outer{n}; auto i : {1, 2, 3}) {
    Increment inner{n};
    if (i == 1)
      continue;
    break;
  }
  clang_analyzer_eval(n == 3); // expected-warning {{TRUE}}
}

int destructions;
struct Empty {
  ~Empty() { ++destructions; }
};

void emptyTemporary() {
  destructions = 0;
  template for (auto i : Empty{}) {}
  clang_analyzer_eval(destructions == 1); // expected-warning {{TRUE}}
}

void clang_analyzer_warnIfReached();

struct Stop {
  int value;
  [[noreturn]] ~Stop();
};

void temporaryWithNoReturnDestructor() {
  template for (auto i : Stop{1}) {
    clang_analyzer_warnIfReached(); // expected-warning {{REACHABLE}}
  }
  clang_analyzer_warnIfReached();
}
