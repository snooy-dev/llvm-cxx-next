// RUN: %check_clang_tidy -std=c++26-or-later %s modernize-use-override,cppcoreguidelines-explicit-virtual-functions %t
// RUN: %clang -std=c++26 -Werror=gcc-compat -fsyntax-only %t.cpp
// RUN: cp %t.cpp %t.first
// RUN: clang-tidy %t.cpp -config="{}" -checks='-*,modernize-use-override' -fix -- -std=c++26 2>&1 \
// RUN:   | FileCheck %s --check-prefix=SECOND --implicit-check-not=warning: --implicit-check-not=error:
// RUN: diff %t.first %t.cpp
// RUN: clang-tidy %t.cpp -config="{}" -checks='-*,cppcoreguidelines-explicit-virtual-functions' -fix -- -std=c++26 2>&1 \
// RUN:   | FileCheck %s --check-prefix=SECOND --implicit-check-not=warning: --implicit-check-not=error:
// RUN: diff %t.first %t.cpp

#define DELETED(Reason) = delete(Reason)
#define UNUSED __attribute__((unused))
#define ATTR [[clang::nonblocking]]
#define TYPE_ATTR(X) [[X]]
#define ALIAS TYPE_ATTR
#define NESTED_ALIAS ALIAS
#define WRAP(X) NESTED_ALIAS(X)
#define PAYLOAD clang::nonblocking) = delete("why"
#define GNU_PAYLOAD clang::nonblocking) __attribute__((unused)
#define GNU_ALIAS GNU_PAYLOAD
#define NONBLOCKING clang::nonblocking(true)
#define V virtual
#define WHY(X) #X
#define DROP(X)
#define ATTR_BODY(X) [[X]] = delete("combined")
#define BODY_ALIAS ATTR_BODY
#define ID(X) X
#define MAYBE_ATTR(...) __VA_OPT__(ATTR)
#define COMBINED noexcept = delete("combined")
#define ATTR_AND_DELETE ATTR = delete("combined attribute")
#define SELECT(ATTR, FALLBACK) ATTR
#define FORWARD(ATTR, ...) ID(ATTR)
#define PASS(ATTR) ATTR
#define PREFIX = delete
#define PREFIX_ATTR ATTR
#define JOIN(X) PREFIX ## X

struct Base {
  virtual void f() = delete("");
  virtual void g() = delete;
  virtual void h() = delete;
  virtual void i() = delete;
  virtual void j() = delete;
  virtual void k() = delete;
  virtual void l() = delete;
  virtual void m() = delete;
  virtual void n() = delete;
  virtual void o() = delete;
};

struct Derived : Base {
  virtual void f() = delete("");
  // CHECK-MESSAGES: :[[@LINE-1]]:16: warning: prefer using 'override' or (rarely) 'final' instead of 'virtual'
  // CHECK-FIXES: void f() override = delete("");

  virtual void g()DELETED("use f instead");
  // CHECK-MESSAGES: :[[@LINE-1]]:16: warning: prefer using 'override' or (rarely) 'final' instead of 'virtual'
  // CHECK-FIXES: void g() override DELETED("use f instead");

  void h()UNUSED /* keep */ = delete("unsupported");
  // CHECK-MESSAGES: :[[@LINE-1]]:8: warning: annotate this function with 'override' or (rarely) 'final'
  // CHECK-FIXES: void h() override UNUSED /* keep */ = delete("unsupported");

  virtual void i()ATTR = delete("reason");
  // CHECK-MESSAGES: :[[@LINE-1]]:16: warning: prefer using 'override' or (rarely) 'final' instead of 'virtual'
  // CHECK-FIXES: void i()ATTR override = delete("reason");

  void j() noexcept [[]] /* keep */ ID(DELETED("reason"));
  // CHECK-MESSAGES: :[[@LINE-1]]:8: warning: annotate this function with 'override' or (rarely) 'final'
  // CHECK-FIXES: void j() noexcept {{\[\[\]\]}} override /* keep */ ID(DELETED("reason"));

