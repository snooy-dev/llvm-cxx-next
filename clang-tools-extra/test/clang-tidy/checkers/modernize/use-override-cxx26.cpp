// RUN: %check_clang_tidy -std=c++26-or-later %s modernize-use-override,cppcoreguidelines-explicit-virtual-functions %t
// RUN: %clang -std=c++26 -fsyntax-only %t.cpp

#define DELETED(Reason) = delete(Reason)
#define UNUSED __attribute__((unused))

struct Base {
  virtual void f() = delete("");
  virtual void g() = delete;
  virtual void h() = delete;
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
};
