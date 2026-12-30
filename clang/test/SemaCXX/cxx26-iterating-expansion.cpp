// RUN: %clang_cc1 -std=c++26 -fsyntax-only -fconstexpr-steps=1024 -verify %s
// RUN: %clang_cc1 -std=c++26 -fsyntax-only -fconstexpr-steps=1024 -fexperimental-new-constant-interpreter -verify %s

struct Range {
  int a[2] = {1, 2};
  constexpr auto begin() const { return a; }
  constexpr auto end() const { return a + 2; }
};
static constexpr Range range{};

constexpr int digits() {
  int result = 0;
  template for (auto i : range) {
    result = 10 * result + i;
  }
  return result;
}
static_assert(digits() == 12);

constexpr int init_statement() {
  int result = 0;
  template for (++result; auto i : range) {
    result = result * 10 + i;
  }
  return result;
}
static_assert(init_statement() == 112);

namespace adl {
struct Difference {
  __PTRDIFF_TYPE__ value;
};
struct Sentinel {};
struct Iterator {
  __PTRDIFF_TYPE__ value;
  constexpr void operator++() { ++value; }
  constexpr bool operator!=(Sentinel) const { return value != 5; }
  Difference operator-(Iterator) const;
  constexpr Iterator operator+(Difference d) const { return {value + d.value}; }
  constexpr int operator*() const & { return value; }
  int operator*() const && = delete;
};

struct Range {};
constexpr Iterator begin(const Range &) { return {3}; }
constexpr Sentinel end(const Range &) { return {}; }
static constexpr Range range{};
} // namespace adl

template <auto &R> constexpr int nested() {
  int result = 0;
  template for (constexpr auto i : R) {
    template for (constexpr auto j : range) {
      result = 100 * result + sizeof(char[10 * i + j]);
    }
  }
  return result;
}
static_assert(nested<range>() == 11122122);
static_assert(nested<adl::range>() == 31324142);

// ADL considers the named range, even for a prvalue initializer.
namespace adl {
struct Mutable {};
constexpr auto begin(Mutable &) { return ::range.begin(); }
constexpr auto end(Mutable &) { return ::range.end(); }
constexpr int from_prvalue() {
  int n = 0;
  template for (auto i : Mutable{}) {
    n += i;
  }
  return n;
}
static_assert(from_prvalue() == 3);
} // namespace adl

struct View {
  int length;
  int storage[4096] = {};
  constexpr auto begin() const { return storage; }
  constexpr auto end() const { return storage + length; } // expected-note {{read of non-constexpr variable 'runtime'}}
};
static constexpr View empty{0}, large{4096};
View runtime; // expected-note {{declared here}}

void check_sizes() {
  template for (auto i : empty) {
    static_assert(false, "empty range instantiated its body");
  }
  template for (auto i : runtime) {} // expected-error {{expansion statement size is not a constant expression}} \
                                        expected-note 2 {{in call to}}
  template for (auto i : large) {} // expected-error {{expansion statement size is not a constant expression}} \
                                      expected-note {{constexpr evaluation hit maximum step limit of 1024}} \
                                      expected-note {{use -fconstexpr-steps=}} \
                                      expected-note {{in call to}}
}
