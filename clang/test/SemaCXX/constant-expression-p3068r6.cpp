// RUN: %clang_cc1 -std=c++26 -fcxx-exceptions -pedantic-errors -verify=expected,cxx26 %s
// RUN: %clang_cc1 -std=c++26 -fcxx-exceptions -pedantic-errors -verify=expected,cxx26 -fexperimental-new-constant-interpreter %s
// RUN: %clang_cc1 -std=c++23 -fcxx-exceptions -pedantic-errors -verify=expected,cxx23 %s
// RUN: %clang_cc1 -std=c++23 -fcxx-exceptions -pedantic-errors -verify=expected,cxx23 -fexperimental-new-constant-interpreter %s

constexpr int f(int x) {
  try {
    if (x)
      throw x; // cxx23-note {{subexpression not valid in a constant expression}}
  } catch (int i) {
    return i;
  }
  return 0;
}
static_assert(f(0) == 0);
static_assert(f(42) == 42);
// cxx23-error@-1 {{static assertion expression is not an integral constant expression}}
// cxx23-note@-2 {{in call to 'f(42)'}}

constexpr int uncaught(int x) {
  try {
    if (x)
      throw x;
    // cxx26-note@-1 {{uncaught exception}}
    // cxx23-note@-2 {{subexpression not valid in a constant expression}}
  } catch (long) {
    return 1;
  }
  return 0;
}
static_assert(uncaught(0) == 0);
static_assert(uncaught(1) == 1);
// expected-error@-1 {{static assertion expression is not an integral constant expression}}
// expected-note@-2 {{in call to 'uncaught(1)'}}

constexpr int by_const_ref(int x) {
  try {
    if (x)
      throw x; // cxx23-note {{subexpression not valid in a constant expression}}
  } catch (const long &) {
    return -1;
  } catch (const int &n) {
    return n;
  } catch (...) {
    return -2;
  }
  return 0;
}
static_assert(by_const_ref(0) == 0);
static_assert(by_const_ref(42) == 42);
// cxx23-error@-1 {{static assertion expression is not an integral constant expression}}
// cxx23-note@-2 {{in call to 'by_const_ref(42)'}}

constexpr int no_active_exception(bool b) {
  if (b)
    throw;
  // cxx26-note@-1 {{rethrow without an active exception}}
  // cxx23-note@-2 {{subexpression not valid in a constant expression}}
  return 0;
}
static_assert(no_active_exception(false) == 0);
static_assert(no_active_exception(true) == 0);
// expected-error@-1 {{static assertion expression is not an integral constant expression}}
// expected-note@-2 {{in call to 'no_active_exception(true)'}}

#if __cplusplus > 202302L
// CWG3059: A runtime handler cannot supply the exception to rethrow.
void runtime_handler() {
  try {
    throw 0;
  } catch (...) {
    constexpr int x = [] {
      // cxx26-error@-1 {{constexpr variable 'x' must be initialized by a constant expression}}
      // cxx26-note@-2 {{in call to}}
      try {
        throw; // cxx26-note {{rethrow without an active exception}}
      } catch (...) {
        return 1;
      }
    }();
  }
}

constexpr int by_ref(int x) {
  try {
    throw x;
  } catch (int &n) {
    ++n;
    return n + x;
  } catch (...) {
    return -1;
  }
}
static_assert(by_ref(20) == 41);

constexpr int unqualified_object(bool b) {
  try {
    if (b)
      throw 1;
    throw 2;
  } catch (const int &n) {
    ++const_cast<int &>(n);
    return n;
  }
}
static_assert(unqualified_object(true) == 2);
static_assert(unqualified_object(false) == 3);

constexpr int reference_lifetime(bool b) {
  int *p = nullptr;
  try {
    if (b)
      throw 1;
    throw 42; // cxx26-note {{temporary created here}}
  } catch (int &n) {
    p = &n;
  }
  return *p; // cxx26-note {{read of object outside its lifetime is not allowed in a constant expression}}
}
static_assert(reference_lifetime(false) == 42);
// cxx26-error@-1 {{static assertion expression is not an integral constant expression}}
// cxx26-note@-2 {{in call to 'reference_lifetime(false)'}}

constexpr int ordered(int x) {
  try {
    throw x++;
  } catch (unsigned) {
    return -1;
  } catch (const int i) {
    return x * 10 + i;
  } catch (...) {
    return -2;
  }
}
static_assert(ordered(3) == 43);

constexpr int nested(bool b) {
  try {
    try {
      if (b)
        throw 1u;
      throw 2;
    } catch (unsigned) {
      throw 3;
    } catch (long) {
      return 4;
    }
  } catch (int i) {
    return i;
  }
}
static_assert(nested(true) == 3);
static_assert(nested(false) == 2);

