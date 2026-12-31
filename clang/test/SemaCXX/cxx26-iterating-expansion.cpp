// RUN: %clang_cc1 -std=c++26 -fsyntax-only -fconstexpr-steps=1024 -verify %s
// RUN: %clang_cc1 -std=c++26 -fsyntax-only -fconstexpr-steps=1024 -fexperimental-new-constant-interpreter -verify %s

struct Range {
  int a[2] = {1, 2};
  constexpr auto begin() const { return a; }
  constexpr auto end() const { return a + 2; }
};
static constexpr Range range{};

constexpr int digits() {
  int result = 0;
  template for (auto i : range) {
    result = 10 * result + i;
  }
  return result;
}
static_assert(digits() == 12);

template <const Range &A> constexpr int capture() {
  int n = 0;
  template for (auto x : A) { n += [&x] { return x; }(); }
  return n;
}
static_assert(capture<range>() == 3);

static_assert([] {
  int n = 0;
  template for (auto x : range) {
    n += x;
  }
  return n;
}() == 3);

static_assert([]<int>() {
  int n = 0;
  template for (auto x : range) {
    n += x;
  }
  return n;
}.operator()<0>() == 3);

static_assert([]<auto &R>() {
  int n = 0;
  template for (auto x : R) {
    n += x;
  }
  return n;
}.operator()<range>() == 3);

constexpr int init_statement() {
  int result = 0;
  template for (++result; auto i : range) {
    result = result * 10 + i;
  }
  return result;
}
static_assert(init_statement() == 112);

// Even with an explicit type the initializer depends on the expansion index.
template <int> constexpr int explicit_type() {
  int n = 0;
  template for (constexpr int x : range) {
    static_assert(x > 0);
    n += x;
  }
  return n;
}
static_assert(explicit_type<0>() == 3);

