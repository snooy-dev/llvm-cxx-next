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

// Instantiating the class fixes the pack but leaves the index dependent.
template <class... T> struct Elements {
  template <unsigned I> static T...[I] &get(T &...p) {
    return p...[I];
  }

  template <unsigned I> static int load(T...[I] p) {
    return *p; // expected-warning {{Dereference of null pointer (loaded from variable 'p')}}
  }
};

void selectedTypeBad() {
  Elements<long, int *>::load<1>(nullptr);
}

void selectedTypeGood() {
  int x = 5;
  clang_analyzer_eval(Elements<int *, long>::load<0>(&x) == 5); // expected-warning {{TRUE}}
}

void selectedReference() {
  int x = 0;
  int *p = nullptr;
  using E = Elements<int, int *>;
  E::get<1>(x, p) = &x;
  clang_analyzer_eval(p == &x); // expected-warning {{TRUE}}
  *p = 42;
  clang_analyzer_eval(E::get<0>(x, p) == 42); // expected-warning {{TRUE}}
}

template <class... T> auto last(T... p) {
  return p...[sizeof...(p) - 1];
}

void symbolic(int *a, int *b) {
  if (a == b)
    return;
  int *p = last(a, b);
  clang_analyzer_eval(p == b); // expected-warning {{TRUE}}
  clang_analyzer_eval(p != a); // expected-warning {{TRUE}}
}

template <unsigned I, int &...R> void write() {
  R...[I] = 42;
}

int first, secondValue;
void referenceArguments() {
  first = secondValue = 0;
  write<1, first, secondValue>();
  clang_analyzer_eval(first == 0);        // expected-warning {{TRUE}}
  clang_analyzer_eval(secondValue == 42); // expected-warning {{TRUE}}
}

template <unsigned I, class... T> void put(bool c, T &...p) {
  (c ? p...[I] : p...[0]) = 9;
}

void conditionalWrite() {
  int a = 1, b = 2;
  put<1>(true, a, b);
  clang_analyzer_eval(a == 1 && b == 9); // expected-warning {{TRUE}}
  b = 2;
  put<1>(false, a, b);
  clang_analyzer_eval(a == 9 && b == 2); // expected-warning {{TRUE}}
}

template <unsigned I, class... T> int &pick(bool c, T &...p) {
  return c ? p...[I] : (p...[0]);
}

void conditionalReference(bool c) {
  int a = 1, b = 2;
  pick<1>(c, a, b) = 9;
  if (c)
    clang_analyzer_eval(a == 1 && b == 9); // expected-warning {{TRUE}}
  else
    clang_analyzer_eval(a == 9 && b == 2); // expected-warning {{TRUE}}
}