constexpr int loop() {
  int sum = 0;
  for (int i = 1; i <= 3; ++i) {
    try {
      if (i == 2)
        throw false;
      throw i;
    } catch (int n) {
      sum += ++n;
    } catch (...) {
      continue;
    }
    ++sum;
  }
  return sum;
}
static_assert(loop() == 8);

constexpr unsigned long long wide() {
  try {
    throw ~0ULL;
  } catch (unsigned long long n) {
    return n;
  }
}
static_assert(wide() == ~0ULL);

constexpr int no_promotion() {
  try {
    throw short(42);
  } catch (int) {
    return -1;
  } catch (short) {
    return 42;
  }
}
static_assert(no_promotion() == 42);

constexpr int lifetime() {
  int *p = nullptr;
  try {
    throw 42;
  } catch (int n) { // cxx26-note {{declared here}}
    p = &n;
  }
  return *p; // cxx26-note {{read of object outside its lifetime is not allowed in a constant expression}}
}
static_assert(lifetime() == 42);
// cxx26-error@-1 {{static assertion expression is not an integral constant expression}}
// cxx26-note@-2 {{in call to 'lifetime()'}}

constexpr int invalid_operand(int x) {
  try {
    throw 10 / x; // cxx26-note {{division by zero}}
  } catch (...) {
    return 1;
  }
}
static_assert(invalid_operand(0) == 1);
// cxx26-error@-1 {{static assertion expression is not an integral constant expression}}
// cxx26-note@-2 {{in call to 'invalid_operand(0)'}}

constexpr int rethrow_ref(int x) {
  const int *saved = nullptr;
  try {
    try {
      throw x;
    } catch (int &n) {
      saved = &n;
      ++n;
      throw;
    } catch (...) {
      return -1;
    }
  } catch (long) {
    return -2;
  } catch (const int &n) {
    return saved == &n ? *saved + x : -3;
  } catch (...) {
    return -4;
  }
}
static_assert(rethrow_ref(20) == 41);

constexpr int rethrow_value(int x, bool fresh) {
  try {
    try {
      throw x;
    } catch (int n) {
      ++n;
      if (fresh)
        throw n;
      throw;
    }
  } catch (int n) {
    return n;
  }
}
static_assert(rethrow_value(20, false) == 20);
static_assert(rethrow_value(20, true) == 21);

constexpr int rethrow_any(bool b) {
  try {
    try {
      if (b)
        throw short(1);
      throw 2;
    } catch (...) {
      throw;
    }
  } catch (int n) {
    return n;
  } catch (short n) {
    return n + 10;
  }
}
static_assert(rethrow_any(true) == 11);
static_assert(rethrow_any(false) == 2);

constexpr int nested_rethrow() {
  try {
    try {
      throw 40;
    } catch (int &n) {
      try {
        throw;
      } catch (int &m) {
        ++m;
      }
      try {
        throw 0;
      } catch (...) {
      }
      ++n;
      throw;
    }
  } catch (int n) {
    return n;
  }
}
static_assert(nested_rethrow() == 42);

constexpr int rethrow_lifetime(bool fresh) {
  int *saved = nullptr;
  try {
    try {
      throw 42; // cxx26-note 2 {{temporary created here}}
    } catch (int &n) {
      saved = &n;
      if (fresh)
        throw n;
      throw;
    }
  } catch (int &) {
    if (fresh)
      return *saved; // cxx26-note {{read of object outside its lifetime}}
  }
  return *saved; // cxx26-note {{read of object outside its lifetime}}
}
static_assert(rethrow_lifetime(true) == 42);
// cxx26-error@-1 {{static assertion expression is not an integral constant expression}}
// cxx26-note@-2 {{in call to 'rethrow_lifetime(true)'}}
static_assert(rethrow_lifetime(false) == 42);
// cxx26-error@-1 {{static assertion expression is not an integral constant expression}}
// cxx26-note@-2 {{in call to 'rethrow_lifetime(false)'}}

constexpr int escaping_rethrow(bool b) {
  try {
    try {
      if (b)
        throw 1;
    } catch (int) {
      throw; // cxx26-note {{uncaught exception}}
    }
  } catch (long) {
    return -1;
  }
  return 0;
}
static_assert(escaping_rethrow(true) == 0);
// cxx26-error@-1 {{static assertion expression is not an integral constant expression}}
// cxx26-note@-2 {{in call to 'escaping_rethrow(true)'}}
#endif
