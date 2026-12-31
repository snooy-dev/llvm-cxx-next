// RUN: %clang_cc1 -std=c++26 -pedantic-errors -verify=expected,ref %s
// RUN: %clang_cc1 -std=c++26 -pedantic-errors -verify=expected,bc -fexperimental-new-constant-interpreter %s
// RUN: %clang_cc1 -std=c++23 -pedantic-errors -verify=pre26,cxx23 %s
// RUN: %clang_cc1 -std=c++23 -pedantic-errors -verify=pre26,cxx23 -fexperimental-new-constant-interpreter %s
// RUN: %clang_cc1 -std=c++20 -pedantic-errors -verify=pre26,cxx20 %s
// RUN: %clang_cc1 -std=c++20 -pedantic-errors -verify=pre26,cxx20 -fexperimental-new-constant-interpreter %s

void aliases() {
  constexpr int x = 5; // pre26-note {{address of non-static constexpr variable 'x' may differ}}
  const int &alias = x; // pre26-note {{declared here}}
  constexpr const int &r = alias;
  // pre26-error@-1 {{constexpr variable 'r' must be initialized by a constant expression}}
  // cxx23-note@-2 {{reference to 'alias' is not a constant expression}}
  // cxx20-note@-3 {{initializer of 'alias' is not a constant expression}}
  constexpr const int *p = &x;
  // pre26-error@-1 {{constexpr variable 'p' must be initialized by a constant expression}}
  // pre26-note@-2 {{pointer to 'x' is not a constant expression}}
#if __cplusplus > 202302L
  static_assert(&r == &x && &alias == p && r == 5);
  {
    constexpr const int &nested = *p;
    static_assert(&nested == &alias);
  }
#endif
}

#if __cplusplus > 202302L
constexpr bool automatic(int n) {
  int a[] = {1, 2};
  int &alias = a[1];
  constexpr int &r = alias;
  constexpr int *p = &r;
  constexpr int *end = a + 2;
  constexpr int *q = &n;
  static_assert(p == a + 1 && end - p == 1 && q == &n);
  constexpr int &last = end[-1];
  static_assert(&last == p && end + (-1) == p);
  ++*q;
  r += n;
  return [&] { return p == &alias && *p == 6 && *q == 4; }();
}
static_assert(automatic(3));

constexpr bool distinct_calls(int n, const int *previous = nullptr) {
  const int value = n;
  constexpr auto here = &value;
  const int &alias = *here;
  constexpr auto &r = alias;
  static_assert(&r == &value);
  return here != previous && r == n && (!n || distinct_calls(n - 1, here));
}
static_assert(distinct_calls(2));

void targets() {
  const int n = 7;
  constexpr auto pn = &n;
  const int &alias = n;
  static_assert(*pn == 7 && &alias == pn);

  int x;
  constexpr int &r = x;
  constexpr int *past = &x + 1;
  constexpr int &back = *(past - 1);
  static_assert(past - &r == 1 && &back == &x);
  constexpr int &indexed = past[-1];
  static_assert(&indexed == &x);
  static_assert(requires(int n) { requires &r == &x; });

  struct S { int a, b; } s;
  constexpr auto p = &s.b;
  constexpr auto &q = p;
  static_assert(q == &s.b);
  static int sx;
  thread_local constexpr auto sp = &sx;
  static_assert(sp == &sx);
}

constexpr bool whole_array() {
  constexpr int a[] = {1, 2};
  constexpr auto p = &a + 1;
  static_assert(p - &a == 1 && p != &a);
  constexpr auto &r = p[-1];
  static_assert(&r == &a && r[1] == 2);
  return p - &a == 1 && &p[-1] == &a;
}
static_assert(whole_array());

constexpr bool array_rows() {
  int a[2][3]{};
  constexpr auto whole = &a + 1;
  constexpr auto rows = a + 2;
  static_assert(whole - &a == 1 && rows - a == 2);
  static_assert(&whole[-1] == &a && &rows[-1] == &a[1]);
  rows[-1][2] = 6;
  return whole[-1][1][2] == 6;
}
static_assert(array_rows());