  void k()TYPE_ATTR(clang::nonblocking(true))UNUSED = delete("nested");
  // CHECK-MESSAGES: :[[@LINE-1]]:8: warning: annotate this function with 'override' or (rarely) 'final'
  // CHECK-FIXES: void k()TYPE_ATTR(clang::nonblocking(true)) override UNUSED = delete("nested");

  void l() PASS(ATTR) = delete("forwarded attribute");
  // CHECK-MESSAGES: :[[@LINE-1]]:8: warning: annotate this function with 'override' or (rarely) 'final'
  // CHECK-FIXES: void l() PASS(ATTR) override = delete("forwarded attribute");

  virtual void m() ALIAS(clang::nonblocking) = delete("reason");
  // CHECK-MESSAGES: :[[@LINE-1]]:16: warning: prefer using 'override' or (rarely) 'final' instead of 'virtual'
  // CHECK-FIXES: void m() ALIAS(clang::nonblocking) override = delete("reason");

  void n()NESTED_ALIAS(clang::nonblocking(true))DELETED("nested alias");
  // CHECK-MESSAGES: :[[@LINE-1]]:8: warning: annotate this function with 'override' or (rarely) 'final'
  // CHECK-FIXES: void n()NESTED_ALIAS(clang::nonblocking(true)) override DELETED("nested alias");

  [[maybe_unused]] inline virtual/*keep*/ void o() WRAP(clang::nonblocking) = delete(WHY(virtual function));
  // CHECK-MESSAGES: :[[@LINE-1]]:48: warning: prefer using 'override' or (rarely) 'final' instead of 'virtual'
  // CHECK-FIXES: {{\[\[maybe_unused\]\]}} inline /*keep*/ void o() WRAP(clang::nonblocking) override = delete(WHY(virtual function));
};

constexpr bool flags[] = {true};
constexpr int alignments[] = {16};
#define INDEXED(X) TYPE_ATTR(clang::nonblocking((flags[X])))
#define INDEX_PAYLOAD 0]))) __attribute__((aligned(alignments[0
#define INDEX_ALIAS INDEX_PAYLOAD
#define SECOND_INDEX(A, B, ...) TYPE_ATTR(clang::nonblocking((flags[B])))

struct Nested : Base {
  virtual void f() ID(ID(ATTR)) = delete("reason");
  // CHECK-MESSAGES: :[[@LINE-1]]:16: warning: prefer using 'override' or (rarely) 'final' instead of 'virtual'
  // CHECK-FIXES: void f() ID(ID(ATTR)) override = delete("reason");

  void g()ID(ID(ID(TYPE_ATTR(clang::nonblocking(true)))))DELETED("nested");
  // CHECK-MESSAGES: :[[@LINE-1]]:8: warning: annotate this function with 'override' or (rarely) 'final'
  // CHECK-FIXES: void g()ID(ID(ID(TYPE_ATTR(clang::nonblocking(true))))) override DELETED("nested");

  virtual void h() ID(ID(WRAP(NONBLOCKING))) = delete("balanced");
  // CHECK-MESSAGES: :[[@LINE-1]]:16: warning: prefer using 'override' or (rarely) 'final' instead of 'virtual'
  // CHECK-FIXES: void h() ID(ID(WRAP(NONBLOCKING))) override = delete("balanced");

  virtual void i() ID(ID(INDEXED(0))) = delete("indexed");
  // CHECK-MESSAGES: :[[@LINE-1]]:16: warning: prefer using 'override' or (rarely) 'final' instead of 'virtual'
  // CHECK-FIXES: void i() ID(ID(INDEXED(0))) override = delete("indexed");
};

#define ID_ALIAS ID
#define ID_CHAIN ID_ALIAS
#define VAR_ID(...) __VA_ARGS__
#define VAR_ALIAS VAR_ID

struct IdentityAliases : Base {
  virtual void f() ID_ALIAS(ATTR) = delete("reason");
  // CHECK-MESSAGES: :[[@LINE-1]]:16: warning: prefer using 'override' or (rarely) 'final' instead of 'virtual'
  // CHECK-FIXES: void f() ID_ALIAS(ATTR) override = delete("reason");

