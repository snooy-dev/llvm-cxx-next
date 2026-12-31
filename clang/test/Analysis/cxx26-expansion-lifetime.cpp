// RUN: %clang_analyze_cc1 -std=c++26 -Wunreachable-code-return -analyzer-checker=core,debug.ExprInspection -verify %s

void clang_analyzer_eval(bool);
void clang_analyzer_warnIfReached();

struct Guard {
  int &n;
  ~Guard() { ++n; }
};

const Guard &identity(const Guard &guard) { return guard; }

void destructure() {
  int n = 0;
  template for (auto x : identity(Guard{n})) {
    clang_analyzer_eval(n == 0); // expected-warning {{TRUE}}
  }
  clang_analyzer_eval(n == 1); // expected-warning {{TRUE}}
}

struct Range {
  int data[1] = {7};
  constexpr auto begin() const { return data; }
  constexpr auto end() const { return data + 1; }
};
struct Empty : Range {
  constexpr auto end() const { return data; }
};

constexpr Range range{};
constexpr Empty empty{};

struct Temp {
  static int count;
  constexpr ~Temp() {
    if !consteval {
      ++count;
    }
  }
};

int Temp::count;
constexpr const Range &ref(const Temp &) { return range; }
constexpr const Empty &emptyRef(const Temp &) { return empty; }

void iteration() {
  Temp::count = 0;
  template for (auto x : ref(Temp{})) {
    clang_analyzer_eval(Temp::count == 0); // expected-warning {{TRUE}}
    break;
  }
  clang_analyzer_eval(Temp::count == 1); // expected-warning {{TRUE}}
}

void noIterations() {
  Temp::count = 0;
  template for (auto x : emptyRef(Temp{})) {
    clang_analyzer_warnIfReached();
  }
  clang_analyzer_eval(Temp::count == 1); // expected-warning {{TRUE}}
}

const Guard &second(const Guard &, const Guard &b) { return b; }

void multiple() {
  int n = 0;
  template for (auto x : second(Guard{n}, Guard{n})) {
    clang_analyzer_eval(n == 0); // expected-warning {{TRUE}}
  }
  clang_analyzer_eval(n == 2); // expected-warning {{TRUE}}
}

void conditional(bool b) {
  int x = 0, y = 0;
  template for (auto v : b ? identity(Guard{x}) : identity(Guard{y})) {
    clang_analyzer_eval(x == 0 && y == 0); // expected-warning {{TRUE}}
  }
  clang_analyzer_eval(x == int(b) && y == int(!b)); // expected-warning {{TRUE}}
}

template <class T> void earlyReturn(int &n) {
  template for (auto x : identity(T{n})) {
    return;
  }
}

void instantiate() {
  int n = 0;
  earlyReturn<Guard>(n);
  clang_analyzer_eval(n == 1); // expected-warning {{TRUE}}
}

void returnFromConditionalValue(int &n, bool b) {
  template for (auto x : identity(b ? Guard{n} : Guard{n})) {
    return;
  }
}

int returnFromConditionalCalls(int &n, bool b, bool early) {
  template for (auto x : b ? identity(Guard{n}) : identity(Guard{n})) {
    if (early)
      return n;
  }
  return n;
}

void checkConditionalReturns(bool b) {
  int n = 0;
  returnFromConditionalValue(n, b);
  clang_analyzer_eval(n == 1); // expected-warning {{TRUE}}

  // The return operand is evaluated before the extended temporary dies.
  n = 0;
  int result = returnFromConditionalCalls(n, b, true);
  clang_analyzer_eval(result == 0 && n == 1); // expected-warning {{TRUE}}

  n = 0;
  result = returnFromConditionalCalls(n, b, false);
  clang_analyzer_eval(result == 1 && n == 1); // expected-warning {{TRUE}}
}

constexpr Range value(const Temp &) { return range; }

void byValue() {
  Temp::count = 0;
  template for (auto x : value(Temp{})) {
    clang_analyzer_eval(Temp::count == 1); // expected-warning {{TRUE}}
  }
  clang_analyzer_eval(Temp::count == 1); // expected-warning {{TRUE}}
}

void nestedReturn(int &outer, int &inner) {
  template for (auto x : identity(Guard{outer})) {
    template for (auto y : identity(Guard{inner})) {
      return;
    }
  }
}

void checkNestedReturn() {
  int outer = 0, inner = 0;
  nestedReturn(outer, inner);
  clang_analyzer_eval(outer == 1 && inner == 1); // expected-warning {{TRUE}}
}

struct Stop {
  int n;
  [[noreturn]] ~Stop();
};
const Stop &identity(const Stop &s) { return s; }

void noReturnDestructor() {
  template for (auto x : identity(Stop{1})) {
    clang_analyzer_warnIfReached(); // expected-warning {{REACHABLE}}
  }
  clang_analyzer_warnIfReached();
}

// The return is executed even though an enclosing destructor never returns.
int returnBeforeNoReturnDestructor(int &n, bool b) {
  Stop stop{0};
  template for (auto x : identity(b ? Guard{n} : Guard{n})) {
    return 7;
  }
}

void checkNoReturnCleanup(bool b) {
  int n = 0;
  returnBeforeNoReturnDestructor(n, b);
  clang_analyzer_warnIfReached();
}
