// RUN: %clang_cc1 -std=c++20 -pedantic-errors -verify=expected,pre26 %s
// RUN: %clang_cc1 -std=c++23 -pedantic-errors -verify=expected,pre26 %s
// RUN: %clang_cc1 -std=c++26 -pedantic-errors -verify %s

// CWG 2764, [basic.scope.scope]/5-6
void thread_storage() {
  thread_local int _ = 1; // expected-note {{previous definition is here}}
  thread_local int _ = 2; // expected-error {{redefinition of '_'}}
}

void later_thread_local() {
  int _ = 1;              // expected-note {{previous definition is here}}
  thread_local int _ = 2; // expected-error {{redefinition of '_'}}
}

#define TLS thread_local
template <class T> void thread_storage_template() {
  T _{};     // expected-note {{previous definition is here}}
  TLS T _{}; // expected-error {{redefinition of '_'}}
}
#undef TLS

void later_automatic() {
  thread_local int _ = 1;
  ++_;
  int _ = 2; // pre26-error {{placeholder variables are a C++2c extension}}
}

void bindings() {
  int a[2]{};
  {
    thread_local auto [_, _] = a;
    // expected-error@-1 {{redefinition of '_'}}
    // expected-note@-2 {{previous definition is here}}
  }
  {
    auto [_, x] = a; // expected-note {{previous definition is here}}
    thread_local auto [y, _] = a; // expected-error {{redefinition of '_'}}
  }
  {
    thread_local auto [_, x] = a;
    ++_;
    auto [y, _] = a; // pre26-error {{placeholder variables are a C++2c extension}}
  }
}

void anonymous_members() {
  union { int _; }; // expected-note {{previous declaration is here}}
  _ = 1;
  union { int _; }; // expected-error {{member of anonymous union redeclares '_'}}
}

template <typename T> struct WithUnion {
  union { T _; };
  constexpr T get() const { return _; }
};
static_assert(WithUnion<int>{{42}}.get() == 42);

struct Derived : WithUnion<int> {
  Derived() : decltype(WithUnion<int>{})() {}
};

struct UnionThenField {
  union { int _; }; // expected-note {{candidate found by name lookup}}
  int _; // pre26-error {{placeholder variables are a C++2c extension}}
         // expected-note@-1 {{candidate found by name lookup}}
  UnionThenField() : _(0) {} // expected-error {{reference to '_' is ambiguous}}
};

struct StaticThenField {
  static int _; // expected-note 2{{candidate found by name lookup}}
  int _; // pre26-error {{placeholder variables are a C++2c extension}}
         // expected-note@-1 2{{candidate found by name lookup}}
};
StaticThenField obj{._ = 0}; // expected-error {{reference to '_' is ambiguous}}
int value = obj._; // expected-error {{reference to '_' is ambiguous}}

struct FieldThenStatic {
  int _; // expected-note {{previous definition is here}}
  static int _; // expected-error {{redefinition of '_' as different kind of symbol}}
};

struct EnumeratorThenField {
  enum { _ }; // expected-note {{candidate found by name lookup}}
  int _; // pre26-error {{placeholder variables are a C++2c extension}}
         // expected-note@-1 {{candidate found by name lookup}}
};
int e = EnumeratorThenField{}._; // expected-error {{reference to '_' is ambiguous}}

struct AliasThenField {
  using _ = int; // expected-note {{candidate found by name lookup}}
  int _; // pre26-error {{placeholder variables are a C++2c extension}}
         // expected-note@-1 {{candidate found by name lookup}}
};
AliasThenField a{._ = 0}; // expected-error {{reference to '_' is ambiguous}}

struct FunctionThenField {
  void _(); // expected-note {{candidate found by name lookup}}
  int _; // pre26-error {{placeholder variables are a C++2c extension}}
         // expected-note@-1 {{candidate found by name lookup}}
  FunctionThenField() : _(0) {} // expected-error {{reference to '_' is ambiguous}}
};

struct FieldThenEnumerator {
  int _; // expected-note {{previous definition is here}}
  enum E { _ }; // expected-error {{redefinition of '_'}}
};
struct FieldThenAlias {
  int _; // expected-note {{previous definition is here}}
  using _ = int; // expected-error {{redefinition of '_' as different kind of symbol}}
};
struct FieldThenFunction {
  int _; // expected-note {{previous definition is here}}
  void _(); // expected-error {{redefinition of '_' as different kind of symbol}}
};

struct TagThenField {
  struct _ {};
  enum class Scoped { _ };
  int _;
};
static_assert(TagThenField{._ = 42}._ == 42);

struct InvalidField {
  enum { _ };
  void _; // expected-error {{field has incomplete type 'void'}}
};

// CWG 3005 excludes the parameter itself. The body introduces a block scope.
constexpr int parameter_then_local(int _) {
  int first = _;
  int _ = 2; // pre26-error {{placeholder variables are a C++2c extension}}
  return first + _;
}
static_assert(parameter_then_local(40) == 42);

constexpr int parameter_then_binding(int _) {
  int arr[]{42};
  auto [_] = arr; // pre26-error {{placeholder variables are a C++2c extension}}
  return _;
}
static_assert(parameter_then_binding(0) == 42);

void parameter_then_static(int _) { // expected-note {{previous definition is here}}
  static int _; // expected-error {{redefinition of '_'}}
}

void parameter_then_two_locals(int _) {
  int _; // pre26-error {{placeholder variables are a C++2c extension}}
         // expected-note@-1 {{placeholder declared here}}
  int _; // pre26-error {{placeholder variables are a C++2c extension}}
         // expected-note@-1 {{placeholder declared here}}
  (void)_; // expected-error {{ambiguous reference to placeholder '_'}}
}
