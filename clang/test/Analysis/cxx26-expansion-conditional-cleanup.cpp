// RUN: %clang_analyze_cc1 -std=c++26 -analyzer-checker=core,debug.ExprInspection -verify %s
// RUN: %clang_analyze_cc1 -std=c++17 -analyzer-checker=core,debug.ExprInspection -verify %s

void clang_analyzer_eval(bool);

struct Guard {
  int &n;
  int step;
  ~Guard() { n += step; }
};

const Guard &id(const Guard &g) { return g; }
const Guard &first(const Guard &a, const Guard &) { return a; }

#if __cplusplus > 202302L
// The two arms share one materialization, but have distinct cleanups.
void conditionalValue(bool b) {
  int n = 0;
  template for (auto x : first(Guard{n, 1}, b ? Guard{n, 2} : Guard{n, 3})) {
    clang_analyzer_eval(n == 0); // expected-warning {{TRUE}}
  }
  int *p = nullptr;
  if (n == 1)
    *p = 1;
  clang_analyzer_eval(n == (b ? 3 : 4)); // expected-warning {{TRUE}}
}

// Each call has its own materialized argument. Reaching the inner decision
// must not depend on constructing the temporary in the outer false arm.
void nestedCalls(bool b, bool c) {
  int n = 0;
  template for (auto x : first(Guard{n, 1}, b ? (c ? id(Guard{n, 1})
                                                    : id(Guard{n, 1}))
                                               : id(Guard{n, 1}))) {
    clang_analyzer_eval(n == 0); // expected-warning {{TRUE}}
  }
  int *p = nullptr;
  if (n == 1)
    *p = 1;
  clang_analyzer_eval(n == 2); // expected-warning {{TRUE}}
}

void nestedValue(bool b, bool c) {
  int n = 0;
  template for (auto x : first(Guard{n, 1}, b ? Guard{n, 2}
                                               : (c ? Guard{n, 3} : Guard{n, 4}))) {
    break;
  }
  clang_analyzer_eval(n == (b ? 3 : (c ? 4 : 5))); // expected-warning {{TRUE}}
}

// Check reachability separately so that dropping an entire arm cannot hide
// an incorrect cleanup.
void reachableArms(bool b, bool c, bool d) {
  int n = 0;
  template for (auto x : first(Guard{n, 1}, b ? (c ? id(Guard{n, 2}) : id(Guard{n, 3}))
                                              : (d ? id(Guard{n, 4}) : id(Guard{n, 5})))) {
    clang_analyzer_eval(n == 0); // expected-warning {{TRUE}}
  }
  int *p = nullptr;
  if (n == 3)
    *p = 3; // expected-warning {{Dereference of null pointer}}
  if (n == 4)
    *p = 4; // expected-warning {{Dereference of null pointer}}
  if (n == 5)
    *p = 5; // expected-warning {{Dereference of null pointer}}
  if (n == 6)
    *p = 6; // expected-warning {{Dereference of null pointer}}
  if (n < 3 || n > 6)
    *p = 9;
}
#endif

void ordinaryValue(bool b) {
  int n = 0;
  first(Guard{n, 1}, b ? Guard{n, 2} : Guard{n, 3});
  clang_analyzer_eval(n == (b ? 3 : 4)); // expected-warning {{TRUE}}
}

void ordinaryNested(bool b, bool c, bool d) {
  int n = 0;
  first(Guard{n, 1}, b ? (c ? id(Guard{n, 2}) : id(Guard{n, 3}))
                       : (d ? id(Guard{n, 4}) : id(Guard{n, 5})));
  clang_analyzer_eval(n == (b ? (c ? 3 : 4) : (d ? 5 : 6))); // expected-warning {{TRUE}}
}

void skipped(bool b, bool c) {
  int n = 0;
  (void)(b && (c ? id(Guard{n, 1}) : id(Guard{n, 2})).step);
  clang_analyzer_eval(n == (b ? (c ? 1 : 2) : 0)); // expected-warning {{TRUE}}
}
