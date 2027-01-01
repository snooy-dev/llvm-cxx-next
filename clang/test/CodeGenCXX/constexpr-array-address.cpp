// RUN: %clang_cc1 -std=c++26 -pedantic-errors -triple x86_64-unknown-linux-gnu -emit-llvm -o - %s | FileCheck %s
// RUN: %clang_cc1 -std=c++26 -pedantic-errors -triple x86_64-unknown-linux-gnu -fexperimental-new-constant-interpreter -emit-llvm -o - %s | FileCheck %s
// RUN: %clang_cc1 -std=c++26 -pedantic-errors -triple i386-unknown-linux-gnu -emit-llvm -o - %s | FileCheck %s
// RUN: %clang_cc1 -std=c++26 -pedantic-errors -triple i386-unknown-linux-gnu -fexperimental-new-constant-interpreter -emit-llvm -o - %s | FileCheck %s
// RUN: %clang_cc1 -std=c++26 -pedantic-errors -triple x86_64-unknown-linux-gnu -O2 -emit-llvm -o - %s | FileCheck %s --check-prefix=OPT
// RUN: %clang_cc1 -std=c++26 -pedantic-errors -triple x86_64-unknown-linux-gnu -O2 -fexperimental-new-constant-interpreter -emit-llvm -o - %s | FileCheck %s --check-prefix=OPT

// CHECK-LABEL: define {{.*}}i32 @main(
// CHECK: [[A:%.*]] = alloca [2 x i32]
// CHECK: [[X:%.*]] = alloca i32,
// CHECK: [[WHOLE:%.*]] = getelementptr inbounds i8, ptr [[A]], [[SIZE:i32|i64]] 8
// CHECK: store ptr [[WHOLE]], ptr [[P:%.*]],
// CHECK: getelementptr inbounds i8, ptr [[A]], [[SIZE]] 4
// CHECK: getelementptr inbounds i8, ptr [[X]], [[SIZE]] 4
// CHECK: load ptr, ptr [[P]],
// CHECK: sdiv exact [[SIZE]] {{.*}}, 8
// OPT-LABEL: define {{.*}}i32 @main(
// OPT: ret i32 0
int main() {
  constexpr int a[] = {1, 2};
  constexpr int x = 3;
  constexpr auto p = &a + 1;
  constexpr auto element = a + 1;
  constexpr auto scalar = &x + 1;
  return (p - &a != 1) + (element - a != 1) + (scalar - &x != 1);
}