void array_bounds() {
  int a[2]; // expected-note {{declared here}}
  constexpr auto p = &a + 1;
  constexpr auto &r = p[-1];
  static_assert(&r == &a && &*(p - 1) == &a);
  constexpr auto &bad = (&a)[1];
  // expected-error@-1 {{constexpr variable 'bad' must be initialized by a constant expression}}
  // expected-note@-2 {{dereferenced pointer past the end of 'a' is not a constant expression}}
  constexpr auto subobject = &p[0][0];
  // expected-error@-1 {{constexpr variable 'subobject' must be initialized by a constant expression}}
  // expected-note@-2 {{cannot access array element of pointer past the end of object}}
  constexpr auto beyond = &(&a)[2];
  // expected-error@-1 {{constexpr variable 'beyond' must be initialized by a constant expression}}
  // expected-note@-2 {{cannot refer to element 2 of non-array object in a constant expression}}

  static constexpr int s[] = {1, 2}; // expected-note {{declared here}}
  constexpr auto end = &s + 1;
  static_assert(end - &s == 1 && &end[-1] == &s);
  constexpr auto &invalid = *end;
  // expected-error@-1 {{constexpr variable 'invalid' must be initialized by a constant expression}}
  // expected-note@-2 {{dereferenced pointer past the end of 's' is not a constant expression}}
}

void invalid(int n, int &arg) { // expected-note {{declared here}} bc-note {{declared here}}
  int x = 5; // expected-note 3 {{declared here}}
  constexpr int *p = &x;
  static_assert(*p == 5);
  // expected-error@-1 {{static assertion expression is not an integral constant expression}}
  // expected-note@-2 {{read of non-const variable 'x' is not allowed in a constant expression}}
  static constexpr int *s = p;
  // expected-error@-1 {{constexpr variable 's' must be initialized by a constant expression}}
  // expected-note@-2 {{pointer to 'x' is not a constant expression}}
  thread_local constexpr int *t = &x;
  // expected-error@-1 {{constexpr variable 't' must be initialized by a constant expression}}
  // expected-note@-2 {{pointer to 'x' is not a constant expression}}
  thread_local int tx;
  constexpr int *pt = &tx; // expected-error {{constexpr variable 'pt' must be initialized by a constant expression}}
  constexpr int &rt = tx; // expected-error {{constexpr variable 'rt' must be initialized by a constant expression}}
  constexpr int &unknown = arg;
  // expected-error@-1 {{constexpr variable 'unknown' must be initialized by a constant expression}}
  // expected-note@-2 {{reference to 'arg' is not a constant expression}}
  int &choice = n ? n : x; // ref-note {{declared here}} bc-note {{function parameter 'n' with unknown value}}
  constexpr int &bad = choice;
  // expected-error@-1 {{constexpr variable 'bad' must be initialized by a constant expression}}
  // ref-note@-2 {{reference to 'choice' is not a constant expression}}
  int *const ordinary = &x; // expected-note {{declared here}}
  constexpr int *copy = ordinary;
  // expected-error@-1 {{constexpr variable 'copy' must be initialized by a constant expression}}
  // ref-note@-2 {{read of non-constexpr variable 'ordinary' is not allowed}}
  // bc-note@-3 {{initializer of 'ordinary' is not a constant expression}}
}

void scopes() {
  int x = 5; // expected-note {{declared here}}
  int &alias = x; // expected-note {{declared here}}
  constexpr int *p = &x; // expected-note {{declared here}} expected-note 2 {{'p' declared here}}
  [&] {
    constexpr auto q = &x;
    // expected-error@-1 {{constexpr variable 'q' must be initialized by a constant expression}}
    // expected-note@-2 {{pointer to 'x' is not a constant expression}}
    constexpr int &r = alias;
    // expected-error@-1 {{constexpr variable 'r' must be initialized by a constant expression}}
    // expected-note@-2 {{reference to 'alias' is not a constant expression}}
    static_assert(p != nullptr);
    // expected-error@-1 {{static assertion expression is not an integral constant expression}}
    // expected-note@-2 {{read of variable 'p' whose value is not known}}
  }();
  [] { return *p; }();
  // expected-error@-1 {{variable 'p' cannot be implicitly captured}}
  // expected-note@-2 {{lambda expression begins here}}
  // expected-note@-3 {{capture 'p' by value}}
  // expected-note@-4 {{capture 'p' by reference}}
  // expected-note@-5 {{default capture by value}}
  // expected-note@-6 {{default capture by reference}}
  struct Local {
    static_assert(p != nullptr); // expected-error {{reference to local variable 'p' declared in enclosing function}}
  };
}

constexpr int *escaped() {
  int x = 1; // expected-note {{declared here}}
  constexpr int *p = &x; // expected-note {{via initialization of variable 'p' here}}
  return p; // expected-warning {{address of stack memory associated with local variable 'x' returned}}
}
constexpr auto dangling = escaped();
// expected-error@-1 {{constexpr variable 'dangling' must be initialized by a constant expression}}
// expected-note@-2 {{pointer to 'x' is not a constant expression}}
#endif