  void g()ID_CHAIN(TYPE_ATTR(clang::nonblocking(true)))DELETED("chain");
  // CHECK-MESSAGES: :[[@LINE-1]]:8: warning: annotate this function with 'override' or (rarely) 'final'
  // CHECK-FIXES: void g()ID_CHAIN(TYPE_ATTR(clang::nonblocking(true))) override DELETED("chain");

  virtual void h() ID_ALIAS(WRAP(GNU_PAYLOAD)) = delete("gnu");
  // CHECK-MESSAGES: :[[@LINE-1]]:16: warning: prefer using 'override' or (rarely) 'final' instead of 'virtual'
  // CHECK-FIXES: virtual void h() ID_ALIAS(WRAP(GNU_PAYLOAD)) = delete("gnu");
  // SECOND: :[[@LINE-3]]:16: warning: prefer using 'override' or (rarely) 'final' instead of 'virtual'

  virtual void i() ID_CHAIN(INDEXED(INDEX_ALIAS)) = delete("indexed");
  // CHECK-MESSAGES: :[[@LINE-1]]:16: warning: prefer using 'override' or (rarely) 'final' instead of 'virtual'
  // CHECK-FIXES: virtual void i() ID_CHAIN(INDEXED(INDEX_ALIAS)) = delete("indexed");
  // SECOND: :[[@LINE-3]]:16: warning: prefer using 'override' or (rarely) 'final' instead of 'virtual'

  virtual void j() ID_ALIAS(DELETED("body"));
  // CHECK-MESSAGES: :[[@LINE-1]]:16: warning: prefer using 'override' or (rarely) 'final' instead of 'virtual'
  // CHECK-FIXES: virtual void j() ID_ALIAS(DELETED("body"));
  // SECOND: :[[@LINE-3]]:16: warning: prefer using 'override' or (rarely) 'final' instead of 'virtual'

  virtual void k() VAR_ALIAS(ATTR) = delete("variadic");
  // CHECK-MESSAGES: :[[@LINE-1]]:16: warning: prefer using 'override' or (rarely) 'final' instead of 'virtual'
  // CHECK-FIXES: virtual void k() VAR_ALIAS(ATTR) = delete("variadic");
  // SECOND: :[[@LINE-3]]:16: warning: prefer using 'override' or (rarely) 'final' instead of 'virtual'
};

struct UneditableNested : Base {
  virtual void f() ID(ID(INDEXED(INDEX_PAYLOAD))) = delete("reason");
  // CHECK-MESSAGES: :[[@LINE-1]]:16: warning: prefer using 'override' or (rarely) 'final' instead of 'virtual'
  // CHECK-FIXES: virtual void f() ID(ID(INDEXED(INDEX_PAYLOAD))) = delete("reason");
  // SECOND: :[[@LINE-3]]:16: warning: prefer using 'override' or (rarely) 'final' instead of 'virtual'

  virtual void g() ID(ID(SECOND_INDEX(0, INDEX_ALIAS, ignored))) = delete("alias");
  // CHECK-MESSAGES: :[[@LINE-1]]:16: warning: prefer using 'override' or (rarely) 'final' instead of 'virtual'
  // CHECK-FIXES: virtual void g() ID(ID(SECOND_INDEX(0, INDEX_ALIAS, ignored))) = delete("alias");
  // SECOND: :[[@LINE-3]]:16: warning: prefer using 'override' or (rarely) 'final' instead of 'virtual'

  virtual void h() ID(ID(ATTR_AND_DELETE));
  // CHECK-MESSAGES: :[[@LINE-1]]:16: warning: prefer using 'override' or (rarely) 'final' instead of 'virtual'
  // CHECK-FIXES: virtual void h() ID(ID(ATTR_AND_DELETE));
  // SECOND: :[[@LINE-3]]:16: warning: prefer using 'override' or (rarely) 'final' instead of 'virtual'

  virtual void i() ID(ID(DELETED("reason")));
  // CHECK-MESSAGES: :[[@LINE-1]]:16: warning: prefer using 'override' or (rarely) 'final' instead of 'virtual'
  // CHECK-FIXES: virtual void i() ID(ID(DELETED("reason")));
  // SECOND: :[[@LINE-3]]:16: warning: prefer using 'override' or (rarely) 'final' instead of 'virtual'

