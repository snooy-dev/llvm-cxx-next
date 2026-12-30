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

struct TuplePair {
  int x, y;
  int order = 0;

  template <__SIZE_TYPE__ I> int &get() {
    order = 10 * order + I + 1;
    return I == 0 ? x : y;
  }
};

namespace std {
template <class> struct tuple_size;
template <> struct tuple_size<TuplePair> {
  static constexpr __SIZE_TYPE__ value = 2;
};
template <__SIZE_TYPE__, class> struct tuple_element;
template <__SIZE_TYPE__ I> struct tuple_element<I, TuplePair> {
  using type = int;
};
} // namespace std

template <class T> int indexed(T &p) {
  auto &[...members] = p;
  return members...[1];
}

template <class T> int ordinary(T &p) {
  auto &[a, b] = p;
  return b;
}

void tupleBindingPack() {
  TuplePair p{4, 7};
  clang_analyzer_eval(indexed(p) == 7); // expected-warning {{TRUE}}
  clang_analyzer_eval(p.order == 12);   // expected-warning {{TRUE}}
}

void tupleBindingControl() {
  TuplePair p{4, 7};
  clang_analyzer_eval(ordinary(p) == 7); // expected-warning {{TRUE}}
  clang_analyzer_eval(p.order == 12);    // expected-warning {{TRUE}}
}
