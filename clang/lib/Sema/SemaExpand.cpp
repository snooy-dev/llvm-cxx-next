//===-- SemaExpand.cpp - Semantic Analysis for Expansion Statements--------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
//
//  This file implements semantic analysis for C++26 expansion statements,
//  aka 'template for'.
//
//===----------------------------------------------------------------------===//

#include "clang/AST/DeclCXX.h"
#include "clang/AST/ExprCXX.h"
#include "clang/AST/StmtCXX.h"
#include "clang/Lex/Preprocessor.h"
#include "clang/Sema/EnterExpressionEvaluationContext.h"
#include "clang/Sema/Lookup.h"
#include "clang/Sema/Overload.h"
#include "clang/Sema/Sema.h"
#include "clang/Sema/SemaProxy.h"
#include "clang/Sema/Template.h"
#include "clang/Sema/TemplateDeduction.h"
#include "llvm/ADT/ScopeExit.h"

using namespace clang;

namespace {
struct IterableExpansionStmtData {
  /// When we try to determine whether an expansion statement is iterating, the
  /// result can be
  ///
  ///   1. it is not iterating (it could still be destructuring; we don't
  ///      know that yet);
  ///
  ///   2. there was a hard error (e.g. we determined that it is iterating,
  ///      but begin() is deleted);
  ///
  ///   3. it is iterating, and there was no error.
  enum class IsIterableResult {
    NotIterable, ///< Not iterable, but also not invalid.
    Error,       ///< Ill-formed.
    Iterable,    ///< Iterable (and there was no error).
  };

  DeclStmt *RangeDecl = nullptr;
  DeclStmt *BeginDecl = nullptr;
  IsIterableResult TheState = IsIterableResult::NotIterable;

  bool isIterable() const { return TheState == IsIterableResult::Iterable; }
  bool hasError() { return TheState == IsIterableResult::Error; }
};
} // namespace

// Build a 'DeclRefExpr' designating the template parameter that is used as
// the expansion index
static DeclRefExpr *BuildIndexDRE(Sema &S, CXXExpansionStmtDecl *ESD) {
  return S.BuildDeclRefExpr(ESD->getIndexTemplateParm(),
                            S.Context.getPointerDiffType(), VK_PRValue,
                            ESD->getBeginLoc());
}

static bool FinalizeExpansionVar(Sema &S, VarDecl *ExpansionVar,
                                 ExprResult Initializer) {
  if (Initializer.isInvalid()) {
    S.ActOnInitializerError(ExpansionVar);
    return true;
  }

  S.AddInitializerToDecl(ExpansionVar, Initializer.get(), /*DirectInit=*/false);
  return ExpansionVar->isInvalidDecl();
}

static auto InitListContainsPack(const InitListExpr *ILE) {
  return llvm::any_of(ILE->inits(),
                      [](const Expr *E) { return isa<PackExpansionExpr>(E); });
}

static const InitListExpr *
GetEnumeratingInitList(const CXXExpansionStmtPattern *Pattern) {
  assert(Pattern->isEnumerating());
  // The initializer can be wrapped in an ExprWithCleanups.
  const Expr *Init = Pattern->getExpansionVariable()->getInit();
  return cast<CXXExpansionSelectExpr>(Init->IgnoreImpCasts())->getRangeExpr();
}

static bool HasDependentSize(const DeclContext *CurContext,
                             const CXXExpansionStmtPattern *Pattern) {
  switch (Pattern->getKind()) {
  case CXXExpansionStmtPattern::ExpansionStmtKind::Enumerating:
    return InitListContainsPack(GetEnumeratingInitList(Pattern));

  case CXXExpansionStmtPattern::ExpansionStmtKind::Iterating:
    // Evaluate the distance only after substituting the range initializer.
    assert(CurContext->isExpansionStmt());
    return CurContext->getParent()->isDependentContext();

  case CXXExpansionStmtPattern::ExpansionStmtKind::Dependent:
    return true;

  case CXXExpansionStmtPattern::ExpansionStmtKind::Destructuring:
    return false;
  }

  llvm_unreachable("invalid pattern kind");
}

