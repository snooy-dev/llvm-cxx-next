// RUN: clang-format -style="{BasedOnStyle: LLVM, Standard: c++26}" %s > %t.cpp
// RUN: %clang_cc1 -std=c++26 -pedantic-errors -fsyntax-only %t.cpp
// RUN: clang-format -style="{BasedOnStyle: Google, Standard: c++26}" %s > %t.cpp
// RUN: %clang_cc1 -std=c++26 -pedantic-errors -fsyntax-only %t.cpp

struct Mask {
  constexpr operator bool() const { return false; }
  constexpr void operator&(int *p) const { ++*p; }
};

template <Mask... A> constexpr int test() {
  int n = 0;
  A...[0] & &n;
  return n;
}

static_assert(test<Mask{}>() == 1);
