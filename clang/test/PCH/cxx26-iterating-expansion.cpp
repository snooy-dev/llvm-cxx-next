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
#else
static_assert(expanded() == 12);
static_assert(delayed<3>() == 312);
#endif
