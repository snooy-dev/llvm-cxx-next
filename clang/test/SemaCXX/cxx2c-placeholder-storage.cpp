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