static IterableExpansionStmtData TryBuildIterableExpansionStmtInitializer(
    Sema &S, Expr *ExpansionInitializer, SourceLocation ColonLoc,
    bool VarIsConstexpr,
    ArrayRef<MaterializeTemporaryExpr *> LifetimeExtendTemps) {
  IterableExpansionStmtData Data;

  // C++26 [stmt.expand]p3: An expression is expansion-iterable if it does not
  // have array type [...]
  QualType Ty = ExpansionInitializer->getType().getNonReferenceType();
  if (Ty->isArrayType())
    return Data;

  // Lookup member and ADL 'begin()'/'end()'. Only check if they exist; even if
  // they're deleted, inaccessible, etc., this is still an iterating expansion
  // statement, albeit an ill-formed one.
  DeclarationNameInfo BeginName(&S.PP.getIdentifierTable().get("begin"),
                                ColonLoc);
  DeclarationNameInfo EndName(&S.PP.getIdentifierTable().get("end"), ColonLoc);

  bool FoundBeginEnd = false;
  if (auto *Record = Ty->getAsCXXRecordDecl()) {
    LookupResult BeginLR(S, BeginName, Sema::LookupMemberName);
    LookupResult EndLR(S, EndName, Sema::LookupMemberName);
    FoundBeginEnd = S.LookupQualifiedName(BeginLR, Record) &&
                    S.LookupQualifiedName(EndLR, Record);
  }

  // If member lookup doesn't yield anything, try ADL.
  //
  // If overload resolution for 'begin()' *and* 'end()' succeeds (irrespective
  // of whether it results in a usable candidate), then assume this is an
  // iterating expansion statement.
  auto HasADLCandidate = [&](DeclarationName Name) {
    OverloadCandidateSet Candidates(ColonLoc, OverloadCandidateSet::CSK_Normal);
    OverloadCandidateSet::iterator Best;

    // [stmt.expand]p3: ADL uses the hypothetical named range, an lvalue
    // even when the expansion-initializer is a prvalue.
    OpaqueValueExpr Range(ColonLoc, Ty, VK_LValue);
    S.AddArgumentDependentLookupCandidates(Name, ColonLoc, &Range,
                                           /*ExplicitTemplateArgs=*/nullptr,
                                           Candidates);

    return Candidates.BestViableFunction(S, ColonLoc, Best) !=
           OR_No_Viable_Function;
  };

  if (!FoundBeginEnd && (!HasADLCandidate(BeginName.getName()) ||
                         !HasADLCandidate(EndName.getName())))
    return Data;

  auto Ctx = Sema::ExpressionEvaluationContext::PotentiallyEvaluated;
  if (VarIsConstexpr)
    Ctx = Sema::ExpressionEvaluationContext::ImmediateFunctionContext;
  EnterExpressionEvaluationContext ExprEvalCtx(S, Ctx);

  // The declarations should be attached to the parent decl context.
  Sema::ContextRAII CtxGuard(S, S.CurContext->getParent(),
                             /*NewThis=*/false);

  // We know that this is supposed to be an iterable expansion statement;
  // delegate to the for-range code to build the range/begin/end variables.
  //
  // Any failure at this point is a hard error.
  Data.TheState = IterableExpansionStmtData::IsIterableResult::Error;
  Scope *Scope = S.getCurScope();

  // By [stmt.expand]p5.2 (CWG3131), the declaration of 'range' is of the form
  //
  //     constexpr[opt] decltype(auto) range = (expansion-initializer);
  //
  // where 'constexpr' is present iff the for-range-declaration is 'constexpr'.
  StmtResult Var = S.BuildCXXForRangeRangeVar(
      Scope, S.ActOnParenExpr(ColonLoc, ColonLoc, ExpansionInitializer).get(),
      S.Context.getAutoType(DeducedKind::Undeduced, QualType(),
                            AutoTypeKeyword::DecltypeAuto),
      VarIsConstexpr);
  if (Var.isInvalid())
    return Data;

  // [stmt.expand]p5.2 (CWG3140): The keyword 'constexpr' is present in the
  // declarations of 'range', 'begin', and 'iter' if and only if 'constexpr' is
  // one of the decl-specifiers of the decl-specifier-seq of the
  // for-range-declaration.
  //
  // FIXME: As of CWG3140, we should only create 'begin' here, and not 'end',
  // but that requires another substantial refactor of the for-range code.
  auto *RangeVar = cast<DeclStmt>(Var.get());
  Sema::ForRangeBeginEndInfo Info = S.BuildCXXForRangeBeginEndVars(
      Scope, cast<VarDecl>(RangeVar->getSingleDecl()), ColonLoc,
      /*CoawaitLoc=*/{},
      /*LifetimeExtendTemps=*/{}, Sema::BFRK_Build, VarIsConstexpr);

  if (!Info.isValid())
    return Data;

  // At runtime, we only need to evaluate 'begin', whereas 'end' is only used at
  // compile-time; we'll rebuild the latter when we compute the expansion size,
  // so only build a DeclStmt for 'begin' here.
  StmtResult BeginStmt = S.ActOnDeclStmt(
      S.ConvertDeclToDeclGroup(Info.BeginVar), ColonLoc, ColonLoc);
  if (BeginStmt.isInvalid())
    return Data;

  S.ApplyForRangeOrExpansionStatementLifetimeExtension(
      cast<VarDecl>(RangeVar->getSingleDecl()), LifetimeExtendTemps);

  Data.BeginDecl = BeginStmt.getAs<DeclStmt>();
  Data.RangeDecl = RangeVar;
  Data.TheState = IterableExpansionStmtData::IsIterableResult::Iterable;
  return Data;
}