namespace member_template {
struct X {
  constexpr X operator()() const { return {}; }
  constexpr X operator[](int) const { return {}; }
  template <int N> constexpr int get() const { return N; }
};
struct R {
  X a[1]{};
  constexpr auto begin() const { return a; }
  constexpr auto end() const { return a + 1; }
};
static constexpr R r{};

constexpr int sum() {
  int n = 0;
  template for (auto x : r) { n += x.get<3>(); }
  return n;
}
static_assert(sum() == 3);

constexpr int through_decltype() {
  int n = 0;
  template for (auto x : r) {
    decltype(&x) p = &x;
    n += p->get<3>();
  }
  return n;
}
static_assert(through_decltype() == 3);

template <int N> constexpr int known() {
  int n = 0;
  template for (auto &&x : r) { n += x.get<N>(); }
  template for (const auto &x : r) { n += x.get<N>(); }
  return n;
}
static_assert(known<4>() == 8);

// The initializer can be value-dependent without being type-dependent.
template <const R &A> constexpr int fixed_type() {
  int n = 0;
  template for (auto x : A) { n += x.get<6>(); }
  return n;
}
static_assert(fixed_type<r>() == 6);

namespace deduced {
// Give each first use its own undeduced operator* specialization.
template <int> struct It {
  int i;
  constexpr void operator++() { ++i; }
  constexpr bool operator!=(It y) const { return i != y.i; }
  int operator-(It) const;
  constexpr It operator+(int n) const { return {i + n}; }
  template <class = void> constexpr auto operator*() const { return X{}; }
};
template <int N> struct R {
  constexpr It<N> begin() const { return {0}; }
  constexpr It<N> end() const { return {1}; }
};
static constexpr R<0> r{};
static constexpr R<1> alias_range{};
static constexpr R<2> pointer_range{};

// Member lookup needs the deduced return type even before A is known.
template <const R<0> &A> constexpr int sum() {
  int n = 0;
  template for (auto x : A) { n += x.get<3>(); }
  return n;
}
static_assert(sum<r>() == 3);

template <const R<1> &A> constexpr int through_alias() {
  int n = 0;
  template for (auto x : A) {
    auto &v = x;
    n += v.get<3>();
  }
  return n;
}
static_assert(through_alias<alias_range>() == 3);

template <const R<2> &A> constexpr int through_pointer() {
  int n = 0;
  template for (auto x : A) { n += (&x)->get<3>(); }
  return n;
}
static_assert(through_pointer<pointer_range>() == 3);

// The value of x is still dependent. Its type must be available before
// building enclosing expressions, even if both operands refer to x.
template <class T> constexpr T &identity(T &v) { return v; }
template <const R<3> &A, const R<4> &B, const R<5> &C, const R<6> &D>
constexpr int operands() {
  int n = 0;
  template for (auto x : A) { n += (true ? x : x).get<1>(); }
  template for (auto x : B) { n += ((void)0, x).get<2>(); }
  template for (auto x : C) { n += identity(x).get<3>(); }
  template for (auto x : D) { n += static_cast<decltype(x) &>(x).get<4>(); }
  return n;
}
static constexpr R<3> a{};
static constexpr R<4> b{};
static constexpr R<5> c{};
static constexpr R<6> d{};
static_assert(operands<a, b, c, d>() == 10);

template <const R<7> &A, const R<8> &B> constexpr int postfix() {
  int n = 0;
  template for (auto x : A) { n += x().get<1>(); }
  template for (auto x : B) { n += x[0].get<2>(); }
  return n;
}
static constexpr R<7> callable{};
static constexpr R<8> indexable{};
static_assert(postfix<callable, indexable>() == 3);

template <const R<9> &A, const R<10> &B, const R<11> &C>
constexpr int unevaluated() {
  int n = 0;
  template for (auto x : A) {
    decltype(&x) p = &x;
    static_assert(__is_same(decltype(p), X *));
    n += p->get<3>();
  }
  template for (auto x : B) {
    decltype(*&x) v = x;
    static_assert(__is_same(decltype(v), X &));
    n += v.get<3>();
  }
  template for (auto x : C) {
    decltype(identity(*&x)) v = x;
    n += v.get<4>();
    // Value dependence also propagates through an ordinary reference.
    auto &alias = v;
    decltype(&alias) p = &alias;
    n += p->get<1>();
  }
  return n;
}
static constexpr R<9> address{};
static constexpr R<10> dereference{};
static constexpr R<11> nested{};
static_assert(unevaluated<address, dereference, nested>() == 11);

template <const R<12> &A, const R<13> &B> constexpr int captures() {
  int n = 0;
  template for (auto x : A) { n += [&x] { return x.get<3>(); }(); }
  template for (auto x : B) { n += [x] { return x.get<4>(); }(); }
  return n;
}
static constexpr R<12> by_ref{};
static constexpr R<13> by_copy{};
static_assert(captures<by_ref, by_copy>() == 7);

template <auto &A> constexpr int indirect() {
  int n = 0;
  template for (auto x : A) {
    auto &v = x;
    n += v.template get<3>();
    n += (&x)->template get<4>();
  }
  return n;
}
static_assert(indirect<r>() == 7);

template <auto &A> constexpr int dependent_uses() {
  int n = 0;
  template for (auto x : A) {
    decltype(&x) p = &x;
    decltype(*&x) v = x;
    n += p->template get<1>() + v.template get<2>();
    n += [&x] { return x.template get<3>(); }();
    n += [x] { return x.template get<4>(); }();
  }
  return n;
}
static_assert(dependent_uses<r>() == 10);

template <class I> struct Sized {
  int size;
  constexpr I begin() const { return {0}; }
  constexpr I end() const { return {size}; }
};
// Keep this return type independent of the deduction in sum<r>.
struct EmptyIt : It<0> {
  constexpr EmptyIt operator+(int n) const { return {{i + n}}; }
  template <class = void> constexpr auto operator*() const { return X{}; }
};
static constexpr Sized<EmptyIt> empty{0};
template <const Sized<EmptyIt> &A> constexpr int known_empty() {
  int n = 0;
  template for (auto x : empty) { n += x.get<3>(); }
  return n;
}
static_assert(known_empty<empty>() == 0);

struct Distance : It<0> {
  template <class T> auto operator-(T) const { return 0; }
  constexpr X operator*() const { return {}; }
  constexpr Distance operator+(int n) const { return {{i + n}}; }
};
static constexpr Sized<Distance> one{1};
template <const Sized<Distance> &A> constexpr int distance() {
  int n = 0;
  template for (auto x : A) { n += (x).get<3>(); }
  return n;
}
static_assert(distance<one>() == 3);

struct Poison : It<0> {
  constexpr Poison operator+(int n) const { return {{i + n}}; }
  template <class = void> constexpr auto operator*() const {
    static_assert(false, "empty expansion instantiated dereference");
    return X{};
  }
};
static constexpr Sized<Poison> none{0};
template <const Sized<Poison> &A> constexpr void unused() {
  template for (auto x : A) { (void)x; }
}
static_assert((unused<none>(), true));
} // namespace deduced

template <auto &A> constexpr int dependent() {
  int n = 0;
  template for (auto x : A) { n += x.template get<5>(); }
  return n;
}
static_assert(dependent<r>() == 5);

template <auto &A> void missing_template() {
  template for (auto x : A) {
    x.get<3>(); // expected-error {{missing 'template' keyword prior to dependent template name 'get'}}
  }
  template for (auto x : A) {
    auto &v = x;
    v.get<3>(); // expected-error {{missing 'template' keyword prior to dependent template name 'get'}}
  }
  template for (auto x : A) {
    (&x)->get<3>(); // expected-error {{missing 'template' keyword prior to dependent template name 'get'}}
  }
  template for (auto x : A) {
    decltype(&x) p = &x;
    p->get<3>(); // expected-error {{missing 'template' keyword prior to dependent template name 'get'}}
  }
  template for (auto x : A) {
    [&x] { return x.get<3>(); }(); // expected-error {{missing 'template' keyword prior to dependent template name 'get'}}
  }
}

// The per-element iterator need not have the type of begin.
struct Cursor {
  constexpr X operator*() & { return {}; }
};
struct It {
  int n;
  constexpr void operator++() { ++n; }
  constexpr bool operator!=(It other) const { return n != other.n; }
  int operator-(It) const;
  constexpr Cursor operator+(int) const { return {}; }
};
struct ProxyRange {
  int size;
  constexpr It begin() const { return {0}; }
  constexpr It end() const { return {size}; }
};
constexpr int proxy() {
  static constexpr ProxyRange a{1}, empty{0};
  int n = 0;
  template for (auto x : a) { n += x.get<7>(); }
  template for (auto x : empty) { n += x.get<8>(); }
  return n;
}
static_assert(proxy() == 7);

struct Empty : R {
  constexpr auto end() const { return a; }
};
void empty() {
  static constexpr Empty e{};
  template for (auto x : e) {
    static_assert(x.get<3>() == 0);
  }
}
} // namespace member_template

