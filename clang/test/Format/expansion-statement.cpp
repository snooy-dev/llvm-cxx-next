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
