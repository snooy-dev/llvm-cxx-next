//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// This file provides utilities for designated initializers.
///
//===----------------------------------------------------------------------===//

#include "DesignatedInitializers.h"
#include "clang/AST/DeclCXX.h"
#include "clang/AST/Type.h"
#include "clang/Lex/Preprocessor.h"
#include "llvm/ADT/ScopeExit.h"
#include "llvm/ADT/SmallVector.h"

namespace clang::tidy::utils {

/// Returns true if Name is reserved, like _Foo or __Vector_base.
static inline bool isReservedName(StringRef Name) {
  // This doesn't catch all cases, but the most common.
  return Name.size() >= 2 && Name[0] == '_' &&
         (isUppercase(Name[1]) || Name[1] == '_');
}

namespace {

bool canDesignate(const FieldDecl &Field, const IdentifierInfo *II,
                  SourceLocation Loc, Preprocessor &PP, bool Nested) {
  if (const auto *MI = PP.getMacroDefinitionAtLoc(II, Loc).getMacroInfo())
    if (MI->isObjectLike())
      return false;
  if (!II->isPlaceholder() || !PP.getLangOpts().CPlusPlus)
    return true;

  // A name-independent field can only be designated directly in standard C++.
  if (Nested && PP.getLangOpts().CPlusPlus26)
    return false;

  // Lookup also sees omitted fields and members of anonymous unions.
  const DeclContext *DC = Field.getParent();
  while (const auto *RD = dyn_cast<RecordDecl>(DC)) {
    if (!RD->isAnonymousStructOrUnion())
      break;
    DC = RD->getParent();
  }
  return llvm::count_if(DC->lookup(II), [](const NamedDecl *D) {
           return isa<FieldDecl, IndirectFieldDecl>(D);
         }) == 1;
}

// Helper class to iterate over the designator names of an aggregate type.
//
// For an array type, yields [0], [1], [2]...
// For aggregate classes, yields null for each base, then .field1, .field2,
// ...
class AggregateDesignatorNames {
public:
  AggregateDesignatorNames(QualType T) {
    if (!T.isNull()) {
      T = T.getCanonicalType();
      if (T->isArrayType()) {
        IsArray = true;
        Valid = true;
        return;
      }
      if (const RecordDecl *RD = T->getAsRecordDecl()) {
        Valid = true;
        FieldsIt = RD->field_begin();
        FieldsEnd = RD->field_end();
        if (const auto *CRD = dyn_cast<CXXRecordDecl>(RD)) {
          BasesIt = CRD->bases_begin();
          BasesEnd = CRD->bases_end();
          Valid = CRD->isAggregate();
        }
        OneField = Valid && BasesIt == BasesEnd && FieldsIt != FieldsEnd &&
                   std::next(FieldsIt) == FieldsEnd;
      }
    }
  }
  // Returns false if the type was not an aggregate.
  operator bool() const { return Valid; }
  // Advance to the next element in the aggregate.
  void next() {
    if (IsArray)
      ++Index;
    else if (BasesIt != BasesEnd)
      ++BasesIt;
    else if (FieldsIt != FieldsEnd)
      ++FieldsIt;
  }
  // Print the designator to Out.
  // Returns false if we could not produce a designator for this element.
  bool append(std::string &Out, bool ForSubobject, Preprocessor *PP,
              SourceLocation Loc) const {
    if (IsArray) {
      Out.push_back('[');
      Out.append(std::to_string(Index));
      Out.push_back(']');
      return true;
    }
    if (BasesIt != BasesEnd)
      return false; // Bases can't be designated. Should we make one up?
    if (FieldsIt != FieldsEnd) {
      StringRef FieldName;
      if (const IdentifierInfo *II = FieldsIt->getIdentifier()) {
        if (PP && !canDesignate(**FieldsIt, II, Loc, *PP,
                                ForSubobject || !Out.empty()))
          return false;
        FieldName = II->getName();
      }

      // For certain objects, their subobjects may be named directly.
      if (ForSubobject &&
          (FieldsIt->isAnonymousStructOrUnion() ||
           // std::array<int,3> x = {1,2,3}. Designators not strictly valid!
           (OneField && isReservedName(FieldName))))
        return true;

      if (!FieldName.empty() && !isReservedName(FieldName)) {
        Out.push_back('.');
        Out.append(FieldName.begin(), FieldName.end());
        return true;
      }
      return false;
    }
    return false;
  }

private:
  bool Valid = false;
  bool IsArray = false;
  bool OneField = false; // e.g. std::array { T __elements[N]; }
  unsigned Index = 0;
  CXXRecordDecl::base_class_const_iterator BasesIt = nullptr;
  CXXRecordDecl::base_class_const_iterator BasesEnd = nullptr;
  RecordDecl::field_iterator FieldsIt;
  RecordDecl::field_iterator FieldsEnd;
};

} // namespace

// Collect designator labels describing the elements of an init list.
//
// This function contributes the designators of some (sub)object, which is
// represented by the semantic InitListExpr Sem.
// This includes any nested subobjects, but *only* if they are part of the
// same original syntactic init list (due to brace elision). In other words,
// it may descend into subobjects but not written init-lists.
//
// For example: struct Outer { Inner a,b; }; struct Inner { int x, y; }
//              Outer o{{1, 2}, 3};
// This function will be called with Sem = { {1, 2}, {3, ImplicitValue} }
// It should generate designators '.a:' and '.b.x:'.
// '.a:' is produced directly without recursing into the written sublist.
// (The written sublist will have a separate collectDesignators() call later).
// Recursion with path '.b' and Sem = {3, ImplicitValue} produces '.b.x:'.
static void collectDesignators(
    const InitListExpr *Sem, llvm::DenseMap<SourceLocation, std::string> &Out,
    SmallVectorImpl<const AggregateDesignatorNames *> &Path, Preprocessor *PP) {
  if (!Sem || Sem->isTransparent())
    return;
  assert(Sem->isSemanticForm());

  // The elements of the semantic form all correspond to direct subobjects of
  // the aggregate type. `Fields` iterates over these subobject names.
  AggregateDesignatorNames Fields(Sem->getType());
  if (!Fields)
    return;
  Path.push_back(&Fields);
  const llvm::scope_exit Pop([&] { Path.pop_back(); });
  for (const Expr *Init : Sem->inits()) {
    const llvm::scope_exit Next([&] { Fields.next(); });
    // Skip for a broken initializer or if it is a "hole" in a subobject that
    // was not explicitly initialized.
    if (!Init || isa<ImplicitValueInitExpr>(Init))
      continue;

    const auto *BraceElidedSubobject = dyn_cast<InitListExpr>(Init);
    if (BraceElidedSubobject && BraceElidedSubobject->isExplicit())
      BraceElidedSubobject = nullptr; // there were braces!

    if (BraceElidedSubobject) {
      // If the braces were elided, this aggregate subobject is initialized
      // inline in the same syntactic list.
      // Descend into the semantic list describing the subobject.
      collectDesignators(BraceElidedSubobject, Out, Path, PP);
      continue;
    }

    // Macros can change between initializers that share a designator prefix.
    // Check the entire path at the point where it would be inserted.
    const SourceLocation Loc = Init->getBeginLoc();
    std::string Designator;
    if (llvm::all_of(Path, [&](const AggregateDesignatorNames *Part) {
          return Part->append(Designator, Part != &Fields, PP, Loc);
        }))
      Out.try_emplace(Loc, std::move(Designator));
  }
}

llvm::DenseMap<SourceLocation, std::string>
getUnwrittenDesignators(const InitListExpr *Syn, Preprocessor *PP) {
  // Traverse the semantic form to find the designators.
  // We use their SourceLocation to correlate with the syntactic form later.
  llvm::DenseMap<SourceLocation, std::string> Designators;
  SmallVector<const AggregateDesignatorNames *, 4> Path;
  collectDesignators(Syn->isSemanticForm() ? Syn : Syn->getSemanticForm(),
                     Designators, Path, PP);
  return Designators;
}

} // namespace clang::tidy::utils