static StmtResult BuildDestructuringDecompositionDecl(
    Sema &S, Expr *ExpansionInitializer, SourceLocation ColonLoc,
    bool VarIsConstexpr,
    ArrayRef<MaterializeTemporaryExpr *> LifetimeExtendTemps) {
  auto Ctx = Sema::ExpressionEvaluationContext::PotentiallyEvaluated;
  if (VarIsConstexpr)
    Ctx = Sema::ExpressionEvaluationContext::ImmediateFunctionContext;
  EnterExpressionEvaluationContext ExprEvalCtx(S, Ctx);

  // The declarations should be attached to the parent decl context.
  Sema::ContextRAII CtxGuard(S, S.CurContext->getParent(),
                             /*NewThis=*/false);

  UnsignedOrNone Arity =
      S.GetDecompositionElementCount(ExpansionInitializer->getType(), ColonLoc);

  if (!Arity)
    return StmtError();

  QualType AutoRRef = S.Context.getAutoRRefDeductType();
  SmallVector<BindingDecl *> Bindings;
  for (unsigned I = 0; I < *Arity; ++I)
    Bindings.push_back(BindingDecl::Create(
        S.Context, S.CurContext, ColonLoc,
        S.getPreprocessor().getIdentifierInfo("__u" + std::to_string(I)),
        AutoRRef));

  TypeSourceInfo *TSI = S.Context.getTrivialTypeSourceInfo(AutoRRef);
  auto *DD =
      DecompositionDecl::Create(S.Context, S.CurContext, ColonLoc, ColonLoc,
                                ColonLoc, AutoRRef, TSI, SC_Auto, Bindings);

  if (VarIsConstexpr)
    DD->setConstexpr(true);

  S.ApplyForRangeOrExpansionStatementLifetimeExtension(DD, LifetimeExtendTemps);
  S.AddInitializerToDecl(DD, ExpansionInitializer, false);
  return S.ActOnDeclStmt(S.ConvertDeclToDeclGroup(DD), ColonLoc, ColonLoc);
}

CXXExpansionStmtDecl *
Sema::ActOnCXXExpansionStmtDecl(unsigned TemplateDepth,
                                SourceLocation TemplateKWLoc) {
  // Create a template parameter. This will be used to denote the index
  // of the element that we're instantiating. This type must be 'ptrdiff_t'
  // for iterating expansion statements ([stmt.expand]p5.2), so use that in
  // all cases.
  QualType ParmTy = Context.getPointerDiffType();
  TypeSourceInfo *ParmTI =
      Context.getTrivialTypeSourceInfo(ParmTy, TemplateKWLoc);

  auto *TParam = NonTypeTemplateParmDecl::Create(
      Context, Context.getTranslationUnitDecl(), TemplateKWLoc, TemplateKWLoc,
      TemplateDepth, /*Position=*/0, /*Id=*/nullptr, ParmTy,
      /*ParameterPack=*/false, ParmTI);

  return BuildCXXExpansionStmtDecl(CurContext, TemplateKWLoc, TParam);
}

CXXExpansionStmtDecl *
Sema::BuildCXXExpansionStmtDecl(DeclContext *Ctx, SourceLocation TemplateKWLoc,
                                NonTypeTemplateParmDecl *NTTP) {
  auto *Result =
      CXXExpansionStmtDecl::Create(Context, Ctx, TemplateKWLoc, NTTP);
  Ctx->addDecl(Result);
  return Result;
}

ExprResult Sema::ActOnCXXExpansionInitList(MultiExprArg SubExprs,
                                           SourceLocation LBraceLoc,
                                           SourceLocation RBraceLoc) {
  return new (Context) InitListExpr(Context, LBraceLoc, SubExprs, RBraceLoc,
                                    /*IsExplicit=*/true);
}

static ExprResult
BuildExpansionIteratorInit(Sema &S, CXXExpansionStmtPattern *Expansion) {
  SourceLocation ColonLoc = Expansion->getColonLoc();
  Scope *Scope = S.getCurScope();
  VarDecl *Begin = Expansion->getBeginVar();
  Expr *Index = BuildIndexDRE(S, Expansion->getDecl());
  // [stmt.expand]p5.2: Build 'begin + decltype(begin - begin){i}'.
  auto BeginRef = [&] {
    return S.BuildDeclRefExpr(Begin, Begin->getType(), VK_LValue, ColonLoc);
  };
  QualType DifferenceType;
  {
    EnterExpressionEvaluationContext Unevaluated(
        S, Sema::ExpressionEvaluationContext::Unevaluated, nullptr,
        Sema::ExpressionEvaluationContextRecord::EK_Decltype);
    ExprResult Diff =
        S.BuildBinOp(Scope, ColonLoc, BO_Sub, BeginRef(), BeginRef());
    if (Diff.isInvalid()) {
      S.Diag(ColonLoc, diag::note_expansion_stmt_difference_type)
          << Begin->getType();
      return ExprError();
    }
    Diff = S.ActOnDecltypeExpression(Diff.get());
    if (Diff.isInvalid())
      return ExprError();
    DifferenceType = S.BuildDecltypeType(Diff.get());
  }

  Expr *IndexList =
      S.BuildInitList(ColonLoc, Index, ColonLoc, /*IsExplicit=*/true).get();
  ExprResult Offset = S.BuildCXXTypeConstructExpr(
      S.Context.getTrivialTypeSourceInfo(DifferenceType, ColonLoc), ColonLoc,
      IndexList, ColonLoc, /*ListInitialization=*/true);
  if (Offset.isInvalid())
    return ExprError();

  return S.BuildBinOp(Scope, ColonLoc, BO_Add, BeginRef(), Offset.get());
}

