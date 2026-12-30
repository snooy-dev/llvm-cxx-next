//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#ifndef LLVM_CLANG_TOOLS_EXTRA_CLANG_TIDY_READABILITY_IMPLICITBOOLCONVERSIONCHECK_H
#define LLVM_CLANG_TOOLS_EXTRA_CLANG_TIDY_READABILITY_IMPLICITBOOLCONVERSIONCHECK_H

#include "../ClangTidyCheck.h"
#include "llvm/ADT/DenseMap.h"
#include "llvm/ADT/SmallVector.h"

namespace clang::tidy::readability {

/// Checks for use of implicit bool conversions in expressions.
///
/// For the user-facing documentation see:
/// https://clang.llvm.org/extra/clang-tidy/checks/readability/implicit-bool-conversion.html
class ImplicitBoolConversionCheck : public ClangTidyCheck {
public:
  ImplicitBoolConversionCheck(StringRef Name, ClangTidyContext *Context);
  bool isLanguageVersionSupported(const LangOptions &LangOpts) const override {
    return LangOpts.Bool || LangOpts.C99;
  }
  void storeOptions(ClangTidyOptions::OptionMap &Opts) override;
  void registerMatchers(ast_matchers::MatchFinder *Finder) override;
  void check(const ast_matchers::MatchFinder::MatchResult &Result) override;
  void onEndOfTranslationUnit() override;

private:
  struct ExpansionConversion {
    const CXXExpansionStmtDecl *Expansion;
    const ImplicitCastExpr *Cast;
    const Stmt *Parent;
    QualType OtherType;
    unsigned Count = 0;
    bool Consistent = true;
    bool MixedDirections = false;
    bool CanFix = true;
    SmallVector<FixItHint, 2> Fixes = {};
  };
  llvm::DenseMap<SourceLocation, ExpansionConversion> ExpansionConversions;

  bool shouldIgnoreCastToBool(const ImplicitCastExpr *Cast,
                              ASTContext &Context) const;
  SmallVector<FixItHint, 2> getFixes(const ImplicitCastExpr *Cast,
                                     const Stmt *Parent, QualType OtherType,
                                     ASTContext &Context) const;
  void diagnose(SourceLocation Loc, bool ToBool, QualType OtherType,
                ArrayRef<FixItHint> Fixes);

  const bool AllowIntegerConditions;
  const bool AllowPointerConditions;
  const bool AllowLogicalOperatorConversion;
  const bool UseUpperCaseLiteralSuffix;
};

} // namespace clang::tidy::readability

#endif // LLVM_CLANG_TOOLS_EXTRA_CLANG_TIDY_READABILITY_IMPLICITBOOLCONVERSIONCHECK_H
