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

template <const Range &A> constexpr int capture() {
  int n = 0;
  template for (auto x : A) { n += [&x] { return x; }(); }
  return n;
}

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

// Keep return type deduction independent across uses.
template <int> struct It {
  int i;
  constexpr void operator++() { ++i; }
  constexpr bool operator!=(It y) const { return i != y.i; }
  int operator-(It) const;
  constexpr It operator+(int n) const { return {i + n}; }
  template <class = void> constexpr auto operator*() const { return Element{}; }
};
template <int N> struct TypedRange {
  constexpr It<N> begin() const { return {0}; }
  constexpr It<N> end() const { return {1}; }
};
static constexpr TypedRange<0> typed{};
static constexpr TypedRange<1> alias_range{};
static constexpr TypedRange<2> pointer_range{};
static constexpr TypedRange<3> decltype_range{};
static constexpr TypedRange<4> capture_range{};

template <const TypedRange<0> &A> constexpr int typed_members() {
  int n = 0;
  template for (auto x : A) { n += x.get<3>(); }
  return n;
}

template <const TypedRange<1> &A, const TypedRange<2> &B>
constexpr int indirect_members() {
  int n = 0;
  template for (auto x : A) {
    auto &v = x;
    n += v.get<3>();
    n += static_cast<decltype(x) &>(x).get<2>();
  }
  template for (auto x : B) { n += (&x)->get<4>(); }
  return n;
}

template <const TypedRange<3> &A, const TypedRange<4> &B>
constexpr int decltype_and_capture() {
  int n = 0;
  template for (auto x : A) {
    decltype(&x) p = &x;
    n += p->get<3>();
    auto &alias = x;
    decltype(&alias) q = &alias;
    n += q->get<1>();
  }
  template for (auto x : B) { n += [&x] { return x.get<4>(); }(); }
  return n;
}

template <auto &R> constexpr int members() {
  int n = 0;
  template for (auto x : elements) { n += x.get<3>(); }
  template for (auto x : R) { n += x.template get<4>(); }
  return n;
}
#else
static_assert(capture<range>() == 3);
static_assert(expanded() == 12);
static_assert(delayed<3>() == 312);
static_assert(members<elements>() == 7);
static_assert(typed_members<typed>() == 3);
static_assert(indirect_members<alias_range, pointer_range>() == 9);
static_assert(decltype_and_capture<decltype_range, capture_range>() == 8);
#endif
