// RUN: %clang_cc1 -std=c++26 -triple x86_64-unknown-linux-gnu -emit-llvm -o - %s | FileCheck %s
// RUN: %clang_cc1 -std=c++26 -triple x86_64-unknown-linux-gnu -fexperimental-new-constant-interpreter -emit-llvm -o - %s | FileCheck %s

extern "C" void consume(const int &);

// CHECK-LABEL: define {{.*}}void @test(
// CHECK: [[X:%.*]] = alloca i32
// CHECK: [[R:%.*]] = alloca ptr
// CHECK: store ptr [[X]], ptr [[R]]
// CHECK: [[ADDR:%.*]] = load ptr, ptr [[R]]
// CHECK: call void @consume(ptr {{.*}}[[ADDR]])
// CHECK: [[CAPTURE:%.*]] = load ptr, ptr [[R]]
// CHECK: store ptr [[CAPTURE]], ptr
extern "C" void test() {
  constexpr int x = 5;
  constexpr const int &r = x;
  consume(r);
  [&] { consume(r); }();
}

constexpr const int &pick(const int &a, const int &b) {
  if consteval {
    return a;
  } else {
    return b;
  }
}

// CHECK-LABEL: define {{.*}}void @subobject(
// CHECK: [[A:%.*]] = alloca [2 x i32]
// CHECK-NOT: call {{.*}}pick
// CHECK: [[ELEMENT:%.*]] = getelementptr inbounds {{.*}}i8, ptr [[A]], i64 4
// CHECK: store ptr [[ELEMENT]], ptr
// CHECK: call void @consume(
extern "C" void subobject() {
  constexpr int a[] = {1, 2};
  constexpr const int &r = pick(a[1], a[0]);
  static_assert(r == 2);
  consume(r);
}

extern "C" void use(const int *);

// CHECK-LABEL: define {{.*}}void @addresses(
// CHECK: [[N:%.*]] = alloca i32
// CHECK: [[X:%.*]] = alloca i32
// CHECK-NOT: call {{.*}}pick
// CHECK: store ptr [[N]], ptr
// CHECK: store ptr [[N]], ptr [[P:%.*]]
// CHECK: getelementptr inbounds {{.*}}i8, ptr [[X]], i64 4
// CHECK: [[PTR:%.*]] = load ptr, ptr [[P]]
// CHECK: call void @use(ptr {{.*}}[[PTR]])
extern "C" void addresses(int n) {
  constexpr int x = 5;
  const int &alias = pick(n, x);
  constexpr auto p = &alias;
  constexpr auto past = &x + 1;
  use(p);
  use(past);
}
