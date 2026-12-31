template<int I, class... T> using At = T...[I];
template<class... T> auto first(T... values) {
  return values...[0];
}
At<0, int, long> n = first(1, 2L);
template<class... T> auto total(T... values) {
  return (values + ...);
}
auto sum = total(1, 2L);

// RUN: c-index-test -test-load-source all -std=c++26 -fno-delayed-template-parsing %s \
// RUN:   | FileCheck %s
// RUN: %clang_cc1 -std=c++26 -emit-pch %s -o %t.pch
// RUN: c-index-test -test-load-tu %t.pch all | FileCheck %s
// CHECK: TypeAliasTemplateDecl=At:1:29 (Definition) Extent=[1:1 - 1:47]
// CHECK: TypeAliasDecl=At:1:35 (Definition) Extent=[1:29 - 1:47]
// CHECK-NEXT: TypeRef=T:1:26 Extent=[1:40 - 1:41]
// CHECK-NEXT: DeclRefExpr=I:1:14 Extent=[1:45 - 1:46]
// CHECK: PackIndexingExpr= Extent=[3:10 - 3:22]
// CHECK-NEXT: DeclRefExpr=values:2:38 Extent=[3:10 - 3:16]
// CHECK: IntegerLiteral= Extent=[3:20 - 3:21]

// RUN: c-index-test -test-annotate-tokens=%s:1:40:3:22 -std=c++26 \
// RUN:   -fno-delayed-template-parsing %s | FileCheck %s --check-prefix=TOK
// TOK: Identifier: "T" [1:40 - 1:41] TypeRef=T:1:26
// TOK-NEXT: Punctuation: "..." [1:41 - 1:44] TypeAliasDecl=At:1:35
// TOK-NEXT: Punctuation: "[" [1:44 - 1:45] TypeAliasDecl=At:1:35
// TOK-NEXT: Identifier: "I" [1:45 - 1:46] DeclRefExpr=I:1:14
// TOK-NEXT: Punctuation: "]" [1:46 - 1:47] TypeAliasDecl=At:1:35
// TOK: Identifier: "values" [3:10 - 3:16] DeclRefExpr=values:2:38
// TOK-NEXT: Punctuation: "..." [3:16 - 3:19] PackIndexingExpr=
// TOK-NEXT: Punctuation: "[" [3:19 - 3:20] PackIndexingExpr=
// TOK-NEXT: Literal: "0" [3:20 - 3:21] IntegerLiteral=
// TOK-NEXT: Punctuation: "]" [3:21 - 3:22] PackIndexingExpr=

// RUN: c-index-test -file-refs-at=%s:1:26 -file-refs-at=%s:1:40 \
// RUN:   -file-refs-at=%s:1:14 -file-refs-at=%s:1:45 \
// RUN:   -file-refs-at=%s:2:38 -file-refs-at=%s:3:10 \
// RUN:   -file-refs-at=%s:6:38 -file-refs-at=%s:7:11 \
// RUN:   -std=c++26 -fno-delayed-template-parsing %s | FileCheck %s --check-prefix=REF
// REF: TemplateTypeParameter=T:1:26 (Definition) =[1:26 - 1:27]
// REF-NEXT: TypeRef=T:1:26 =[1:40 - 1:41]
// REF-NEXT: TypeRef=T:1:26
// REF-NEXT: TemplateTypeParameter=T:1:26 (Definition) =[1:26 - 1:27]
// REF-NEXT: TypeRef=T:1:26 =[1:40 - 1:41]
// REF-NEXT: NonTypeTemplateParameter=I:1:14 (Definition)
// REF-NEXT: NonTypeTemplateParameter=I:1:14 (Definition) =[1:14 - 1:15]
// REF-NEXT: DeclRefExpr=I:1:14 =[1:45 - 1:46]
// REF-NEXT: DeclRefExpr=I:1:14
// REF-NEXT: NonTypeTemplateParameter=I:1:14 (Definition) =[1:14 - 1:15]
// REF-NEXT: DeclRefExpr=I:1:14 =[1:45 - 1:46]
// REF-NEXT: ParmDecl=values:2:38 (Definition)
// REF-NEXT: ParmDecl=values:2:38 (Definition) =[2:38 - 2:44]
// REF-NEXT: DeclRefExpr=values:2:38 =[3:10 - 3:16]
// REF-NEXT: DeclRefExpr=values:2:38
// REF-NEXT: ParmDecl=values:2:38 (Definition) =[2:38 - 2:44]
// REF-NEXT: DeclRefExpr=values:2:38 =[3:10 - 3:16]
// REF-NEXT: ParmDecl=values:6:38 (Definition)
// REF-NEXT: ParmDecl=values:6:38 (Definition) =[6:38 - 6:44]
// REF-NEXT: DeclRefExpr=values:6:38 =[7:11 - 7:17]
// REF-NEXT: DeclRefExpr=values:6:38
// REF-NEXT: ParmDecl=values:6:38 (Definition) =[6:38 - 6:44]
// REF-NEXT: DeclRefExpr=values:6:38 =[7:11 - 7:17]
