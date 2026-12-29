// RUN: %clang_analyze_cc1 -std=c++26 -analyzer-checker=core,debug.ExprInspection -verify %s

void clang_analyzer_eval(bool);

template <class... T> void select(T... p) {
  *p...[1] = 1; // expected-warning {{Dereference of null pointer}}
}

void direct(int *p) {
  *p = 1; // expected-warning {{Dereference of null pointer}}
}

void bad() {
  int x;
  select(&x, (int *)nullptr);
}

void controlBad() {
  direct(nullptr);
}

void good() {
  int x = 0;
  select((int *)nullptr, &x);
  clang_analyzer_eval(x == 1); // expected-warning {{TRUE}}
}

void controlGood() {
  int x = 0;
  direct(&x);
  clang_analyzer_eval(x == 1); // expected-warning {{TRUE}}
}

void set(int &x) { x = 42; }

template <class... T> void setFirst(T &...args) {
  set(args...[0]);
}

void referencePack() {
  int x = 0, y = 1;
  setFirst(x, y);
  clang_analyzer_eval(x == 42); // expected-warning {{TRUE}}
  clang_analyzer_eval(y == 1);  // expected-warning {{TRUE}}
}

template <int I, int... N> int at() {
  return N...[I];
}

void constantPack() {
  clang_analyzer_eval(at<1, 10, 20>() == 20); // expected-warning {{TRUE}}
}

template <class T> int second(const T &value) {
  auto &[...members] = value;
  return members...[1];
}

void bindingPack() {
  struct Pair {
    int x, y;
  };
  Pair p{11, 12};
  clang_analyzer_eval(second(p) == 12); // expected-warning {{TRUE}}
}