// [temp.dep.expr] A non-type-dependent iterating initializer lets the body
// look up members of the element type before any block is instantiated.
// [stmt.expand]p5.2 requires the actual iterator operations only for a
// nonempty expansion, so a failed deduction here is not a diagnostic.
static bool TryDeduceExpansionVariableType(Sema &S,
                                           CXXExpansionStmtPattern *Expansion,
                                           bool AllowReturnTypeDeduction) {
  VarDecl *Var = Expansion->getExpansionVariable();

  Sema::TentativeAnalysisScope Tentative(S);
  S.getSFINAEContext()->AllowReturnTypeDeduction = AllowReturnTypeDeduction;
  EnterExpressionEvaluationContext Unevaluated(
      S, Sema::ExpressionEvaluationContext::Unevaluated);
  SourceLocation Loc = Expansion->getColonLoc();
  QualType IterTy = Expansion->getBeginVar()->getType();
  if (!IterTy->isPointerType()) {
    // An overloaded + can return a different iterator type.
    ExprResult Init = BuildExpansionIteratorInit(S, Expansion);
    if (Init.isInvalid())
      return false;
    IterTy = S.Context.getSignatureParameterType(Init.get()->getType());
    if (Var->isConstexpr())
      IterTy = IterTy.withConst();
  }
  OpaqueValueExpr Iter(Loc, IterTy, VK_LValue);
  ExprResult Element = S.BuildUnaryOp(S.getCurScope(), Loc, UO_Deref, &Iter);
  if (Element.isInvalid())
    return false;

  sema::TemplateDeductionInfo Info(Loc);
  QualType Type;
  if (S.DeduceAutoType(Var->getTypeSourceInfo()->getTypeLoc(), Element.get(),
                       Type, Info, /*DependentDeduction=*/false,
                       /*IgnoreConstraints=*/true) !=
      TemplateDeductionResult::Success)
    return false;
  Var->setType(Type);
  return true;
}

// [temp.dep.expr], [dcl.spec.auto]: An operand or capture can need the element
// type even when the distance is unknown or zero. Only now instantiate
// operators whose return types could not be determined from their declarations.
bool Sema::ResolveExpansionVariableType(VarDecl *Var) {
  auto *ESD = dyn_cast<CXXExpansionStmtDecl>(Var->getDeclContext());
  auto *Pattern = ESD ? ESD->getExpansionPattern() : nullptr;
  if (!Pattern || !Pattern->isIterating() ||
      Pattern->getExpansionVariable() != Var ||
      !Var->getType()->getContainedAutoType())
    return false;

  // Another operand of the same expression may already have deduced the type.
  return !Var->getType()->isDependentType() ||
         TryDeduceExpansionVariableType(*this, Pattern,
                                        /*AllowReturnTypeDeduction=*/true);
}

ExprResult Sema::ResolveExpansionVariable(Expr *Base) {
  if (auto *Paren = dyn_cast<ParenExpr>(Base)) {
    ExprResult Sub = ResolveExpansionVariable(Paren->getSubExpr());
    if (Sub.isInvalid())
      return ExprError();
    if (Sub.get() == Paren->getSubExpr())
      return Base;
    return ActOnParenExpr(Paren->getLParen(), Paren->getRParen(), Sub.get());
  }

  auto *Ref = dyn_cast<DeclRefExpr>(Base);
  if (!Ref)
    return Base;
  auto *Var = cast<VarDecl>(Ref->getDecl());
  if (!ResolveExpansionVariableType(Var))
    return Base;

  return BuildDeclarationNameExpr(CXXScopeSpec(), Ref->getNameInfo(), Var);
}

StmtResult Sema::ActOnCXXExpansionStmtPattern(
    CXXExpansionStmtDecl *ESD, Stmt *Init, Stmt *ExpansionVarStmt,
    Expr *ExpansionInitializer, SourceLocation LParenLoc,
    SourceLocation ColonLoc, SourceLocation RParenLoc,
    ArrayRef<MaterializeTemporaryExpr *> LifetimeExtendTemps,
    std::optional<uint64_t> &ExpansionSize) {
  if (!ExpansionInitializer || ExpansionInitializer->containsErrors() ||
      !ExpansionVarStmt)
    return StmtError();

  assert(CurContext->isExpansionStmt());
  auto *DS = cast<DeclStmt>(ExpansionVarStmt);
  if (!DS->isSingleDecl()) {
    Diag(DS->getBeginLoc(), diag::err_type_defined_in_for_range);
    return StmtError();
  }

  VarDecl *ExpansionVar = dyn_cast<VarDecl>(DS->getSingleDecl());
  if (!ExpansionVar || ExpansionVar->isInvalidDecl())
    return StmtError();

  // This is an enumerating expansion statement.
  if (auto *ILE = dyn_cast<InitListExpr>(ExpansionInitializer)) {
    assert(ILE->isSyntacticForm());
    ExprResult Initializer =
        BuildCXXExpansionSelectExpr(ILE, BuildIndexDRE(*this, ESD));
    if (FinalizeExpansionVar(*this, ExpansionVar, Initializer))
      return StmtError();

    // TODO: CWG3043 (lifetime extension in enumerating expansion statements).
    return BuildCXXEnumeratingExpansionStmtPattern(ESD, Init, DS, LParenLoc,
                                                   ColonLoc, RParenLoc);
  }

  if (ExpansionInitializer->hasPlaceholderType() ||
      isUnresolvedExpansionVariable(ExpansionInitializer)) {
    ExprResult R = CheckPlaceholderExpr(ExpansionInitializer);
    if (R.isInvalid())
      return StmtError();
    ExpansionInitializer = R.get();
  }

  if (DiagnoseUnexpandedParameterPack(ExpansionInitializer))
    return StmtError();

  StmtResult Result = BuildNonEnumeratingCXXExpansionStmtPattern(
      ESD, Init, DS, ExpansionInitializer, LParenLoc, ColonLoc, RParenLoc,
      LifetimeExtendTemps);
  if (Result.isInvalid())
    return StmtError();
  auto *Pattern = Result.getAs<CXXExpansionStmtPattern>();
  if (!Pattern->isIterating() ||
      !ExpansionVar->getType()->getContainedAutoType())
    return Result;

  // Avoid instantiating an operator body for a possibly empty range unless
  // an operand needs the type. Pointer elements need no such lookup.
  if (!Pattern->getBeginVar()->getType()->isPointerType() &&
      !ExpansionInitializer->isValueDependent()) {
    ContextRAII Ctx(*this, CurContext->getParent(), /*NewThis=*/false);
    ExpansionSize = ComputeExpansionSize(Pattern);
    if (!ExpansionSize) {
      ActOnInitializerError(ExpansionVar);
      return StmtError();
    }
  }
  bool KnownNonempty = ExpansionSize.value_or(0) != 0;
  if (!TryDeduceExpansionVariableType(*this, Pattern, KnownNonempty))
    ActOnDependentForRangeInitializer(ExpansionVar, BFRK_Build);
  return Result;
}

