template<int I, class... T> constexpr auto pick(T... values) -> T...[I] {
  return values...[I];
}
static_assert(pick<1>(1, 2L) == 2 && pick<0>(3, 4L, 5) == 3);

template<int N, class... U> auto select(U... args);
template<int I, class... T> auto select(T... values) {
  return values...[I];
}
template auto select<0, int>(int);
template<> auto select<0, long>(long value) { return value; }

template<int I, class... T> auto forward() -> T...[I];

template<int I, class... T> struct Derived : T...[I] {};
struct Base {};
Derived<1, int, Base> derived;

// RUN: %clang_cc1 -std=c++26 -emit-pch %s -o %t.pch
// RUN: c-index-test -test-load-tu %t.pch all | FileCheck %s --check-prefix=PCH
// PCH: FunctionTemplate=forward:13:34 Extent=[13:1 - 13:54]
// PCH: TypeRef=T:13:26 Extent=[13:47 - 13:48]
// PCH-NEXT: DeclRefExpr=I:13:14 Extent=[13:52 - 13:53]
// PCH: C++ base class specifier=T...[I]:0:0 [access=public isVirtual=false] Extent=[15:46 - 15:53]
// PCH-NEXT: TypeRef=T:15:26 Extent=[15:46 - 15:47]
// PCH-NEXT: DeclRefExpr=I:15:14 Extent=[15:51 - 15:52]

// RUN: c-index-test -cursor-at=%s:1:49 -cursor-at=%s:1:65 -cursor-at=%s:1:70 \
// RUN:   -cursor-at=%s:2:10 -cursor-at=%s:2:20 -cursor-at=%s:7:41 \
// RUN:   -cursor-at=%s:8:20 -cursor-at=%s:11:17 -cursor-at=%s:11:54 \
// RUN:   -cursor-at=%s:13:34 -cursor-at=%s:13:47 -cursor-at=%s:13:52 \
// RUN:   -cursor-at=%s:15:46 -cursor-at=%s:15:47 -cursor-at=%s:15:51 \
// RUN:   -std=c++26 -fno-delayed-template-parsing %s | FileCheck %s --check-prefix=CURSOR
// CURSOR: 1:49 TypeRef=T:1:26 Extent=[1:49 - 1:50]
// CURSOR: 1:65 TypeRef=T:1:26 Extent=[1:65 - 1:66]
// CURSOR: 1:70 DeclRefExpr=I:1:14 Extent=[1:70 - 1:71]
// CURSOR: 2:10 DeclRefExpr=values:1:54 Extent=[2:10 - 2:16]
// CURSOR: 2:20 DeclRefExpr=I:1:14 Extent=[2:20 - 2:21]
// CURSOR: 7:41 TypeRef=T:7:26 Extent=[7:41 - 7:42]
// CURSOR: 8:20 DeclRefExpr=I:7:14 Extent=[8:20 - 8:21]
// CURSOR: 11:17 FunctionDecl=select:11:17 (Definition) [Specialization of select:6:34]
// CURSOR: 11:54 DeclRefExpr=value:11:38 Extent=[11:54 - 11:59]
// CURSOR: 13:34 FunctionTemplate=forward:13:34 Extent=[13:1 - 13:54]
// CURSOR: 13:47 TypeRef=T:13:26 Extent=[13:47 - 13:48]
// CURSOR: 13:52 DeclRefExpr=I:13:14 Extent=[13:52 - 13:53]
// CURSOR: 15:46 TypeRef=T:15:26 Extent=[15:46 - 15:47]
// CURSOR: 15:46 C++ base class specifier=T...[I]:0:0 [access=public isVirtual=false] Extent=[15:46 - 15:53]
// CURSOR: 15:51 DeclRefExpr=I:15:14 Extent=[15:51 - 15:52]

// RUN: c-index-test -test-annotate-tokens=%s:1:65:2:22 -std=c++26 \
// RUN:   -fno-delayed-template-parsing %s | FileCheck %s --check-prefix=TOK
// TOK: Identifier: "T" [1:65 - 1:66] TypeRef=T:1:26
// TOK: Identifier: "I" [1:70 - 1:71] DeclRefExpr=I:1:14
// TOK: Identifier: "values" [2:10 - 2:16] DeclRefExpr=values:1:54
// TOK: Identifier: "I" [2:20 - 2:21] DeclRefExpr=I:1:14