  virtual void j() ID(ID(JOIN(_ATTR))) = delete("pasted");
  // CHECK-MESSAGES: :[[@LINE-1]]:16: warning: prefer using 'override' or (rarely) 'final' instead of 'virtual'
  // CHECK-FIXES: virtual void j() ID(ID(JOIN(_ATTR))) = delete("pasted");
  // SECOND: :[[@LINE-3]]:16: warning: prefer using 'override' or (rarely) 'final' instead of 'virtual'

  virtual void k() ID(ID(SELECT(ATTR, 0))) = delete("substituted");
  // CHECK-MESSAGES: :[[@LINE-1]]:16: warning: prefer using 'override' or (rarely) 'final' instead of 'virtual'
  // CHECK-FIXES: virtual void k() ID(ID(SELECT(ATTR, 0))) = delete("substituted");
  // SECOND: :[[@LINE-3]]:16: warning: prefer using 'override' or (rarely) 'final' instead of 'virtual'

  virtual void l() ID(ID(MAYBE_ATTR(1))) = delete("conditional");
  // CHECK-MESSAGES: :[[@LINE-1]]:16: warning: prefer using 'override' or (rarely) 'final' instead of 'virtual'
  // CHECK-FIXES: virtual void l() ID(ID(MAYBE_ATTR(1))) = delete("conditional");
  // SECOND: :[[@LINE-3]]:16: warning: prefer using 'override' or (rarely) 'final' instead of 'virtual'

  V void m() ID(ID(ATTR)) = delete(WHY(virtual));
  // CHECK-MESSAGES: :[[@LINE-1]]:10: warning: prefer using 'override' or (rarely) 'final' instead of 'virtual'
  // CHECK-FIXES: V void m() ID(ID(ATTR)) = delete(WHY(virtual));
  // SECOND: :[[@LINE-3]]:10: warning: prefer using 'override' or (rarely) 'final' instead of 'virtual'

  virtual void n() ID(ID(WRAP(GNU_PAYLOAD))) = delete("reason");
  // CHECK-MESSAGES: :[[@LINE-1]]:16: warning: prefer using 'override' or (rarely) 'final' instead of 'virtual'
  // CHECK-FIXES: virtual void n() ID(ID(WRAP(GNU_PAYLOAD))) = delete("reason");
  // SECOND: :[[@LINE-3]]:16: warning: prefer using 'override' or (rarely) 'final' instead of 'virtual'

  virtual void o() WRAP(GNU_ALIAS) = delete("alias");
  // CHECK-MESSAGES: :[[@LINE-1]]:16: warning: prefer using 'override' or (rarely) 'final' instead of 'virtual'
  // CHECK-FIXES: virtual void o() WRAP(GNU_ALIAS) = delete("alias");
  // SECOND: :[[@LINE-3]]:16: warning: prefer using 'override' or (rarely) 'final' instead of 'virtual'
};

template <class T> using R = T;

struct Prefixes : Base {
  R<void> virtual f() = delete;
  // CHECK-MESSAGES: :[[@LINE-1]]:19: warning: prefer using 'override' or (rarely) 'final' instead of 'virtual'
  // CHECK-FIXES: R<void> f() override = delete;

  decltype(void()) virtual g() = delete("why");
  // CHECK-MESSAGES: :[[@LINE-1]]:28: warning: prefer using 'override' or (rarely) 'final' instead of 'virtual'
  // CHECK-FIXES: decltype(void()) g() override = delete("why");

  __attribute__((unused)) virtual void h() = delete;
  // CHECK-MESSAGES: :[[@LINE-1]]:40: warning: prefer using 'override' or (rarely) 'final' instead of 'virtual'
  // CHECK-FIXES: __attribute__((unused)) void h() override = delete;

  R<void> DROP(virtual) virtual i() = delete(WHY(virtual));
  // CHECK-MESSAGES: :[[@LINE-1]]:33: warning: prefer using 'override' or (rarely) 'final' instead of 'virtual'
  // CHECK-FIXES: R<void> DROP(virtual) i() override = delete(WHY(virtual));
};