StmtResult Sema::BuildCXXEnumeratingExpansionStmtPattern(
    Decl *ESD, Stmt *Init, Stmt *ExpansionVar, SourceLocation LParenLoc,
    SourceLocation ColonLoc, SourceLocation RParenLoc) {
  return CXXExpansionStmtPattern::CreateEnumerating(
      Context, cast<CXXExpansionStmtDecl>(ESD), Init,
      cast<DeclStmt>(ExpansionVar), LParenLoc, ColonLoc, RParenLoc);
}

StmtResult Sema::BuildNonEnumeratingCXXExpansionStmtPattern(
    CXXExpansionStmtDecl *ESD, Stmt *Init, DeclStmt *ExpansionVarStmt,
    Expr *ExpansionInitializer, SourceLocation LParenLoc,
    SourceLocation ColonLoc, SourceLocation RParenLoc,
    ArrayRef<MaterializeTemporaryExpr *> LifetimeExtendTemps) {
  VarDecl *ExpansionVar = cast<VarDecl>(ExpansionVarStmt->getSingleDecl());

  // Reject lambdas early.
  if (auto *RD = ExpansionInitializer->getType()->getAsCXXRecordDecl();
      RD && RD->isLambda()) {
    Diag(ExpansionInitializer->getBeginLoc(), diag::err_expansion_stmt_lambda);
    return StmtError();
  }

  if (ExpansionInitializer->isTypeDependent()) {
    ActOnDependentForRangeInitializer(ExpansionVar, BFRK_Build);
    return CXXExpansionStmtPattern::CreateDependent(
        Context, ESD, Init, ExpansionVarStmt, ExpansionInitializer, LParenLoc,
        ColonLoc, RParenLoc);
  }

  if (RequireCompleteType(ExpansionInitializer->getExprLoc(),
                          ExpansionInitializer->getType(),
                          diag::err_expansion_stmt_incomplete))
    return StmtError();

  if (ExpansionInitializer->getType()->isVariableArrayType()) {
    Diag(ExpansionInitializer->getExprLoc(), diag::err_expansion_stmt_vla)
        << ExpansionInitializer->getType();
    return StmtError();
  }

  // Otherwise, if it can be an iterating expansion statement, it is one.
  IterableExpansionStmtData Data = TryBuildIterableExpansionStmtInitializer(
      *this, ExpansionInitializer, ColonLoc, ExpansionVar->isConstexpr(),
      LifetimeExtendTemps);
  if (Data.hasError()) {
    ActOnInitializerError(ExpansionVar);
    return StmtError();
  }

  if (Data.isIterable()) {
    return CXXExpansionStmtPattern::CreateIterating(
        Context, ESD, Init, ExpansionVarStmt, Data.RangeDecl, Data.BeginDecl,
        /*Iter=*/nullptr, LParenLoc, ColonLoc, RParenLoc);
  }

  // If not, try destructuring.
  StmtResult DecompDeclStmt = BuildDestructuringDecompositionDecl(
      *this, ExpansionInitializer, ColonLoc, ExpansionVar->isConstexpr(),
      LifetimeExtendTemps);
  if (DecompDeclStmt.isInvalid()) {
    Diag(ExpansionInitializer->getBeginLoc(),
         diag::err_expansion_stmt_invalid_init)
        << ExpansionInitializer->getType()
        << ExpansionInitializer->getSourceRange();

    ActOnInitializerError(ExpansionVar);
    return StmtError();
  }

  auto *DS = DecompDeclStmt.getAs<DeclStmt>();
  auto *DD = cast<DecompositionDecl>(DS->getSingleDecl());
  if (DD->isInvalidDecl())
    return StmtError();

  // Synthesise an InitListExpr to store the bindings; this essentially lets us
  // desugar the expansion of a destructuring expansion statement to that of an
  // enumerating expansion statement.
  SmallVector<Expr *> Bindings;
  Bindings.reserve(DD->bindings().size());
  for (BindingDecl *BD : DD->bindings()) {
    Expr *Element = BuildDeclRefExpr(BD, BD->getType().getNonReferenceType(),
                                     VK_LValue, ColonLoc);

    // [stmt.expand]p5.3 (CWG3149): If the expansion-initializer is an lvalue,
    // then vi is ui; otherwise, vi is static_cast<decltype(ui)&&>(ui).
    if (!ExpansionInitializer->isLValue()) {
      QualType Ty =
          BuildReferenceType(getDecltypeForExpr(Element), /*LValueRef=*/false,
                             ColonLoc, /*Entity=*/DeclarationName());
      TypeSourceInfo *TSI = Context.getTrivialTypeSourceInfo(Ty);
      ExprResult Cast = BuildCXXNamedCast(
          ColonLoc, tok::kw_static_cast, TSI, Element,
          SourceRange(ColonLoc, ColonLoc), SourceRange(ColonLoc, ColonLoc));
      assert(!Cast.isInvalid() && "cast to rvalue reference type failed?");
      Element = Cast.get();
    }

    Bindings.push_back(Element);
  }

  ExprResult Select = BuildCXXExpansionSelectExpr(
      new (Context) InitListExpr(Context, ColonLoc, Bindings, ColonLoc,
                                 /*IsExplicit=*/false),
      BuildIndexDRE(*this, ESD));

  if (Select.isInvalid()) {
    ActOnInitializerError(ExpansionVar);
    return StmtError();
  }

  if (FinalizeExpansionVar(*this, ExpansionVar, Select))
    return StmtError();

  return CXXExpansionStmtPattern::CreateDestructuring(
      Context, ESD, Init, ExpansionVarStmt, DS, LParenLoc, ColonLoc, RParenLoc);
}

