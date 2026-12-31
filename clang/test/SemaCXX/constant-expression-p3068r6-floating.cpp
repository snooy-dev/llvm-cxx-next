// RUN: %clang_cc1 -std=c++26 -fcxx-exceptions -pedantic-errors -verify=expected,cxx26 %s
// RUN: %clang_cc1 -std=c++26 -fcxx-exceptions -pedantic-errors -verify=expected,cxx26 -fexperimental-new-constant-interpreter %s
// RUN: %clang_cc1 -std=c++23 -fcxx-exceptions -pedantic-errors -verify=expected,older %s
// RUN: %clang_cc1 -std=c++23 -fcxx-exceptions -pedantic-errors -verify=expected,older -fexperimental-new-constant-interpreter %s
// RUN: %clang_cc1 -std=c++20 -fcxx-exceptions -pedantic-errors -verify=expected,older %s
// RUN: %clang_cc1 -std=c++20 -fcxx-exceptions -pedantic-errors -verify=expected,older -fexperimental-new-constant-interpreter %s

constexpr int match(bool run) {
  if (!run)
    return 0;
  try {
    throw 1.25f; // older-note {{subexpression not valid in a constant expression}}
  } catch (int) {
    return 1;
  } catch (double) {
    return 2;
  } catch (const float f) {
    return f == 1.25f ? 3 : 4;
  } catch (...) {
    return 5;
  }
}
static_assert(match(false) == 0);
static_assert(match(true) == 3);
// older-error@-1 {{static assertion expression is not an integral constant expression}}
// older-note@-2 {{in call to 'match(true)'}}

#if __cplusplus > 202302L
// Even on targets with identical representations, these are distinct types.
constexpr bool distinguish(long double x) {
  try {
    throw x;
  } catch (double) {
    return false;
  } catch (const long double &v) {
    return v == x;
  }
}
static_assert(distinguish(1.25L));
static_assert(distinguish(1.0L + __LDBL_EPSILON__));

constexpr bool fallback() {
  try {
    throw 3.5;
  } catch (long double &) {
    return false;
  } catch (...) {
    return true;
  }
}
static_assert(fallback());

struct Adjust {
  double &value;
  constexpr ~Adjust() { value += 0.25; }
};

constexpr void relay(const double &source, const double *&saved, bool fresh) {
  try {
    throw source;
  } catch (double &v) {
    saved = &v;
    v += 0.5;
    Adjust cleanup{v};
    if (fresh)
      throw v;
    throw;
  }
}

constexpr bool identity(bool fresh) {
  const double *saved = nullptr;
  double x = 1.5;
  try {
    relay(x, saved, fresh);
  } catch (const double &v) {
    if (x != 1.5)
      return false;
    // A fresh throw copies before cleanup. Only a rethrow sees the change.
    return fresh ? v == 2.0 : saved == &v && *saved == 2.25;
  }
  return false;
}
static_assert(identity(false));
static_assert(identity(true));

constexpr float by_value() {
  try {
    try {
      throw 1.5f;
    } catch (float f) {
      f += 1.0f;
      if (f == 2.5f)
        throw;
      return f;
    }
  } catch (float f) {
    return f;
  }
}
static_assert(by_value() == 1.5f);

constexpr double expired() {
  const double *saved = nullptr;
  try {
    throw 1.5; // cxx26-note {{temporary created here}}
  } catch (const double &v) {
    saved = &v;
  }
  return *saved; // cxx26-note {{read of object outside its lifetime is not allowed in a constant expression}}
}
static_assert(expired() == 1.5);
// cxx26-error@-1 {{static assertion expression is not an integral constant expression}}
// cxx26-note@-2 {{in call to 'expired()'}}

constexpr bool unmatched() {
  try {
    throw 1.0f; // cxx26-note {{uncaught exception}}
  } catch (double) {
    return true;
  }
}
static_assert(unmatched());
// cxx26-error@-1 {{static assertion expression is not an integral constant expression}}
// cxx26-note@-2 {{in call to 'unmatched()'}}
#endif
