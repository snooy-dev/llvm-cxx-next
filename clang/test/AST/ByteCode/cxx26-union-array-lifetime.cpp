// RUN: %clang_cc1 -std=c++23 -verify=pre26,ref23 %s
// RUN: %clang_cc1 -std=c++23 -fexperimental-new-constant-interpreter -verify=pre26,new23 %s
// RUN: %clang_cc1 -std=c++26 -verify=cxx26,ref26 %s
// RUN: %clang_cc1 -std=c++26 -fexperimental-new-constant-interpreter -verify=cxx26,new26 %s

using I = int;
struct S {
  union { int a[2]; }; // ref23-note {{subobject declared here}}
  constexpr S(bool end = true) : a{1, 2} {
    if (end)
      a[1].~I(); // new23-note {{cannot modify an object that is visible outside that expression}}
  }
};
constexpr S full(false);
static_assert(full.a[1] == 2);
constexpr S s; // pre26-error {{constexpr variable 's' must be initialized by a constant expression}} \
               // ref23-note {{subobject 'a' is not initialized}} \
               // new23-note {{in call to 'S(true)'}}

#if __cplusplus > 202302L
// C++26 [intro.object]: inactive union elemental subobjects contribute
// neither constituent values nor constituent references.
static_assert(s.a[0] == 1);
static_assert(__builtin_is_within_lifetime(&s.a[0]));
static_assert(!__builtin_is_within_lifetime(&s.a[1]));

struct Nested {
  union { int a[2][2]; };
  constexpr Nested() : a{{1, 2}, {3, 4}} { a[0][1].~I(); }
};
constexpr Nested nested;
static_assert(nested.a[0][0] == 1 && nested.a[1][1] == 4);

struct Ordinary {
  int a[2]; // cxx26-note {{subobject declared here}}
  constexpr Ordinary() : a{1, 2} { a[1].~I(); }
};
constexpr Ordinary ordinary; // cxx26-error {{constexpr variable 'ordinary' must be initialized by a constant expression}} \
                             // cxx26-note {{subobject 'a' is not initialized}}
#endif
