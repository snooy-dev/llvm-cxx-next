// RUN: %clang_cc1 %s -std=c++2c -fsyntax-only -verify=expected,old-interp
// RUN: %clang_cc1 %s -std=c++2c -fsyntax-only -verify=expected,new-interp -fexperimental-new-constant-interpreter

// Test that checks for warnings that should be emitted in expansion statements,
// but which are suppressed if we saw an error (which is why they're in a separate
// file).

#pragma GCC diagnostic warning "-Wunused-variable"
#pragma GCC diagnostic warning "-Wunused-local-typedefs"
void unused() {
  template for (int init_stmt; int expansion_var : {0}) { // expected-warning {{unused variable 'init_stmt'}} expected-warning {{unused variable 'expansion_var'}}
    int unused_var; // expected-warning {{unused variable 'unused_var'}}
    using unused_type = int; // expected-warning {{unused type alias 'unused_type'}}
    typedef int unused_typedef; // expected-warning {{unused typedef 'unused_typedef'}}
  }
}

int return_from_expansion() {
  template for (auto i : {1}) {
    return i;
  }
}

int return_from_empty_expansion() {
  template for (auto i : {}) {
    return i;
  }
} // expected-warning {{non-void function does not return a value}}

#pragma GCC diagnostic warning "-Wuninitialized"
int assign_in_expansion() {
  int value;
  template for (auto i : {1, 2}) {
    value = i;
  }
  return value;
}

void consume(int);

void repeated_use() {
  template for (auto i : {1, 2, 3}) {
    int x; // expected-note {{initialize the variable 'x'}}
    consume(x + i); // expected-warning {{variable 'x' is uninitialized when used here}}
  }
}

void repeated_condition(bool b) {
  template for (auto i : {1, 2}) {
    int x; // expected-note {{initialize the variable 'x'}}
    if (b) // expected-warning {{variable 'x' is used uninitialized whenever 'if' condition is false}} expected-note {{remove the 'if'}}
      x = i;
    consume(x); // expected-note {{uninitialized use occurs here}}
  }
}

void distinct_conditions(bool a, bool b) {
  template for (constexpr int i : {1, 2}) {
    int x; // expected-note 2 {{initialize the variable 'x'}}
    if constexpr (i == 1) {
      if (a) // expected-warning {{variable 'x' is used uninitialized whenever 'if' condition is false}} expected-note {{remove the 'if'}}
        x = 1;
    } else {
      if (b) // expected-warning {{variable 'x' is used uninitialized whenever 'if' condition is false}} expected-note {{remove the 'if'}}
        x = 2;
    }
    consume(x); // expected-note 2 {{uninitialized use occurs here}}
  }
}

void opposite_branches(bool b) {
  template for (constexpr int i : {1, 2}) {
    int x; // expected-note 2 {{initialize the variable 'x'}}
    if (b) { // expected-warning {{variable 'x' is used uninitialized whenever 'if' condition is true}}
      // expected-warning@-1 {{variable 'x' is used uninitialized whenever 'if' condition is false}}
      // expected-note@-2 2 {{remove the 'if'}}
      if constexpr (i == 1)
        x = 1;
    } else {
      if constexpr (i == 2)
        x = 2;
    }
    consume(x); // expected-note 2 {{uninitialized use occurs here}}
  }
}

#pragma GCC diagnostic warning "-Wunreachable-code"
void repeated_unreachable() {
  template for (auto i : {1, 2}) {
    if (i == 1) {
      continue;
      consume(i); // expected-warning {{code will never be executed}}
    }
    continue;
    consume(i); // expected-warning {{code will never be executed}}
  }
}
