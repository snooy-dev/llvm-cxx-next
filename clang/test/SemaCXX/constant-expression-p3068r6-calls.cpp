// RUN: %clang_cc1 -std=c++26 -fcxx-exceptions -pedantic-errors -verify=expected,cxx26 %s
// RUN: %clang_cc1 -std=c++26 -fcxx-exceptions -pedantic-errors -verify=expected,cxx26 -fexperimental-new-constant-interpreter %s
// RUN: %clang_cc1 -std=c++23 -fcxx-exceptions -pedantic-errors -verify=expected,older %s
// RUN: %clang_cc1 -std=c++23 -fcxx-exceptions -pedantic-errors -verify=expected,older -fexperimental-new-constant-interpreter %s
// RUN: %clang_cc1 -std=c++20 -fcxx-exceptions -pedantic-errors -verify=expected,older %s
// RUN: %clang_cc1 -std=c++20 -fcxx-exceptions -pedantic-errors -verify=expected,older -fexperimental-new-constant-interpreter %s

struct Guard {
  int &trace;
  int digit;
  constexpr ~Guard() { trace = trace * 10 + digit; }
};

constexpr void raise(int x, int &trace) {
  Guard g{trace, 1};
  if (x)
    throw x; // older-note {{subexpression not valid in a constant expression}}
}

constexpr void forward(int x, int &trace) {
  Guard g{trace, 2};
  try {
    raise(x, trace); // older-note {{in call to 'raise(20, trace)'}}
  } catch (long &) {
    trace = -1;
  }
}

constexpr int unwind(int x) {
  int trace = 0;
  const int *saved = nullptr;
  try {
    Guard outer{trace, 5};
    try {
      Guard inner{trace, 3};
      forward(x, trace); // older-note {{in call to 'forward(20, trace)'}}
      trace = trace * 10 + 9;
    } catch (int &n) {
      saved = &n;
      ++n;
      Guard change{n, 7};
      Guard g{trace, 4};
      throw;
    }
  } catch (const int &n) {
    return saved == &n && trace == 12345 ? *saved + x : -1;
  }
  return trace;
}
static_assert(unwind(0) == 12935);
static_assert(unwind(20) == 237);
// older-error@-1 {{static assertion expression is not an integral constant expression}}
// older-note@-2 {{in call to 'unwind(20)'}}

#if __cplusplus > 202302L
constexpr void rethrow() {
  throw; // cxx26-note {{rethrow without an active exception}}
}

// CWG3059: A helper cannot rethrow an exception from a runtime handler.
void runtime_handler() {
  try {
    throw 42;
  } catch (...) {
    constexpr int x = [] {
      // cxx26-error@-1 {{constexpr variable 'x' must be initialized by a constant expression}}
      // cxx26-note@-2 {{in call to}}
      try {
        rethrow(); // cxx26-note {{in call to 'rethrow()'}}
      } catch (...) {
        return 1;
      }
      return 0;
    }();
  }
}

constexpr void relay(int &x, const int *&saved, bool fresh) {
  try {
    throw x; // cxx26-note 2 {{temporary created here}}
  } catch (int &n) {
    saved = &n;
    ++n;
    Guard change{n, 2};
    if (fresh)
      throw n;
    rethrow();
  }
}

constexpr int identity(int x, bool fresh, bool expired) {
  const int *saved = nullptr;
  try {
    relay(x, saved, fresh);
  } catch (const int &n) {
    if (!expired) {
      if (fresh)
        return n;
      return &n == saved ? *saved : -1;
    }
    if (fresh)
      return *saved; // cxx26-note {{read of object outside its lifetime}}
  }
  return *saved; // cxx26-note {{read of object outside its lifetime}}
}
static_assert(identity(3, false, false) == 42);
static_assert(identity(3, true, false) == 4);
static_assert(identity(3, false, true) == 42);
// cxx26-error@-1 {{static assertion expression is not an integral constant expression}}
// cxx26-note@-2 {{in call to 'identity(3, false, true)'}}
static_assert(identity(3, true, true) == 42);
// cxx26-error@-1 {{static assertion expression is not an integral constant expression}}
// cxx26-note@-2 {{in call to 'identity(3, true, true)'}}

