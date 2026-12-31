// RUN: %clang_analyze_cc1 -std=c++26 -analyzer-checker=core,debug.ExprInspection -verify %s

void clang_analyzer_eval(bool);

int destructions;

struct Token {
  ~Token() { ++destructions; }
};

struct Tuple {
  template <__SIZE_TYPE__ I> Token get() const { return {}; }
};

namespace std {
template <class> struct tuple_size;
template <> struct tuple_size<Tuple> {
  static constexpr int value = 1;
};
template <__SIZE_TYPE__, class> struct tuple_element;
template <> struct tuple_element<0, Tuple> {
  using type = Token;
};
} // namespace std

void structuredBinding() {
  destructions = 0;
  Tuple t;
  {
    auto &&[x] = t;
    clang_analyzer_eval(destructions == 0); // expected-warning {{TRUE}}
  }
  clang_analyzer_eval(destructions == 1); // expected-warning {{TRUE}}
}

void destructuringExpansion() {
  destructions = 0;
  Tuple t;
  template for (auto &&x : t) {
    clang_analyzer_eval(destructions == 0); // expected-warning {{TRUE}}
  }
  clang_analyzer_eval(destructions == 1); // expected-warning {{TRUE}}
}
