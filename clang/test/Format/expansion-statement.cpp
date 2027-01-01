// RUN: clang-format -style="{BasedOnStyle: LLVM, Standard: c++26, RemoveBracesLLVM: true, RemoveSemicolon: true}" %s > %t.cpp
// RUN: %clang_cc1 -std=c++26 -fsyntax-only %t.cpp
// RUN: clang-format -style="{BasedOnStyle: LLVM, Standard: c++26, RemoveBracesLLVM: true, RemoveSemicolon: true}" --dry-run --Werror %t.cpp

constexpr int sum(bool b) {
  int n = 0;
  if (b) {
    template for (auto i : {1, 2}) {
      n += i;
    };
  } else {
    n = -1;
  }
  return n;
}

static_assert(sum(true) == 3);
static_assert(sum(false) == -1);

struct Range {
  int data[2];
  constexpr const int *begin() const { return data; }
  constexpr const int *end() const { return data + 2; }
};

template <int... Values> constexpr int nested() {
  static constexpr Range range{{2, 3}};
  int result = 0;
  template for (auto x : {Values...,}) {
    template for (int parts[] = {x, 1}; auto &part : parts) {
      template for /*static range*/ (constexpr auto y : range) {
        result += part * y;
      }
    }
  }
  return result;
}

static_assert(nested<1, 2>() == 25);
static_assert(nested<>() == 0);