constexpr int copy_after_cleanup() {
  int x = 3;
  const int *saved = nullptr;
  try {
    relay(x, saved, false);
  } catch (int n) {
    ++n;
    return *saved == 42 ? n : -1;
  }
  return -2;
}
static_assert(copy_after_cleanup() == 43);

constexpr void again() {
  try {
    rethrow();
  } catch (int &n) {
    ++n;
  }
}

constexpr void raise_same_site(int x) {
  throw x; // cxx26-note {{uncaught exception}}
}

constexpr void nested(int &outer) {
  try {
    raise_same_site(9);
  } catch (int &inner) {
    again();
    if (inner != 10 || &outer == &inner)
      outer = -1;
  }
  again();
  rethrow();
}

constexpr int restore() {
  const int *saved = nullptr;
  try {
    try {
      raise_same_site(41);
    } catch (int &n) {
      saved = &n;
      nested(n);
    }
  } catch (int &n) {
    return saved == &n ? n : -2;
  }
  return -3;
}
static_assert(restore() == 42);

constexpr void dispatch(bool wide) {
  try {
    if (wide)
      throw ~0ULL;
    throw short(42);
  } catch (short n) {
    ++n;
    throw;
  } catch (...) {
    rethrow();
  }
}

constexpr void pass(bool wide) { dispatch(wide); }

constexpr int match(bool wide) {
  try {
    pass(wide);
  } catch (int &) {
    return -1;
  } catch (const short &n) {
    return n;
  } catch (unsigned long long &n) {
    return n == ~0ULL ? 1 : -2;
  } catch (...) {
    return -3;
  }
  return -4;
}
static_assert(match(false) == 42);
static_assert(match(true) == 1);

constexpr void escape(bool b) {
  if (b)
    throw; // cxx26-note {{uncaught exception}}
}

constexpr int unmatched() {
  try {
    try {
      throw 1;
    } catch (...) {
      escape(true); // cxx26-note {{in call to 'escape(true)'}}
    }
  } catch (long &) {
    return 1;
  }
  return 0;
}
static_assert(unmatched() == 1);
// cxx26-error@-1 {{static assertion expression is not an integral constant expression}}
// cxx26-note@-2 {{in call to 'unmatched()'}}

// A cleanup can handle a second exception while the first is in flight.
struct DuringUnwind {
  int &trace;
  constexpr ~DuringUnwind() {
    try {
      raise_same_site(2);
    } catch (int &n) {
      again();
      trace = trace * 10 + n;
    }
  }
};

constexpr void leave(int &trace) {
  DuringUnwind cleanup{trace};
  raise_same_site(40);
  trace = -1;
}

constexpr int cleanup() {
  int trace = 1;
  try {
    leave(trace);
  } catch (int &n) {
    return n + trace;
  }
  return -1;
}
static_assert(cleanup() == 53);

constexpr void barrier() noexcept {
  raise_same_site(1); // cxx26-note {{in call to 'raise_same_site(1)'}}
}

constexpr int blocked() {
  try {
    barrier(); // cxx26-note {{in call to 'barrier()'}}
  } catch (...) {
    return 1;
  }
  return 0;
}
static_assert(blocked() == 1);
// cxx26-error@-1 {{static assertion expression is not an integral constant expression}}
// cxx26-note@-2 {{in call to 'blocked()'}}

// This member call is not a std::allocator allocation.
struct allocator {
  constexpr int allocate() { return 41; }
};

constexpr void throw_result() {
  allocator a;
  throw a.allocate();
}

constexpr int catch_result() {
  try {
    throw_result();
  } catch (int &n) {
    return ++n;
  }
  return -1;
}
static_assert(catch_result() == 42);

constexpr int failed_probe(int d) {
  try {
    throw 2;
  } catch (...) {
    return 1 / d;
  }
}

constexpr int restore_after_probe() {
  try {
    throw 42;
  } catch (...) {
    (void)__builtin_constant_p(failed_probe(0));
    try {
      rethrow();
    } catch (int n) {
      return n;
    }
  }
  return -1;
}
static_assert(restore_after_probe() == 42);
#endif