namespace forward_only {
struct It {
  int n;
  constexpr void operator++() { ++n; }
  constexpr bool operator!=(It rhs) const { return n != rhs.n; }
  int operator*() const { return n; }
};
struct Range {
  int size;
  constexpr It begin() const { return {0}; }
  constexpr It end() const { return {size}; }
};
static constexpr Range empty{0}, one{1};

constexpr int zero() {
  int n = 0;
  template for (++n; int x : empty) {
    static_assert(false);
  }
  return n;
}
static_assert(zero() == 1);

template <auto &R> constexpr void delayed() {
  template for (auto x : R) {}
}
static_assert((delayed<empty>(), true));

// Looking up the type must not instantiate an unused operator's body.
struct Unused : It {
  template <class T> auto operator-(T) const {
    static_assert(false, "empty expansion instantiated subtraction");
    return 0;
  }
};
struct Empty {
  constexpr Unused begin() const { return {}; }
  constexpr Unused end() const { return {}; }
};
static constexpr Empty e{};
template <const Empty &A> constexpr void deferred() {
  template for (auto x : A) {}
}
static_assert((deferred<e>(), true));

void nonempty() {
  template for (int x : one) {} // expected-error {{invalid operands to binary expression}} \
                                   expected-note {{while attempting to construct 'begin - begin'}}
}

// Even an empty range needs a well-formed distance loop.
struct NoIncrement {
  constexpr bool operator!=(NoIncrement) const { return false; }
};
struct Invalid {
  constexpr NoIncrement begin() const { return {}; }
  constexpr NoIncrement end() const { return {}; }
};
void invalid() {
  static constexpr Invalid r{};
  template for (int x : r) {} // expected-error {{cannot increment value of type 'NoIncrement'}}
}
} // namespace forward_only

namespace adl {
struct Difference {
  __PTRDIFF_TYPE__ value;
};
struct Sentinel {};
struct Iterator {
  __PTRDIFF_TYPE__ value;
  constexpr void operator++() { ++value; }
  constexpr bool operator!=(Sentinel) const { return value != 5; }
  Difference operator-(Iterator) const;
  constexpr Iterator operator+(Difference d) const { return {value + d.value}; }
  constexpr int operator*() const & { return value; }
  int operator*() const && = delete;
};

struct Range {};
constexpr Iterator begin(const Range &) { return {3}; }
constexpr Sentinel end(const Range &) { return {}; }
static constexpr Range range{};
} // namespace adl

template <auto &R> constexpr int nested() {
  int result = 0;
  template for (constexpr auto i : R) {
    template for (constexpr auto j : range) {
      result = 100 * result + sizeof(char[10 * i + j]);
    }
  }
  return result;
}
static_assert(nested<range>() == 11122122);
static_assert(nested<adl::range>() == 31324142);

// ADL considers the named range, even for a prvalue initializer.
namespace adl {
struct Mutable {};
constexpr auto begin(Mutable &) { return ::range.begin(); }
constexpr auto end(Mutable &) { return ::range.end(); }
constexpr int from_prvalue() {
  int n = 0;
  template for (auto i : Mutable{}) {
    n += i;
  }
  return n;
}
static_assert(from_prvalue() == 3);
} // namespace adl

struct View {
  int length;
  int storage[4096] = {};
  constexpr auto begin() const { return storage; }
  constexpr auto end() const { return storage + length; } // expected-note {{read of non-constexpr variable 'runtime'}}
};
static constexpr View empty{0}, large{4096};
View runtime; // expected-note {{declared here}}

void check_sizes() {
  template for (auto i : empty) {
    static_assert(false, "empty range instantiated its body");
  }
  template for (auto i : runtime) {} // expected-error {{expansion statement size is not a constant expression}} \
                                        expected-note 2 {{in call to}}
  template for (auto i : large) {} // expected-error {{expansion statement size is not a constant expression}} \
                                      expected-note {{constexpr evaluation hit maximum step limit of 1024}} \
                                      expected-note {{use -fconstexpr-steps=}} \
                                      expected-note {{in call to}}
}
