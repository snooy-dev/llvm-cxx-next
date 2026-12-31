// RUN: %clang_cc1 -std=c++26 -triple x86_64-unknown-linux-gnu -emit-llvm -o - %s | FileCheck %s
// RUN: %clang_cc1 -std=c++26 -triple x86_64-pc-windows-msvc -emit-llvm -o - %s | FileCheck %s

struct Payload {
  Payload();
  ~Payload();
  int value;
};
union Slot {
  Payload payload;
  int tag;
};

// CHECK-LABEL: define{{.*}} i32 @use(
// CHECK-NOT: call
// CHECK: store i32 42,
// CHECK-NOT: call
// CHECK: ret i32
extern "C" int use() {
  Slot s;
  s.tag = 42;
  return s.tag;
}
