// RUN: %clang_cc1 -std=c++17 -verify=pre26 %s
// RUN: %clang_cc1 -std=c++23 -verify=pre26 %s
// RUN: %clang_cc1 -std=c++26 -verify=cxx26 %s
// RUN: %clang_cc1 -std=c++26 -fexperimental-new-constant-interpreter -verify=cxx26 %s

constexpr bool Cxx26 = __cplusplus > 202302L;
struct X { X(); };
struct Y { ~Y(); };
union U { X x; }; // pre26-note {{variant field 'x' has a non-trivial default constructor}}
union V { Y y; }; // pre26-note {{variant field 'y' has a non-trivial destructor}}
static_assert(__is_constructible(U) == Cxx26);
static_assert(__is_trivially_constructible(U) == Cxx26);
static_assert(__is_destructible(V) == Cxx26);
static_assert(__is_trivially_destructible(V) == Cxx26);
static_assert(__is_trivially_copyable(V) == Cxx26);
union V2 {
  Y y;
  V2() = delete;
};
static_assert(!__is_destructible(V2));
static_assert(!__is_trivially_copyable(V2));

template <class T> struct Box { T value; };
static_assert(__is_trivially_copyable(Box<V>) == Cxx26);
static_assert(!__is_trivially_copyable(Box<V2>));
static_assert(!__is_destructible(Box<V2>));

void use() {
  U u; // pre26-error {{call to implicitly-deleted default constructor of 'U'}}
  V v; // pre26-error {{attempt to use a deleted function}}
}

struct Deleted {
  Deleted() = delete;
  ~Deleted() = delete;
};
class Private {
  Private();
  ~Private();
};
template <class T> union Storage {
  T data[2][3];
  int other;
};
static_assert(__is_trivially_constructible(Storage<Deleted>) == Cxx26);
static_assert(__is_trivially_destructible(Storage<Private>) == Cxx26);
struct Aligned { alignas(16) char c; ~Aligned(); };
static_assert(sizeof(Storage<Aligned>) == sizeof(Aligned[2][3]));
static_assert(alignof(Storage<Aligned>) == alignof(Aligned));
static_assert(__builtin_offsetof(Storage<Aligned>, other) == 0);

union AllConst { const int i; };
struct Anonymous {
  union { const X x; const Y y; };
};
struct AllConstAnonymous {
  union { const int i; };
};
static_assert(__is_trivially_constructible(AllConst) == Cxx26);
static_assert(__is_trivially_constructible(AllConstAnonymous) == Cxx26);
static_assert(__is_trivially_constructible(Anonymous) == Cxx26);
static_assert(__is_trivially_destructible(Anonymous) == Cxx26);
struct Ordinary { X x; Y y; };
static_assert(!__is_trivially_constructible(Ordinary));
static_assert(!__is_trivially_destructible(Ordinary));
struct Copy {
  Copy() = default;
  Copy(const Copy &);
  Copy &operator=(const Copy &);
};
union NoCopy { Copy c; };
static_assert(!__is_constructible(NoCopy, const NoCopy &));
static_assert(!__is_assignable(NoCopy &, const NoCopy &));

// [class.prop] requires at least one eligible copy or move operation.
struct NoOps {
  int i;
  NoOps(const NoOps &) = delete;
  NoOps &operator=(const NoOps &) = delete;
  ~NoOps();
};
union NoEligible { NoOps value; int i; };
static_assert(!__is_trivially_copyable(NoEligible));
static_assert(!__is_trivially_copyable(Box<NoEligible>));
static_assert(__is_trivially_destructible(NoEligible) == Cxx26);
static_assert(!__is_constructible(NoEligible, const NoEligible &));
static_assert(!__is_constructible(NoEligible, NoEligible &&));
static_assert(!__is_assignable(NoEligible &, const NoEligible &));
static_assert(!__is_assignable(NoEligible &, NoEligible &&));

// C++26 [class.dtor]p7.2.1, before the proposed resolution of CWG3189.
union Missing { Missing(int); }; // cxx26-note {{union has no viable default constructor}}
union Ambiguous { // cxx26-note {{union has an ambiguous default constructor}}
  Ambiguous(int = 0);
  Ambiguous(float = 0);
};
union DeletedCtor { DeletedCtor() = delete; }; // cxx26-note {{union has a deleted default constructor}}
union Provided { Provided() {} }; // cxx26-note {{union has a non-trivial default constructor}}
union Initialized { int i = 0; };
static_assert(__is_destructible(Missing) != Cxx26);
static_assert(__is_destructible(Ambiguous) != Cxx26);
static_assert(__is_destructible(DeletedCtor) != Cxx26);
static_assert(__is_destructible(Provided) != Cxx26);
static_assert(__is_destructible(Initialized) != Cxx26);
static_assert(__is_trivially_copyable(Initialized) != Cxx26);
void anonymous() {
  union { int i = 0; };
  i = 42;
}
void destroy(Missing *m, Ambiguous *a, DeletedCtor *d, Provided *p) {
  m->~Missing(); // cxx26-error {{attempt to use a deleted function}}
  a->~Ambiguous(); // cxx26-error {{attempt to use a deleted function}}
  d->~DeletedCtor(); // cxx26-error {{attempt to use a deleted function}}
  p->~Provided(); // cxx26-error {{attempt to use a deleted function}}
}

#if __cplusplus > 202302L
union ConstructOnly {
  Y y;
  ConstructOnly() = default;
  ConstructOnly(const ConstructOnly &) = default;
  ConstructOnly &operator=(const ConstructOnly &) = delete;
};
static_assert(__is_trivially_copyable(ConstructOnly));