// [stmt.expand]p5.2 places the iterator arithmetic inside each instantiated
// block. Build the pattern only after the distance is known to be positive.
static StmtResult BuildExpansionIterator(Sema &S,
                                         CXXExpansionStmtPattern *Expansion) {
  SourceLocation ColonLoc = Expansion->getColonLoc();
  bool VarIsConstexpr = Expansion->getExpansionVariable()->isConstexpr();
  EnterExpressionEvaluationContext ExprEvalCtx(
      S, VarIsConstexpr
             ? Sema::ExpressionEvaluationContext::ImmediateFunctionContext
             : Sema::ExpressionEvaluationContext::PotentiallyEvaluated);
  VarDecl *Begin = Expansion->getBeginVar();
  ExprResult BeginPlusI = BuildExpansionIteratorInit(S, Expansion);
  if (BeginPlusI.isInvalid())
    return StmtError();

  // The parser has already left the loop scope. Reuse the depth suffix
  // assigned by BuildCXXForRangeBeginEndVars, including during substitution.
  StringRef Depth = Begin->getName().drop_front(StringRef("__begin").size());
  IdentifierInfo *Name = S.PP.getIdentifierInfo(("__iter" + Depth).str());
  VarDecl *IterVar = S.BuildForRangeVarDecl(
      ColonLoc, S.Context.getAutoDeductType(), Name, VarIsConstexpr);
  S.AddInitializerToDecl(IterVar, BeginPlusI.get(), /*DirectInit=*/false);
  if (IterVar->isInvalidDecl())
    return StmtError();

  return S.ActOnDeclStmt(S.ConvertDeclToDeclGroup(IterVar), ColonLoc, ColonLoc);
}

