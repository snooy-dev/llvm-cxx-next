// RUN: %clang_cc1 -std=c++26 -fcxx-exceptions -pedantic-errors -verify %s
// RUN: %clang_cc1 -std=c++26 -fcxx-exceptions -pedantic-errors -verify -fexperimental-new-constant-interpreter %s

constexpr void *operator new(__SIZE_TYPE__, void *p) noexcept { return p; }

enum class Code { Ok };
struct Item { int n; };
using Member = int Item::*;
using Null = decltype(nullptr);

template <class T, class U = T>
constexpr bool copy_exception(bool rebuild = false) {
  try {
    throw T{}; // expected-note 6 {{temporary created here}}
  } catch (T &x) {
    x.~T();
    if (rebuild)
      new (&x) T{};
    try {
      throw;
    } catch (U p) { // expected-note 6 {{read of object outside its lifetime is not allowed in a constant expression}}
      if constexpr (__is_same(T, Null)) {
        if (p != nullptr)
          return false;
      } else {
        // Replacing the parameter must not hide the read on entry.
        new (&p) U{};
      }
    }
    if (!rebuild)
      new (&x) T{};
    return true;
  }
}

static_assert(copy_exception<int>());
// expected-error@-1 {{static assertion expression is not an integral constant expression}}
// expected-note@-2 {{in call to 'copy_exception<}}
static_assert(copy_exception<double>());
// expected-error@-1 {{static assertion expression is not an integral constant expression}}
// expected-note@-2 {{in call to 'copy_exception<}}
static_assert(copy_exception<Code>());
// expected-error@-1 {{static assertion expression is not an integral constant expression}}
// expected-note@-2 {{in call to 'copy_exception<}}
static_assert(copy_exception<int *>());
// expected-error@-1 {{static assertion expression is not an integral constant expression}}
// expected-note@-2 {{in call to 'copy_exception<}}
static_assert(copy_exception<int *, void *>());
// expected-error@-1 {{static assertion expression is not an integral constant expression}}
// expected-note@-2 {{in call to 'copy_exception<}}
static_assert(copy_exception<Member>());
// expected-error@-1 {{static assertion expression is not an integral constant expression}}
// expected-note@-2 {{in call to 'copy_exception<}}

static_assert(copy_exception<int *>(true));
static_assert(copy_exception<Code>(true));

// [conv.lval] A nullptr_t glvalue yields a null pointer constant without
// accessing the object. This does not apply to a pointer whose value is null.
static_assert(copy_exception<Null>());
static_assert(copy_exception<Null, int *>());
static_assert(copy_exception<Null, Member>());