// RUN: c-index-test -file-refs-at=%s:1:26 -file-refs-at=%s:1:65 \
// RUN:   -file-refs-at=%s:1:14 -file-refs-at=%s:1:70 -file-refs-at=%s:2:20 \
// RUN:   -file-refs-at=%s:1:54 -file-refs-at=%s:2:10 \
// RUN:   -file-refs-at=%s:8:20 -file-refs-at=%s:13:52 \
// RUN:   -file-refs-at=%s:15:26 -file-refs-at=%s:15:46 \
// RUN:   -file-refs-at=%s:15:14 -file-refs-at=%s:15:51 \
// RUN:   -std=c++26 -fno-delayed-template-parsing %s | FileCheck %s --check-prefix=REF
// REF: TemplateTypeParameter=T:1:26 (Definition)
// REF-NEXT: TemplateTypeParameter=T:1:26 (Definition) =[1:26 - 1:27]
// REF-NEXT: TypeRef=T:1:26 =[1:49 - 1:50]
// REF-NEXT: TypeRef=T:1:26 =[1:65 - 1:66]
// REF-NEXT: TypeRef=T:1:26
// REF-NEXT: TemplateTypeParameter=T:1:26 (Definition) =[1:26 - 1:27]
// REF-NEXT: TypeRef=T:1:26 =[1:49 - 1:50]
// REF-NEXT: TypeRef=T:1:26 =[1:65 - 1:66]
// REF-NEXT: NonTypeTemplateParameter=I:1:14 (Definition)
// REF-NEXT: NonTypeTemplateParameter=I:1:14 (Definition) =[1:14 - 1:15]
// REF-NEXT: DeclRefExpr=I:1:14 =[1:70 - 1:71]
// REF-NEXT: DeclRefExpr=I:1:14 =[2:20 - 2:21]
// REF-NEXT: DeclRefExpr=I:1:14
// REF-NEXT: NonTypeTemplateParameter=I:1:14 (Definition) =[1:14 - 1:15]
// REF-NEXT: DeclRefExpr=I:1:14 =[1:70 - 1:71]
// REF-NEXT: DeclRefExpr=I:1:14 =[2:20 - 2:21]
// REF-NEXT: DeclRefExpr=I:1:14
// REF-NEXT: NonTypeTemplateParameter=I:1:14 (Definition) =[1:14 - 1:15]
// REF-NEXT: DeclRefExpr=I:1:14 =[1:70 - 1:71]
// REF-NEXT: DeclRefExpr=I:1:14 =[2:20 - 2:21]
// REF-NEXT: ParmDecl=values:1:54 (Definition)
// REF-NEXT: ParmDecl=values:1:54 (Definition) =[1:54 - 1:60]
// REF-NEXT: DeclRefExpr=values:1:54 =[2:10 - 2:16]
// REF-NEXT: DeclRefExpr=values:1:54
// REF-NEXT: ParmDecl=values:1:54 (Definition) =[1:54 - 1:60]
// REF-NEXT: DeclRefExpr=values:1:54 =[2:10 - 2:16]
// REF-NEXT: DeclRefExpr=I:7:14
// REF-NEXT: NonTypeTemplateParameter=I:7:14 (Definition) =[7:14 - 7:15]
// REF-NEXT: DeclRefExpr=I:7:14 =[8:20 - 8:21]
// REF-NEXT: DeclRefExpr=I:13:14
// REF-NEXT: NonTypeTemplateParameter=I:13:14 (Definition) =[13:14 - 13:15]
// REF-NEXT: DeclRefExpr=I:13:14 =[13:52 - 13:53]
// REF-NEXT: TemplateTypeParameter=T:15:26 (Definition)
// REF-NEXT: TemplateTypeParameter=T:15:26 (Definition) =[15:26 - 15:27]
// REF-NEXT: TypeRef=T:15:26 =[15:46 - 15:47]
// REF-NEXT: TypeRef=T:15:26
// REF-NEXT: TemplateTypeParameter=T:15:26 (Definition) =[15:26 - 15:27]
// REF-NEXT: TypeRef=T:15:26 =[15:46 - 15:47]
// REF-NEXT: NonTypeTemplateParameter=I:15:14 (Definition)
// REF-NEXT: NonTypeTemplateParameter=I:15:14 (Definition) =[15:14 - 15:15]
// REF-NEXT: DeclRefExpr=I:15:14 =[15:51 - 15:52]
// REF-NEXT: DeclRefExpr=I:15:14
// REF-NEXT: NonTypeTemplateParameter=I:15:14 (Definition) =[15:14 - 15:15]
// REF-NEXT: DeclRefExpr=I:15:14 =[15:51 - 15:52]