StmtResult
Sema::FinishCXXExpansionStmt(Stmt *Exp, Stmt *Body,
                             std::optional<uint64_t> NumInstantiations) {
  if (!Exp || !Body)
    return StmtError();

  auto *Expansion = cast<CXXExpansionStmtPattern>(Exp);
  assert(!Expansion->getDecl()->getInstantiations() &&
         "should not rebuild expansion statement after instantiation");

  Expansion->setBody(Body);
  if (HasDependentSize(CurContext, Expansion))
    return Expansion;

  // Now that we're expanding this, exit the context of the expansion stmt
  // so that we no longer treat this as dependent.
  ContextRAII CtxGuard(*this, CurContext->getParent(),
                       /*NewThis=*/false);

  // This can fail if this is an iterating expansion statement.
  if (!NumInstantiations)
    NumInstantiations = ComputeExpansionSize(Expansion);
  if (!NumInstantiations)
    return StmtError();

  // Collect preamble statements.
  //
  // There are at most 3 of these: for iterating expansion statements, these
  // consist of the '__range' and '__begin' variables, and for destructuring
  // expansion statements of the DecompositionDecl whose initializer we're
  // expanding. Finally, any expansion statement may have an init-statement
  // as well.
  SmallVector<Stmt *, 3> Preamble;
  if (Expansion->getInit())
    Preamble.push_back(Expansion->getInit());

  if (Expansion->isIterating()) {
    Preamble.push_back(Expansion->getRangeVarStmt());
    Preamble.push_back(Expansion->getBeginVarStmt());
  } else if (Expansion->isDestructuring()) {
    Preamble.push_back(Expansion->getDecompositionDeclStmt());
    MarkAnyDeclReferenced(Exp->getBeginLoc(), Expansion->getDecompositionDecl(),
                          true);
  }

  bool ExtendLifetime =
      Expansion->isDestructuring() ||
      (Expansion->isIterating() &&
       Expansion->getRangeVar()->getType()->isReferenceType());

  // An empty expansion still executes its preamble.
  if (*NumInstantiations == 0) {
    Expansion->getDecl()->setInstantiations(
        CXXExpansionStmtInstantiation::Create(Context, Expansion->getDecl(),
                                              /*Instantiations=*/{}, Preamble,
                                              ExtendLifetime));
    return Expansion;
  }

  // Create a compound statement binding the expansion variable and body,
  // as well as the 'iter' variable if this is an iterating expansion statement.
  SmallVector<Stmt *, 3> StmtsToInstantiate;
  if (Expansion->isIterating()) {
    StmtResult Iter = BuildExpansionIterator(*this, Expansion);
    if (Iter.isInvalid())
      return StmtError();
    Expansion->setIterVarStmt(Iter.getAs<DeclStmt>());
    StmtsToInstantiate.push_back(Iter.get());

    ContextRAII PatternContext(*this, Expansion->getDecl(), /*NewThis=*/false);
    VarDecl *IterVar = Expansion->getIterVar();
    SourceLocation Loc = Expansion->getColonLoc();
    Expr *Ref = BuildDeclRefExpr(IterVar, IterVar->getType(), VK_LValue, Loc);
    ExprResult Deref = ActOnUnaryOp(getCurScope(), Loc, tok::star, Ref);
    VarDecl *Var = Expansion->getExpansionVariable();
    // Perform normal deduction and constraint checking on the real initializer.
    if (Var->getTypeSourceInfo()->getType()->getContainedAutoType())
      Var->setType(Var->getTypeSourceInfo()->getType());
    if (FinalizeExpansionVar(*this, Var, MaybeCreateExprWithCleanups(Deref)))
      return StmtError();
  }
  StmtsToInstantiate.push_back(Expansion->getExpansionVarStmt());
  StmtsToInstantiate.push_back(Body);
  Stmt *CombinedBody =
      CompoundStmt::Create(Context, StmtsToInstantiate, FPOptionsOverride(),
                           Body->getBeginLoc(), Body->getEndLoc());

  // Expand the body for each instantiation.
  SmallVector<Stmt *, 4> Instantiations;
  CXXExpansionStmtDecl *ESD = Expansion->getDecl();
  QualType PtrDiffT = Context.getPointerDiffType();
  unsigned PtrDiffTWidth = Context.getIntWidth(PtrDiffT);
  bool PtrDiffTIsUnsigned = PtrDiffT->isUnsignedIntegerType();
  for (uint64_t I = 0; I < *NumInstantiations; ++I) {
    llvm::APInt IVal{PtrDiffTWidth, I};
    TemplateArgument Arg{
        Context, llvm::APSInt{std::move(IVal), PtrDiffTIsUnsigned}, PtrDiffT};
    MultiLevelTemplateArgumentList MTArgList(ESD, Arg, true);
    MTArgList.addOuterRetainedLevels(
        Expansion->getDecl()->getIndexTemplateParm()->getDepth());

    LocalInstantiationScope LIScope(*this, /*CombineWithOuterScope=*/true);
    NonSFINAEContext _(*this);
    InstantiatingTemplate Inst(*this, Body->getBeginLoc(), Expansion, Arg,
                               Body->getSourceRange());
    if (Inst.isInvalid())
      return StmtError();

    StmtResult Instantiation = SubstStmt(CombinedBody, MTArgList);
    if (Instantiation.isInvalid())
      return StmtError();
    Instantiations.push_back(Instantiation.get());
  }

  auto *InstantiationsStmt = CXXExpansionStmtInstantiation::Create(
      Context, Expansion->getDecl(), Instantiations, Preamble, ExtendLifetime);

  Expansion->getDecl()->setInstantiations(InstantiationsStmt);
  return Expansion;
}

ExprResult Sema::BuildCXXExpansionSelectExpr(InitListExpr *Range, Expr *Idx) {
  if (Idx->isValueDependent() || InitListContainsPack(Range))
    return new (Context) CXXExpansionSelectExpr(Context, Range, Idx);

  // The index is a DRE to a template parameter; we should never
  // fail to evaluate it.
  uint64_t I = Idx->EvaluateKnownConstInt(Context).getZExtValue();
  return Range->getInit(I);
}

