// RUN: %check_clang_tidy -std=c++26-or-later %s modernize-use-override,cppcoreguidelines-explicit-virtual-functions %t
// RUN: %clang -std=c++26 -fsyntax-only %t.cpp
// RUN: cp %t.cpp %t.first
// RUN: clang-tidy %t.cpp -config="{}" -checks='-*,modernize-use-override' -fix -- -std=c++26 2>&1 | FileCheck %s --check-prefix=SECOND --implicit-check-not=warning:
// RUN: diff %t.first %t.cpp

#define DELETED(Reason) = delete(Reason)
#define UNUSED __attribute__((unused))
#define ATTR [[clang::nonblocking]]
#define COMBINED noexcept = delete("combined")
#define ATTR_AND_DELETE ATTR = delete("combined attribute")

struct Base {
  virtual void f() = delete("");
  virtual void g() = delete;
  virtual void h() = delete;
  virtual void i() = delete;
  virtual void j() = delete;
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

  void j() noexcept [[]] /* keep */ DELETED("reason");
  // CHECK-MESSAGES: :[[@LINE-1]]:8: warning: annotate this function with 'override' or (rarely) 'final'
  // CHECK-FIXES: void j() noexcept {{\[\[\]\]}} override /* keep */ DELETED("reason");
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
};
