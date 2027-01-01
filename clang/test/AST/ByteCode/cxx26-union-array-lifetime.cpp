// RUN: %clang_cc1 -std=c++23 -verify=pre26,ref23 %s
// RUN: %clang_cc1 -std=c++23 -fexperimental-new-constant-interpreter -verify=pre26,new23 %s
// RUN: %clang_cc1 -std=c++26 -verify=cxx26,ref26 %s
// RUN: %clang_cc1 -std=c++26 -fexperimental-new-constant-interpreter -verify=cxx26,new26 %s

using I = int;
struct S {
  union { int a[2]; }; // ref23-note {{subobject declared here}}
  constexpr S(bool end = true, int last = 2) : a{1, last} {
    if (end)
      a[1].~I(); // new23-note {{cannot modify an object that is visible outside that expression}}
  }
};
constexpr S full(false);
static_assert(full.a[1] == 2);
constexpr S s; // pre26-error {{constexpr variable 's' must be initialized by a constant expression}} \
               // ref23-note {{subobject 'a' is not initialized}} \
               // new23-note {{in call to 'S(true, 2)'}} \
               // cxx26-note {{declared here}}

#if __cplusplus > 202302L
// C++26 [intro.object]: inactive union elemental subobjects contribute
// neither constituent values nor constituent references.
static_assert(s.a[0] == 1);
static_assert(__builtin_is_within_lifetime(&s.a[0]));
static_assert(!__builtin_is_within_lifetime(&s.a[1]));
static_assert(s.a[1] == 2); // cxx26-error {{static assertion expression is not an integral constant expression}} \
                            // cxx26-note {{read of object outside its lifetime}}

constexpr S copy = s;
static_assert(copy.a[0] == 1);
static_assert(!__builtin_is_within_lifetime(&copy.a[1]));
static_assert([]() consteval {
  S dst(false);
  dst = s;
  if (__builtin_is_within_lifetime(&dst.a[1]))
    return false;
  dst = full;
  return __builtin_is_within_lifetime(&dst.a[1]) && dst.a[1] == 2;
}());

// [temp.type] Corresponding inactive elements compare equal regardless of
// their old value. Reconstruct the same state in the parameter object.
template <S Value> struct Tag {
  static constexpr bool live = __builtin_is_within_lifetime(&Value.a[1]);
  static_assert(Value.a[0] == 1);
};
static_assert(__is_same(Tag<s>, Tag<S(true, 3)>));
static_assert(!__is_same(Tag<s>, Tag<full>));
static_assert(!Tag<s>::live && Tag<full>::live);

void *operator new(__SIZE_TYPE__, void *) noexcept;
struct Restart {
  union { int a[2]; }; // cxx26-note 3 {{subobject declared here}}
  constexpr Restart(bool init) : a{1, 2} {
    a[1].~I();
    if (init)
      new (&a[1]) int(42);
    else
      new (&a[1]) int;
  }
};
constexpr Restart replaced(true);
static_assert(replaced.a[1] == 42);
constexpr Restart indeterminate(false); // cxx26-error {{constexpr variable 'indeterminate' must be initialized by a constant expression}} \
                                        // cxx26-note {{subobject 'a' is not initialized}}

// A replacement without an initializer is alive. Copying the union must
// not restore the value from before its lifetime began.
constexpr Restart transfer(bool assign, bool init) {
  Restart src(init);
  if (assign) {
    Restart dst(true);
    dst = src; // ref26-note {{subobject 'a' is not initialized}} \
               // ref26-note {{in call to 'dst.operator=(src)'}}
    return dst;
  }
  return src; // ref26-note {{subobject 'a' is not initialized}} \
              // ref26-note {{in call to 'Restart(src)'}}
}
constexpr Restart badCopy = transfer(false, false); // cxx26-error {{constexpr variable 'badCopy' must be initialized by a constant expression}} \
                                                    // ref26-note {{in call to 'transfer(false, false)'}} \
                                                    // new26-note {{subobject 'a' is not initialized}}
constexpr Restart badAssign = transfer(true, false); // cxx26-error {{constexpr variable 'badAssign' must be initialized by a constant expression}} \
                                                     // ref26-note {{in call to 'transfer(true, false)'}} \
                                                     // new26-note {{subobject 'a' is not initialized}}
static_assert(transfer(false, true).a[1] == 42);
static_assert(transfer(true, true).a[1] == 42);