// Model the immediate invocation in [stmt.expand] with a function taking
// 'range' by reference. Only the call is evaluated. Neither the function nor
// its mutable iterators become part of the expansion's runtime preamble.
static ExprResult BuildExpansionSizeCall(Sema &S, VarDecl *Range,
                                         SourceLocation Loc) {
  ASTContext &C = S.Context;
  QualType SizeTy = C.getPointerDiffType();
  QualType RangeTy = Range->getType().getNonReferenceType();
  QualType RefTy = C.getLValueReferenceType(RangeTy);
  QualType FnTy = C.getFunctionType(SizeTy, {RefTy}, {});
  auto *Fn = FunctionDecl::Create(C, S.CurContext, Loc, Loc,
                                  S.PP.getIdentifierInfo("__expansion_size"),
                                  FnTy, nullptr, SC_None);
  Fn->setImplicit();
  Fn->setConstexprKind(ConstexprSpecKind::Consteval);
  auto *Param = ParmVarDecl::Create(C, Fn, Loc, Loc, Range->getIdentifier(),
                                    RefTy, nullptr, SC_None, nullptr);
  Param->setImplicit();
  Fn->setParams({Param});

  {
    Sema::ContextRAII Ctx(S, Fn, /*NewThis=*/false);
    // Keep the size function's locals out of an enclosing lambda's captures.
    S.PushFunctionScope();
    Sema::FunctionScopeRAII FuncScopeCleanup(S);
    Scope *Scope = S.getCurScope();
    auto Info = S.BuildCXXForRangeBeginEndVars(
        Scope, Param, Loc, /*CoawaitLoc=*/{}, /*LifetimeExtendTemps=*/{},
        Sema::BFRK_Build, /*IsConstexpr=*/false);
    if (!Info.isValid())
      return ExprError();

    auto Ref = [&](VarDecl *Var) {
      return S.BuildDeclRefExpr(Var, Var->getType(), VK_LValue, Loc);
    };
    ExprResult Cond =
        S.BuildBinOp(Scope, Loc, BO_NE, Ref(Info.BeginVar), Ref(Info.EndVar));
    if (!Cond.isInvalid())
      Cond = S.CheckBooleanCondition(Loc, Cond.get());
    if (Cond.isInvalid())
      return ExprError();
    Cond = S.ActOnFinishFullExpr(Cond.get(), /*DiscardedValue=*/false);
    ExprResult Inc = S.BuildUnaryOp(Scope, Loc, UO_PreInc, Ref(Info.BeginVar));
    if (Inc.isInvalid() || Cond.isInvalid())
      return ExprError();
    Inc = S.ActOnFinishFullExpr(Inc.get(), /*DiscardedValue=*/true);
    if (Inc.isInvalid())
      return ExprError();

    VarDecl *Result = S.BuildForRangeVarDecl(
        Loc, SizeTy, S.PP.getIdentifierInfo("__result"), /*IsConstexpr=*/false);
    Result->setInit(IntegerLiteral::Create(
        C, llvm::APInt(C.getIntWidth(SizeTy), 0), SizeTy, Loc));
    ExprResult Count = S.BuildUnaryOp(Scope, Loc, UO_PreInc, Ref(Result));
    ExprResult Value = S.DefaultLvalueConversion(Ref(Result));
    if (Count.isInvalid() || Value.isInvalid())
      return ExprError();
    auto Decl = [&](VarDecl *V) {
      return new (C) DeclStmt(DeclGroupRef(V), Loc, Loc);
    };
    Stmt *Body[] = {Decl(Result), Decl(Info.BeginVar), Decl(Info.EndVar),
                    new (C) ForStmt(C, nullptr, Cond.get(), nullptr, Inc.get(),
                                    Count.get(), Loc, Loc, Loc),
                    ReturnStmt::Create(C, Loc, Value.get(), nullptr)};
    Fn->setBody(CompoundStmt::Create(C, Body, FPOptionsOverride(), Loc, Loc));
  }

  ExprResult Callee = S.DefaultFunctionArrayConversion(
      S.BuildDeclRefExpr(Fn, FnTy, VK_LValue, Loc));
  if (Callee.isInvalid())
    return ExprError();
  Expr *Args[] = {S.BuildDeclRefExpr(Range, RangeTy, VK_LValue, Loc)};
  return CallExpr::Create(C, Callee.get(), Args, SizeTy, VK_PRValue, Loc,
                          S.CurFPFeatureOverrides());
}

std::optional<uint64_t>
Sema::ComputeExpansionSize(CXXExpansionStmtPattern *Expansion) {
  if (Expansion->isEnumerating())
    return GetEnumeratingInitList(Expansion)->getNumInits();

  // [stmt.expand]p5.2 (CWG3131): N is the result of evaluating the expression
  //
  // [&] consteval {
  //    std::ptrdiff_t result = 0;
  //    auto b = begin-expr;
  //    auto e = end-expr;
  //    for (; b != e; ++b) ++result;
  //    return result;
  // }()
  if (Expansion->isIterating()) {
    SourceLocation Loc = Expansion->getColonLoc();
    EnterExpressionEvaluationContext ExprEvalCtx(
        *this, ExpressionEvaluationContext::ConstantEvaluated);

    ExprResult Call =
        BuildExpansionSizeCall(*this, Expansion->getRangeVar(), Loc);
    if (Call.isInvalid())
      return std::nullopt;

    Expr::EvalResult ER;
    SmallVector<PartialDiagnosticAt, 4> Notes;
    ER.Diag = &Notes;
    sema::EvalProxy Proxy(*this);
    if (!Call.get()->EvaluateAsMandatedConstantExpr(ER, Context, Proxy) ||
        !Notes.empty()) {
      Diag(Loc, diag::err_expansion_size_expr_not_ice);
      for (const auto &[Location, PDiag] : Notes)
        Diag(Location, PDiag);
      return std::nullopt;
    }

    // It shouldn't be possible for this to be negative since we compute this
    // via the built-in '++' on a ptrdiff_t.
    assert(ER.Val.getInt().isNonNegative());
    // CXXExpansionStmtInstantiation stores the count in a 20-bit field.
    constexpr unsigned MaxSize = (1u << 20) - 1;
    uint64_t Size = ER.Val.getInt().getZExtValue();
    if (Size > MaxSize) {
      Diag(Loc, diag::err_expansion_stmt_too_large) << Size << MaxSize;
      return std::nullopt;
    }
    return Size;
  }

  assert(Expansion->isDestructuring());
  return Expansion->getDecompositionDecl()->bindings().size();
}
