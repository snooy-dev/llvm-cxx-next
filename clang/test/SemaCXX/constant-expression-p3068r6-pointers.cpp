// RUN: %clang_cc1 -std=c++26 -fcxx-exceptions -pedantic-errors -verify=expected,cxx26 %s
// RUN: %clang_cc1 -std=c++26 -fcxx-exceptions -pedantic-errors -verify=expected,cxx26 -fexperimental-new-constant-interpreter %s
// RUN: %clang_cc1 -std=c++23 -fcxx-exceptions -pedantic-errors -verify=expected,older %s
// RUN: %clang_cc1 -std=c++23 -fcxx-exceptions -pedantic-errors -verify=expected,older -fexperimental-new-constant-interpreter %s
// RUN: %clang_cc1 -std=c++20 -fcxx-exceptions -pedantic-errors -verify=expected,older %s
// RUN: %clang_cc1 -std=c++20 -fcxx-exceptions -pedantic-errors -verify=expected,older -fexperimental-new-constant-interpreter %s

enum class Code : unsigned char { First, Second };
enum Plain { Zero, One };

constexpr bool match_enum(bool run) {
  if (!run)
    return false;
  try {
    throw Code::First; // older-note {{subexpression not valid in a constant expression}}
  } catch (unsigned char) {
    return false;
  } catch (Plain) {
    return false;
  } catch (const Code &c) {
    return c == Code::First;
  }
}
static_assert(!match_enum(false));
static_assert(match_enum(true));
// older-error@-1 {{static assertion expression is not an integral constant expression}}
// older-note@-2 {{in call to 'match_enum(true)'}}

constexpr bool match_pointer(bool run) {
  int n = 42;
  try {
    if (run)
      throw &n; // older-note {{subexpression not valid in a constant expression}}
  } catch (const int *p) {
    return p == &n && *p == 42;
  }
  return false;
}
static_assert(!match_pointer(false));
static_assert(match_pointer(true));
// older-error@-1 {{static assertion expression is not an integral constant expression}}
// older-note@-2 {{in call to 'match_pointer(true)'}}

using Null = decltype(nullptr);
constexpr bool match_null(bool run) {
  try {
    if (run)
      throw nullptr; // older-note {{subexpression not valid in a constant expression}}
  } catch (Null) {
    return true;
  }
  return false;
}
static_assert(!match_null(false));
static_assert(match_null(true));
// older-error@-1 {{static assertion expression is not an integral constant expression}}
// older-note@-2 {{in call to 'match_null(true)'}}

#if __cplusplus > 202302L
constexpr bool enum_rethrow() {
  try {
    try {
      throw Zero;
    } catch (int) {
      return false;
    } catch (Plain &e) {
      e = One;
      throw;
    }
  } catch (Plain e) {
    return e == One;
  }
}
static_assert(enum_rethrow());

constexpr void raise(int *p) { throw p; }

constexpr bool pointer_rethrow() {
  int a = 1, b = 2;
  int *source = &a;
  int **saved = nullptr;
  try {
    try {
      raise(source);
    } catch (int *&p) {
      saved = &p;
      p = &b;
      throw;
    }
  } catch (int *const &p) {
    return saved == &p && p == &b && source == &a;
  }
  return false;
}
static_assert(pointer_rethrow());

// [except.handle] A conversion cannot bind a non-const reference to a pointer.
constexpr bool qualify() {
  int n = 3;
  const int *const *saved = nullptr;
  try {
    try {
      throw &n;
    } catch (const int *&) {
      return false;
    } catch (const int *const &p) {
      if (*p != 3)
        return false;
      saved = &p;
      throw;
    }
  } catch (int *&p) {
    return saved == &p && p == &n;
  }
}
static_assert(qualify());

constexpr bool void_pointer() {
  const int n = 7;
  try {
    throw &n;
  } catch (int *) {
    return false;
  } catch (void *) {
    return false;
  } catch (const void *p) {
    return p == &n;
  }
}
static_assert(void_pointer());

constexpr bool multilevel() {
  int n = 4;
  int *p = &n;
  try {
    throw &p;
  } catch (const int **) {
    return false;
  } catch (const int *const *q) {
    return **q == 4;
  }
}
static_assert(multilevel());

constexpr bool null_pointer() {
  try {
    try {
      throw nullptr;
    } catch (int *&) {
      return false;
    } catch (int *p) {
      if (p)
        return false;
      throw;
    }
  } catch (Null &n) {
    return n == nullptr;
  }
}
static_assert(null_pointer());

constexpr bool integer_zero() {
  try {
    throw 0;
  } catch (int *) {
    return false;
  } catch (...) {
    return true;
  }
}
static_assert(integer_zero());

constexpr int answer() noexcept { return 42; }
constexpr bool function_pointer() {
  try {
    throw answer;
  } catch (void *) {
    return false;
  } catch (int (*p)()) {
    return p() == 42;
  }
}
static_assert(function_pointer());

struct Item { int n; };

constexpr bool member_pointer(bool null) {
  try {
    if (null)
      throw nullptr;
    throw &Item::n;
  } catch (const int Item::*p) {
    Item item{5};
    return null ? p == nullptr : item.*p == 5;
  }
}
static_assert(member_pointer(false));
static_assert(member_pointer(true));

constexpr int expired_pointee() {
  try {
    int local = 1; // cxx26-note {{declared here}}
    throw &local;
  } catch (int *p) {
    return *p; // cxx26-note {{read of object outside its lifetime is not allowed in a constant expression}}
  }
}
static_assert(expired_pointee() == 1);
// cxx26-error@-1 {{static assertion expression is not an integral constant expression}}
// cxx26-note@-2 {{in call to 'expired_pointee()'}}

constexpr int expired() {
  int n = 1;
  int **saved = nullptr;
  try {
    throw &n; // cxx26-note {{temporary created here}}
  } catch (int *&p) {
    saved = &p;
  }
  return **saved; // cxx26-note {{read of object outside its lifetime is not allowed in a constant expression}}
}
static_assert(expired() == 1);
// cxx26-error@-1 {{static assertion expression is not an integral constant expression}}
// cxx26-note@-2 {{in call to 'expired()'}}

constexpr bool unmatched() {
  try {
    throw Zero; // cxx26-note {{uncaught exception}}
  } catch (int) {
    return true;
  }
}
static_assert(unmatched());
// cxx26-error@-1 {{static assertion expression is not an integral constant expression}}
// cxx26-note@-2 {{in call to 'unmatched()'}}
#endif