union MoveOnly {
  Y y;
  MoveOnly &operator=(MoveOnly &&) = default;
};
static_assert(__is_trivially_copyable(MoveOnly));

// Access does not affect eligibility. The more constrained deleted assignment
// suppresses the defaulted one only when its constraint is satisfied.
template <bool B> union AssignOnly {
  Y y;
  AssignOnly() = default;
  AssignOnly(const AssignOnly &) = delete;
private:
  AssignOnly &operator=(const AssignOnly &) = default;
  AssignOnly &operator=(const AssignOnly &) requires B = delete;
};
static_assert(!__is_assignable(AssignOnly<false> &, const AssignOnly<false> &));
static_assert(__is_trivially_copyable(AssignOnly<false>));
static_assert(!__is_trivially_copyable(AssignOnly<true>));

// A deleted non-trivial operation is ineligible. An eligible non-trivial
// operation prevents trivial copyability even with a trivial assignment.
struct NonTrivialCopy {
  NonTrivialCopy(const NonTrivialCopy &);
  NonTrivialCopy &operator=(const NonTrivialCopy &) = default;
  ~NonTrivialCopy();
};
union DeletedCopy { NonTrivialCopy value; };
static_assert(!__is_constructible(DeletedCopy, const DeletedCopy &));
static_assert(__is_trivially_copyable(DeletedCopy));
union UserCopy {
  Y y;
  UserCopy() = default;
  UserCopy(const UserCopy &);
};
static_assert(!__is_trivially_copyable(UserCopy));

// Only the const overload is selected by the union's implicit copy constructor.
struct Overloaded {
  Overloaded(Overloaded &);
  Overloaded(const Overloaded &) = default;
  Overloaded &operator=(const Overloaded &) = delete;
  ~Overloaded();
};
union SelectedCopy {
  Overloaded value;
  ~SelectedCopy() = default;
};
static_assert(__is_trivially_copyable(SelectedCopy));
static_assert(__is_constructible(SelectedCopy, const SelectedCopy &));

union Explicit {
  ~Explicit() = default;
  Explicit() = default;
  X x;
  Y y;
};
static_assert(__is_trivially_constructible(Explicit));
static_assert(__is_nothrow_constructible(Explicit));
static_assert(__is_trivially_destructible(Explicit));
union AdditionalConstructor {
  AdditionalConstructor(int);
  AdditionalConstructor() = default;
  Y y;
};
static_assert(__is_trivially_destructible(AdditionalConstructor));
template <bool B> union Constrained {
  Constrained() requires B = default;
  Constrained() requires (!B) = delete;
};
static_assert(__is_trivially_destructible(Constrained<true>));
static_assert(!__is_destructible(Constrained<false>));
static_assert(__is_trivially_constructible(Storage<Private>));
static_assert(__is_trivially_destructible(Storage<Deleted>));
Storage<Private> storage;
Storage<Deleted> empty;

union NonTrivial {
  Y y{}; // cxx26-note {{variant field 'y' has a default member initializer and a non-trivial destructor}}
};
static_assert(!__is_destructible(NonTrivial));
static_assert(!__is_trivially_copyable(NonTrivial));
// Unlike __is_trivially_destructible, this checks triviality even if deleted.
static_assert(__has_trivial_destructor(NonTrivial)); // cxx26-warning {{builtin __has_trivial_destructor is deprecated}}
static_assert(__has_trivial_destructor(V2)); // cxx26-warning {{builtin __has_trivial_destructor is deprecated}}
NonTrivial n; // cxx26-error {{attempt to use a deleted function}}

// [class.dtor]p7.1 also deletes the destructor of an enclosing class.
struct Plain { NonTrivial value; };
struct Derived : Box<V2> {};
using Composite = Box<Box<NonTrivial>[2][3]>;
static_assert(!__is_trivially_copyable(Plain));
static_assert(!__is_trivially_copyable(Box<NonTrivial>));
static_assert(!__is_trivially_copyable(Composite));
static_assert(!__is_trivially_copyable(Derived));
static_assert(!__is_destructible(Plain));
static_assert(!__is_destructible(Composite));
static_assert(!__is_destructible(Derived));

union Nested { NonTrivial value; int other; };
static_assert(__is_trivially_destructible(Nested));
static_assert(__is_trivially_copyable(Nested));
static_assert(__is_trivially_copyable(Box<Nested>));

struct Inaccessible {
private:
  ~Inaccessible() = default;
};
union WithInitializer {
  Inaccessible x{}; // cxx26-note {{field 'x' has an inaccessible destructor}}
  ~WithInitializer() {}
};
WithInitializer w; // cxx26-error {{call to implicitly-deleted default constructor}}

struct DeletedDtor {
  ~DeletedDtor() = delete; // cxx26-note {{explicitly marked deleted here}}
};
union WithDeletedDtor {
  DeletedDtor x{}; // cxx26-note {{field 'x' has a deleted destructor}}
  ~WithDeletedDtor() {}
};
WithDeletedDtor d; // cxx26-error {{call to implicitly-deleted default constructor}}

union WithDestructor {
  int i = 42;
  X x;
  constexpr ~WithDestructor() {}
};
static_assert(__is_constructible(WithDestructor));
static_assert(!__is_trivially_constructible(WithDestructor));
constexpr WithDestructor initialized;
static_assert(initialized.i == 42);

// P3726R2 removed the implicit start of the first member's lifetime.
consteval int activate() {
  union Slot { int first; X x; };
  Slot s;
  if (__builtin_is_within_lifetime(&s.first))
    return -1;
  s.first = 42;
  return __builtin_is_within_lifetime(&s.first) ? s.first : -1;
}
static_assert(activate() == 42);
#endif
