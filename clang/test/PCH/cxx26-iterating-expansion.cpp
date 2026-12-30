// RUN: %clang_cc1 -std=c++26 -emit-pch -o %t %s
// RUN: %clang_cc1 -std=c++26 -include-pch %t -fsyntax-only %s
// RUN: %clang_cc1 -std=c++26 -fexperimental-new-constant-interpreter -emit-pch -o %t %s
// RUN: %clang_cc1 -std=c++26 -fexperimental-new-constant-interpreter -include-pch %t -fsyntax-only %s

#ifndef HEADER
#define HEADER
struct Range {
  int data[2] = {1, 2};
  constexpr auto begin() const { return data; }
  constexpr auto end() const { return data + 2; }
};
static constexpr Range range{};

constexpr int expanded() {
  int n = 0;
  template for (auto x : range) {
    n = n * 10 + x;
  }
  return n;
}

template <int N> constexpr int delayed() {
  int n = N;
  template for (constexpr auto x : range) {
    n = n * 10 + x;
  }
  return n;
}
struct Element {
  template <int N> constexpr int get() const { return N; }
};
struct Elements {
  Element data[1]{};
  constexpr auto begin() const { return data; }
  constexpr auto end() const { return data + 1; }
};
static constexpr Elements elements{};

struct It {
  int i;
  constexpr void operator++() { ++i; }
  constexpr bool operator!=(It y) const { return i != y.i; }
  int operator-(It) const;
  constexpr It operator+(int n) const { return {i + n}; }
  template <class = void> constexpr auto operator*() const { return Element{}; }
};
struct TypedRange {
  constexpr It begin() const { return {0}; }
  constexpr It end() const { return {1}; }
};
static constexpr TypedRange typed{};

template <const TypedRange &A> constexpr int typed_members() {
  int n = 0;
  template for (auto x : A) { n += x.get<3>(); }
  return n;
}

template <auto &R> constexpr int members() {
  int n = 0;
  template for (auto x : elements) { n += x.get<3>(); }
  template for (auto x : R) { n += x.template get<4>(); }
  return n;
}
#else
static_assert(expanded() == 12);
static_assert(delayed<3>() == 312);
static_assert(members<elements>() == 7);
static_assert(typed_members<typed>() == 3);
#endif
