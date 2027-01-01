// RUN: %clang_analyze_cc1 -std=c++26 -analyzer-checker=core -analyzer-output=text -verify %s
// RUN: %clang_analyze_cc1 -std=c++26 -analyzer-checker=debug.DumpCFG %s 2>&1 | FileCheck %s

// The CFG evaluates just the selected parameter before the load. The cast
// still prints its syntactic operand, including the substituted index.
// CHECK-LABEL: void store<1U,
// CHECK: 1: 42
// CHECK-NEXT: 2: p
// CHECK-NEXT: 3: p...[1U] (ImplicitCastExpr, LValueToRValue, int *)
// CHECK-NEXT: 4: *[B1.3]
template <unsigned I, class... T> void store(T... p) {
  *p...[I] = 42; // expected-warning {{Dereference of null pointer (loaded from variable 'p')}}
                 // expected-note@-1 {{Dereference of null pointer (loaded from variable 'p')}}
}

void bad() {
  int x;
  store<1>(&x, (int *)nullptr); // expected-note {{Passing null pointer value via 2nd parameter 'p'}}
                               // expected-note@-1 {{Calling 'store<1U, int *, int *>'}}
}

void good() {
  int x;
  store<0>(&x, (int *)nullptr);
}

void direct(int *first, int *second) {
  *second = 42; // expected-warning {{Dereference of null pointer (loaded from variable 'second')}}
                // expected-note@-1 {{Dereference of null pointer (loaded from variable 'second')}}
}

void controlBad() {
  int x;
  direct(&x, nullptr); // expected-note {{Passing null pointer value via 2nd parameter 'second'}}
                       // expected-note@-1 {{Calling 'direct'}}
}

void controlGood() {
  int x;
  direct(nullptr, &x);
}

template <unsigned I, class... T> void conditional(bool c, T... p) {
  *(c ? p...[I] : p...[0]) = 42; // expected-warning {{Dereference of null pointer}}
                                // expected-note@-1 {{'c' is true}}
                                // expected-note@-2 {{'?' condition is true}}
                                // expected-note@-3 {{Dereference of null pointer}}
}

void conditionalBad() {
  int x;
  conditional<1>(true, &x, (int *)nullptr); // expected-note {{Passing null pointer value via 3rd parameter 'p'}}
                                           // expected-note@-1 {{Calling 'conditional<1U, int *, int *>'}}
}

void conditionalGood() {
  int x;
  conditional<1>(false, &x, (int *)nullptr);
}
