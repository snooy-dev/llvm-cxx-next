int sum() {
  int n = 0;
  template for (auto i : {1, 2}) { n += i; }
  return n;
}

struct Pair { int a, b; };
int more(Pair p) {
  int n = 0;
  template for (auto i : p) { n += i; }
  template for (auto i : {}) { n += i; }
  template for (int x = n; auto i : {x}) { n += i; }
  for (int i = 1; i <= 2; ++i) { n += i; }
  return n;
}

template <class T> int dependent(T t) {
  int n = 0;
  template for (auto i : t) { n += i; }
  return n;
}

// RUN: c-index-test -file-refs-at=%s:2:7 -file-refs-at=%s:3:36 \
// RUN:   -file-refs-at=%s:9:7 -file-refs-at=%s:10:26 \
// RUN:   -std=c++26 -fno-delayed-template-parsing %s | FileCheck %s --check-prefix=REF
// REF: VarDecl=n:2:7 (Definition) =[2:7 - 2:8]
// REF-NEXT: DeclRefExpr=n:2:7 =[3:36 - 3:37]
// REF-NEXT: DeclRefExpr=n:2:7 =[4:10 - 4:11]
// REF-NEXT: DeclRefExpr=n:2:7
// REF-NEXT: VarDecl=n:2:7 (Definition) =[2:7 - 2:8]
// REF-NEXT: DeclRefExpr=n:2:7 =[3:36 - 3:37]
// REF-NEXT: DeclRefExpr=n:2:7 =[4:10 - 4:11]
// REF-NEXT: VarDecl=n:9:7 (Definition)
// REF-NEXT: VarDecl=n:9:7 (Definition) =[9:7 - 9:8]
// REF-NEXT: DeclRefExpr=n:9:7 =[10:31 - 10:32]
// REF-NEXT: DeclRefExpr=n:9:7 =[11:32 - 11:33]
// REF-NEXT: DeclRefExpr=n:9:7 =[12:25 - 12:26]
// REF-NEXT: DeclRefExpr=n:9:7 =[12:44 - 12:45]
// REF-NEXT: DeclRefExpr=n:9:7 =[13:34 - 13:35]
// REF-NEXT: DeclRefExpr=n:9:7 =[14:10 - 14:11]
// REF-NEXT: DeclRefExpr=p:8:15
// REF-NEXT: ParmDecl=p:8:15 (Definition) =[8:15 - 8:16]
// REF-NEXT: DeclRefExpr=p:8:15 =[10:26 - 10:27]
// REF-NOT: DeclRefExpr=p:

// RUN: c-index-test -test-load-source all -std=c++26 -fno-delayed-template-parsing %s \
// RUN:   | FileCheck %s --implicit-check-not=DeclRefExpr=__u
// RUN: %clang_cc1 -std=c++26 -emit-pch %s -o %t.pch
// RUN: c-index-test -test-load-tu %t.pch all | FileCheck %s --implicit-check-not=DeclRefExpr=__u
// CHECK: VarDecl=i:3:22 (Definition)
// CHECK: DeclRefExpr=n:2:7 Extent=[3:36 - 3:37]
// CHECK-NEXT: DeclRefExpr=i:3:22 Extent=[3:41 - 3:42]
// CHECK-NOT: DeclRefExpr=n:2:7 Extent=[3:
// CHECK: DeclRefExpr=p:8:15 Extent=[10:26 - 10:27]
// CHECK: DeclRefExpr=n:9:7 Extent=[10:31 - 10:32]
// CHECK-NEXT: DeclRefExpr=i:10:22 Extent=[10:36 - 10:37]
// CHECK: DeclRefExpr=x:12:21 Extent=[12:38 - 12:39]
// CHECK: DeclRefExpr=t:17:36 Extent=[19:26 - 19:27]
// CHECK: DeclRefExpr=n:18:7 Extent=[19:31 - 19:32]
// CHECK-NEXT: DeclRefExpr=i:19:22 Extent=[19:36 - 19:37]

// RUN: c-index-test -test-annotate-tokens=%s:3:3:3:45 -std=c++26 \
// RUN:   -fno-delayed-template-parsing %s | FileCheck %s --check-prefix=TOK
// TOK: Identifier: "i" [3:22 - 3:23] VarDecl=i:3:22
// TOK: Identifier: "n" [3:36 - 3:37] DeclRefExpr=n:2:7
// TOK: Identifier: "i" [3:41 - 3:42] DeclRefExpr=i:3:22
