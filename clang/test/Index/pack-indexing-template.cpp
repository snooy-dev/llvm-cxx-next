template<int I, class... T> constexpr auto pick(T... values) -> T...[I] {
  return values...[I];
}
static_assert(pick<1>(1, 2L) == 2 && pick<0>(3, 4L, 5) == 3);

// RUN: c-index-test -cursor-at=%s:1:49 -cursor-at=%s:1:65 -cursor-at=%s:1:70 \
// RUN:   -cursor-at=%s:2:10 -cursor-at=%s:2:20 -std=c++26 \
// RUN:   -fno-delayed-template-parsing %s | FileCheck %s --check-prefix=CURSOR
// CURSOR: 1:49 TypeRef=T:1:26 Extent=[1:49 - 1:50]
// CURSOR: 1:65 TypeRef=T:1:26 Extent=[1:65 - 1:66]
// CURSOR: 1:70 DeclRefExpr=I:1:14 Extent=[1:70 - 1:71]
// CURSOR: 2:10 DeclRefExpr=values:1:54 Extent=[2:10 - 2:16]
// CURSOR: 2:20 DeclRefExpr=I:1:14 Extent=[2:20 - 2:21]

// RUN: c-index-test -file-refs-at=%s:1:26 -file-refs-at=%s:1:65 \
// RUN:   -file-refs-at=%s:1:14 -file-refs-at=%s:1:70 -file-refs-at=%s:2:20 \
// RUN:   -file-refs-at=%s:1:54 -file-refs-at=%s:2:10 \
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
