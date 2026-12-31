// RUN: %clang_analyze_cc1 -std=c++26 -analyzer-checker=core,debug.ExprInspection -verify %s

void clang_analyzer_eval(bool);
void clang_analyzer_warnIfReached();

struct Base {
  int other[3];
};

struct Range : Base {
  int data[3] = {1, 2, 3};
  constexpr auto begin() const { return data; }
  constexpr auto end() const { return data + 3; }
};

static constexpr Range values{};
static constexpr Range partial{{{7, 8, 9}}, {4, 5}};

void defaultMemberInitializer() {
  int n = 0;
  int *p = nullptr;
  template for (auto x : values) {
    if (x == 1)
      p = &n;
    *p = *p * 10 + x;
  }
  clang_analyzer_eval(n == 123); // expected-warning {{TRUE}}
}

void explicitInitializer() {
  int n = 0;
  template for (auto x : partial)
    n = n * 10 + x;
  clang_analyzer_eval(n == 450); // expected-warning {{TRUE}}
}

// The first two iterations leave identical state at the shared reference
// to __begin. The analyzer must still visit the final iteration.
void unsafeLastIteration() {
  int n = 0;
  int *p = &n;
  template for (auto x : values) {
    if (x == 3)
      p = nullptr;
  }
  *p = 1; // expected-warning {{Dereference of null pointer (loaded from variable 'p')}}
}

void unsafeAfterExpansion() {
  int n = 0;
  int *p = &n;
  template for (auto x : values) {
    if (x == 2)
      p = nullptr;
  }
  *p = 1; // expected-warning {{Dereference of null pointer (loaded from variable 'p')}}
}

struct Mutable {
  mutable int data[3] = {1, 2, 3};
};
static constexpr Mutable m{};

void mutableField() {
  if (m.data[0] != 1)
    clang_analyzer_warnIfReached(); // expected-warning {{REACHABLE}}
}

void readAsBytes() {
  auto bytes = reinterpret_cast<const unsigned char *>(values.data);
  if (bytes[1] != 2)
    clang_analyzer_warnIfReached(); // expected-warning {{REACHABLE}}
}

template <const auto &R> int fold() {
  int n = 0;
  template for (auto x : R) {
    n = 10 * n + x;
  }
  return n;
}

void substitutedRange() {
  clang_analyzer_eval(fold<values>() == 123); // expected-warning {{TRUE}}
}