struct Nested {
  union { int a[2][2]; };
  constexpr Nested() : a{{1, 2}, {3, 4}} { a[0][1].~I(); }
};
constexpr Nested nested;
static_assert(nested.a[0][0] == 1 && nested.a[1][1] == 4);
static_assert(!__builtin_is_within_lifetime(&nested.a[0][1]));
constexpr Nested nestedCopy = nested;
static_assert(!__builtin_is_within_lifetime(&nestedCopy.a[0][1]));
static_assert(nestedCopy.a[1][1] == 4);

struct Item { int i; };
struct Records {
  union {
    Item a[2];
    Item other[2];
  };
  constexpr Records(bool end = true) : a{{1}, {2}} {
    if (end)
      a[1].~Item();
  }
  constexpr Records(Item item) : other{item, item} {}
};
constexpr Records allRecords(false);
static_assert(__builtin_is_within_lifetime(&allRecords.a[1]));
static_assert(!__builtin_is_within_lifetime(&allRecords.other[1]));
constexpr Records records;
static_assert(records.a[0].i == 1);
static_assert(__builtin_is_within_lifetime(&records.a[0]));
static_assert(__builtin_is_within_lifetime(&records.a[0].i));
static_assert(!__builtin_is_within_lifetime(&records.a[1]));
static_assert(!__builtin_is_within_lifetime(&records.a[1].i));
constexpr Records recordCopy = records;
static_assert(__builtin_is_within_lifetime(&recordCopy.a[0]));
static_assert(!__builtin_is_within_lifetime(&recordCopy.a[1]));
static_assert(!__builtin_is_within_lifetime(&recordCopy.a[1].i));
static_assert([]() consteval {
  Records src(false);
  src.a[0].~Item();
  Records dst(Item{3});
  dst = src;
  // Copying the second element must not restart the first one.
  return !__builtin_is_within_lifetime(&dst.a[0]) &&
         !__builtin_is_within_lifetime(&dst.a[0].i) &&
         __builtin_is_within_lifetime(&dst.a[1]) &&
         !__builtin_is_within_lifetime(&dst.other[1].i);
}());

using P = int *;
struct Pointers {
  union { P a[2]; };
  constexpr Pointers(bool end = true) : a{} {
    int local = 42; // cxx26-note {{declared here}}
    a[1] = &local;
    if (end)
      a[1].~P();
    a[0] = nullptr;
  }
};
constexpr Pointers ptrs;
static_assert(ptrs.a[0] == nullptr);
static_assert(!__builtin_is_within_lifetime(&ptrs.a[1]));
constexpr Pointers dangling(false); // cxx26-error {{constexpr variable 'dangling' must be initialized by a constant expression}} \
                                    // cxx26-note {{pointer to 'local' is not a constant expression}}

struct Uninitialized {
  struct Elem {
    int i; // cxx26-note {{subobject declared here}}
    constexpr Elem() {}
  };
  union { Elem a[2]; };
  constexpr Uninitialized() : a{} { a[0].~Elem(); }
};
constexpr Uninitialized uninit; // cxx26-error {{constexpr variable 'uninit' must be initialized by a constant expression}} \
                                // cxx26-note {{subobject 'i' is not initialized}}

struct Ordinary {
  int a[2]; // cxx26-note {{subobject declared here}}
  constexpr Ordinary() : a{1, 2} { a[1].~I(); }
};
constexpr Ordinary ordinary; // cxx26-error {{constexpr variable 'ordinary' must be initialized by a constant expression}} \
                             // cxx26-note {{subobject 'a' is not initialized}}

// An array inside a record member of a union is not a union elemental subobject.
struct Indirect {
  struct Data { int a[2]; }; // cxx26-note {{subobject declared here}}
  union { Data data; };
  constexpr Indirect() : data{{1, 2}} { data.a[1].~I(); }
};
constexpr Indirect indirect; // cxx26-error {{constexpr variable 'indirect' must be initialized by a constant expression}} \
                             // cxx26-note {{subobject 'a' is not initialized}}

int global[2];
struct Unrelated {
  constexpr Unrelated(bool end) {
    if (end)
      global[0].~I(); // cxx26-note {{cannot modify an object that is visible outside that expression}}
  }
};
constexpr Unrelated invalid(true); // cxx26-error {{constexpr variable 'invalid' must be initialized by a constant expression}} \
                                   // cxx26-note {{in call to 'Unrelated(true)'}}
#endif
