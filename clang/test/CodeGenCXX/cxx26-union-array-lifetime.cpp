// RUN: %clang_cc1 -std=c++26 -triple x86_64-unknown-linux-gnu -emit-llvm -o - %s | FileCheck %s
// RUN: %clang_cc1 -std=c++26 -triple x86_64-unknown-linux-gnu -fexperimental-new-constant-interpreter -emit-llvm -o - %s | FileCheck %s

using I = int;
struct Storage {
  union { int a[2]; };
  constexpr Storage() : a{42, 13} { a[1].~I(); }
};

constexpr Storage original;
// CHECK: @result = {{.*}}constant {{.*}}[2 x i32] [i32 42, i32 undef]
extern "C" constinit const Storage result = original;
