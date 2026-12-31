// RUN: %clang_cc1 -std=c++26 -pedantic-errors -verify %s
// RUN: %clang_cc1 -std=c++26 -pedantic-errors -verify -fexperimental-new-constant-interpreter %s
// RUN: %clang_cc1 -std=c++23 -pedantic-errors -verify=expected,cxx23 %s
// RUN: %clang_cc1 -std=c++23 -pedantic-errors -verify=expected,cxx23 -fexperimental-new-constant-interpreter %s

constexpr int global = 3;

constexpr bool capture_object() {
  constexpr int x = 5;
  return [&x] { return &x; }() == &x;
}
static_assert(capture_object());

constexpr auto scalar_distance() {
  constexpr auto p = &global + 1;
  return p - &global;
}
static_assert(scalar_distance() == 1);

constexpr int read_past() {
  constexpr auto p = &global + 1;
  return *p; // expected-note {{read of dereferenced one-past-the-end pointer is not allowed in a constant expression}}
}
static_assert(read_past() == 3);
// expected-error@-1 {{static assertion expression is not an integral constant expression}}
// expected-note@-2 {{in call to 'read_past()'}}

void local() {
  constexpr const int &g = global;
  static_assert(g == 3);

  constexpr int x = 5; // cxx23-note {{address of non-static constexpr variable 'x' may differ}}
  constexpr const int &r = x;
  // cxx23-error@-1 {{constexpr variable 'r' must be initialized by a constant expression}}
  // cxx23-note@-2 {{reference to 'x' is not a constant expression}}
#if __cplusplus > 202302L
  static_assert(r == 5);
  {
    constexpr const int &nested = r;
    static_assert(&nested == &x);
  }
#endif
}

void storage() {
  constexpr int x = 5; // expected-note 2 {{address of non-static constexpr variable 'x' may differ}}
  static constexpr const int &s = x;
  // expected-error@-1 {{constexpr variable 's' must be initialized by a constant expression}}
  // expected-note@-2 {{reference to 'x' is not a constant expression}}
  thread_local constexpr const int &t = x;
  // expected-error@-1 {{constexpr variable 't' must be initialized by a constant expression}}
  // expected-note@-2 {{reference to 'x' is not a constant expression}}
}

#if __cplusplus > 202302L
void subobjects() {
  struct S { int n; };
  constexpr S obj = {7};
  constexpr const int &member = obj.n;
  static_assert(member == 7);

  constexpr int a[] = {1, 2}; // expected-note {{declared here}}
  constexpr const int &element = a[1];
  static_assert(element == 2);
  constexpr const int &past = *(a + 2);
  // expected-error@-1 {{constexpr variable 'past' must be initialized by a constant expression}}
  // expected-note@-2 {{dereferenced pointer past the end of subobject of 'a' is not a constant expression}}
}

void enclosing_function() {
  constexpr int x = 5; // expected-note {{address of non-static constexpr variable 'x' may differ}}
  constexpr const int &r = x; // expected-note {{declared here}}
  constexpr const int &g = global;
  [&] {
    constexpr const int &bad = x;
    // expected-error@-1 {{constexpr variable 'bad' must be initialized by a constant expression}}
    // expected-note@-2 {{reference to 'x' is not a constant expression}}
    static_assert(r == 5);
    // expected-error@-1 {{static assertion expression is not an integral constant expression}}
    // expected-note@-2 {{read of variable 'r' whose value is not known}}
    static_assert(g == 3);
  }();
}

constexpr int captured() {
  constexpr int x = 5;
  constexpr const int &r = x;
  return [&] { return r; }();
}
static_assert(captured() == 5);

constexpr bool capture_identity() {
  constexpr int x = 5;
  constexpr const int &r = x;
  return [&x, &r] { return &x == &r; }();
}
static_assert(capture_identity());

constexpr const int &identity(const int &x) { return x; }

void escaping() {
  constexpr int x = 5; // expected-note {{address of non-static constexpr variable 'x' may differ}}
  constexpr const int &r = identity(x);
  static_assert(&r == &x);
  static constexpr const int &s = r;
  // expected-error@-1 {{constexpr variable 's' must be initialized by a constant expression}}
  // expected-note@-2 {{reference to 'x' is not a constant expression}}
  constexpr const int &dangling = identity(42);
  // expected-error@-1 {{constexpr variable 'dangling' must be initialized by a constant expression}}
  // expected-note@-2 {{reference to temporary is not a constant expression}}
  // expected-note@-3 {{temporary created here}}
}

constexpr bool distinct_calls(const int *outer = nullptr) {
  constexpr int a[] = {1, 2};
  constexpr const int &r = a[1];
  return outer ? *outer == r && outer != &r : distinct_calls(&r);
}
static_assert(distinct_calls());

constexpr const int &return_reference() {
  constexpr int x = 5; // expected-note {{declared here}}
  constexpr const int &r = x; // expected-note {{binding reference variable 'r' here}}
  return r; // expected-warning {{reference to stack memory associated with local variable 'x' returned}}
}
static_assert(return_reference() == 5);
// expected-error@-1 {{static assertion expression is not an integral constant expression}}
// expected-note@-2 {{read of object outside its lifetime is not allowed in a constant expression}}

constexpr const int *return_address() {
  constexpr int x = 5; // expected-note {{declared here}}
  constexpr const int &r = x; // expected-note {{binding reference variable 'r' here}}
  return &r; // expected-warning {{address of stack memory associated with local variable 'x' returned}}
}
static_assert(*return_address() == 5);
// expected-error@-1 {{static assertion expression is not an integral constant expression}}
// expected-note@-2 {{read of object outside its lifetime is not allowed in a constant expression}}

void statement_expression() {
  constexpr int outer = 5;
  constexpr const int &valid = *__extension__({ &outer; });
  static_assert(valid == 5);
  constexpr const int &invalid = *__extension__({ constexpr int x = 5; &x; });
  // expected-error@-1 {{constexpr variable 'invalid' must be initialized by a constant expression}}
  // expected-note@-2 {{reference to 'x' is not a constant expression}}
  // expected-note@-3 {{address of non-static constexpr variable 'x' may differ}}
}
#endif