struct Uneditable : Base {
  virtual void f() COMBINED;
  // CHECK-MESSAGES: :[[@LINE-1]]:16: warning: prefer using 'override' or (rarely) 'final' instead of 'virtual'
  // CHECK-FIXES: virtual void f() COMBINED;
  // SECOND: :[[@LINE-3]]:16: warning: prefer using 'override' or (rarely) 'final' instead of 'virtual'

  virtual void g() ATTR_AND_DELETE;
  // CHECK-MESSAGES: :[[@LINE-1]]:16: warning: prefer using 'override' or (rarely) 'final' instead of 'virtual'
  // CHECK-FIXES: virtual void g() ATTR_AND_DELETE;
  // SECOND: :[[@LINE-3]]:16: warning: prefer using 'override' or (rarely) 'final' instead of 'virtual'

  virtual void h() SELECT(= delete("reason"), = delete);
  // CHECK-MESSAGES: :[[@LINE-1]]:16: warning: prefer using 'override' or (rarely) 'final' instead of 'virtual'
  // CHECK-FIXES: virtual void h() SELECT(= delete("reason"), = delete);
  // SECOND: :[[@LINE-3]]:16: warning: prefer using 'override' or (rarely) 'final' instead of 'virtual'

  virtual void i() FORWARD(DELETED("nested"), 0);
  // CHECK-MESSAGES: :[[@LINE-1]]:16: warning: prefer using 'override' or (rarely) 'final' instead of 'virtual'
  // CHECK-FIXES: virtual void i() FORWARD(DELETED("nested"), 0);
  // SECOND: :[[@LINE-3]]:16: warning: prefer using 'override' or (rarely) 'final' instead of 'virtual'

  virtual void j() JOIN(_ATTR) = delete("pasted");
  // CHECK-MESSAGES: :[[@LINE-1]]:16: warning: prefer using 'override' or (rarely) 'final' instead of 'virtual'
  // CHECK-FIXES: virtual void j() JOIN(_ATTR) = delete("pasted");
  // SECOND: :[[@LINE-3]]:16: warning: prefer using 'override' or (rarely) 'final' instead of 'virtual'

  virtual void k() BODY_ALIAS(clang::nonblocking);
  // CHECK-MESSAGES: :[[@LINE-1]]:16: warning: prefer using 'override' or (rarely) 'final' instead of 'virtual'
  // CHECK-FIXES: virtual void k() BODY_ALIAS(clang::nonblocking);
  // SECOND: :[[@LINE-3]]:16: warning: prefer using 'override' or (rarely) 'final' instead of 'virtual'

  V void l() = delete(WHY(virtual function));
  // CHECK-MESSAGES: :[[@LINE-1]]:10: warning: prefer using 'override' or (rarely) 'final' instead of 'virtual'
  // CHECK-FIXES: V void l() = delete(WHY(virtual function));
  // SECOND: :[[@LINE-3]]:10: warning: prefer using 'override' or (rarely) 'final' instead of 'virtual'

  V void m() = delete(WHY(virtual));
  // CHECK-MESSAGES: :[[@LINE-1]]:10: warning: prefer using 'override' or (rarely) 'final' instead of 'virtual'
  // CHECK-FIXES: V void m() = delete(WHY(virtual));
  // SECOND: :[[@LINE-3]]:10: warning: prefer using 'override' or (rarely) 'final' instead of 'virtual'

  virtual void n() WRAP(PAYLOAD);
  // CHECK-MESSAGES: :[[@LINE-1]]:16: warning: prefer using 'override' or (rarely) 'final' instead of 'virtual'
  // CHECK-FIXES: virtual void n() WRAP(PAYLOAD);
  // SECOND: :[[@LINE-3]]:16: warning: prefer using 'override' or (rarely) 'final' instead of 'virtual'

  V DROP(virtual) void o() = delete;
  // CHECK-MESSAGES: :[[@LINE-1]]:24: warning: prefer using 'override' or (rarely) 'final' instead of 'virtual'
  // CHECK-FIXES: V DROP(virtual) void o() = delete;
  // SECOND: :[[@LINE-3]]:24: warning: prefer using 'override' or (rarely) 'final' instead of 'virtual'
};

#undef TYPE_ATTR
