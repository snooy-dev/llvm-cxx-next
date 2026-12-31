//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include "UseOverrideCheck.h"
#include "../utils/LexerUtils.h"
#include "clang/AST/ASTContext.h"
#include "clang/ASTMatchers/ASTMatchFinder.h"
#include "clang/Lex/Lexer.h"
#include "clang/Lex/Preprocessor.h"
#include "llvm/ADT/SmallPtrSet.h"

using namespace clang::ast_matchers;

namespace clang::tidy::modernize {

UseOverrideCheck::UseOverrideCheck(StringRef Name, ClangTidyContext *Context)
    : ClangTidyCheck(Name, Context),
      IgnoreDestructors(Options.get("IgnoreDestructors", false)),
      IgnoreTemplateInstantiations(
          Options.get("IgnoreTemplateInstantiations", false)),
      AllowOverrideAndFinal(Options.get("AllowOverrideAndFinal", false)),
      AllowVirtualAndOverride(Options.get("AllowVirtualAndOverride", false)),
      OverrideSpelling(Options.get("OverrideSpelling", "override")),
      FinalSpelling(Options.get("FinalSpelling", "final")) {}

void UseOverrideCheck::storeOptions(ClangTidyOptions::OptionMap &Opts) {
  Options.store(Opts, "IgnoreDestructors", IgnoreDestructors);
  Options.store(Opts, "IgnoreTemplateInstantiations",
                IgnoreTemplateInstantiations);
  Options.store(Opts, "AllowOverrideAndFinal", AllowOverrideAndFinal);
  Options.store(Opts, "AllowVirtualAndOverride", AllowVirtualAndOverride);
  Options.store(Opts, "OverrideSpelling", OverrideSpelling);
  Options.store(Opts, "FinalSpelling", FinalSpelling);
}

void UseOverrideCheck::registerPPCallbacks(const SourceManager &SM,
                                           Preprocessor *PP,
                                           Preprocessor *ModuleExpanderPP) {
  this->PP = PP;
}

void UseOverrideCheck::registerMatchers(MatchFinder *Finder) {
  const auto IgnoreDestructorMatcher =
      IgnoreDestructors ? cxxMethodDecl(unless(cxxDestructorDecl()))
                        : cxxMethodDecl();
  const auto IgnoreTemplateInstantiationsMatcher =
      IgnoreTemplateInstantiations
          ? cxxMethodDecl(unless(ast_matchers::isTemplateInstantiation()))
          : cxxMethodDecl();
  Finder->addMatcher(cxxMethodDecl(isOverride(),
                                   IgnoreTemplateInstantiationsMatcher,
                                   IgnoreDestructorMatcher)
                         .bind("method"),
                     this);
}

// Re-lex the tokens to get precise locations to insert 'override' and remove
// 'virtual'.
static SmallVector<Token, 16> parseTokens(CharSourceRange Range,
                                          const Preprocessor &PP) {
  const SourceManager &Sources = PP.getSourceManager();
  const std::pair<FileID, unsigned> LocInfo =
      Sources.getDecomposedLoc(Range.getBegin());
  const StringRef File = Sources.getBufferData(LocInfo.first);
  const char *TokenBegin = File.data() + LocInfo.second;
  Lexer RawLexer(Sources.getLocForStartOfFile(LocInfo.first), PP.getLangOpts(),
                 File.begin(), TokenBegin, File.end());
  SmallVector<Token, 16> Tokens;
  Token Tok;
  int NestedParens = 0;
  while (!RawLexer.LexFromRawLexer(Tok)) {
    if ((Tok.is(tok::semi) || Tok.is(tok::l_brace)) && NestedParens == 0)
      break;
    if (Sources.isBeforeInTranslationUnit(Range.getEnd(), Tok.getLocation()))
      break;
    if (Tok.is(tok::l_paren))
      ++NestedParens;
    else if (Tok.is(tok::r_paren))
      --NestedParens;
    if (Tok.is(tok::raw_identifier))
      PP.LookUpIdentifierInfo(Tok);
    Tokens.push_back(Tok);
  }
  return Tokens;
}

static ArrayRef<Token> consumeGroup(ArrayRef<Token> &Tokens,
                                    tok::TokenKind Open, tok::TokenKind Close) {
  if (Tokens.empty() || Tokens.front().isNot(Open))
    return {};
  ArrayRef<Token> Start = Tokens;
  unsigned Depth = 0;
  while (!Tokens.empty()) {
    const Token &Tok = Tokens.consume_front();
    if (Tok.is(Open))
      ++Depth;
    else if (Tok.is(Close) && --Depth == 0)
      return Start.drop_back(Tokens.size());
  }
  return {};
}

static bool hasSafeAttributeArgs(const MacroInfo &Macro, ArrayRef<Token> Args,
                                 SourceLocation Loc, Preprocessor &PP) {
  // In [[]] TYPE(X), substitution can change where the call to TYPE ends.
  ArrayRef<Token> Body = Macro.tokens();
  bool Forwards = false;
  while (!Body.empty()) {
    if (Body.front().is(tok::l_square)) {
      if (consumeGroup(Body, tok::l_square, tok::r_square).empty())
        return false;
      continue;
    }
    const Token &Tok = Body.consume_front();
    if (Tok.is(tok::hashhash))
      return false;
    Forwards |= Macro.getParameterNum(Tok.getIdentifierInfo()) >= 0;
  }
  if (!Forwards)
    return true;

  // [cpp.subst] expands arguments before the inner call is parsed. Even a
  // replacement list with as many ')' as '(' can close that call early.
  llvm::SmallPtrSet<const MacroInfo *, 8> Seen;
  SmallVector<ArrayRef<Token>, 8> Worklist = {Args};
  while (!Worklist.empty()) {
    unsigned Depth = 0;
    for (const Token &Tok : Worklist.pop_back_val()) {
      if (Tok.is(tok::l_paren))
        ++Depth;
      else if (Tok.is(tok::r_paren)) {
        if (!Depth)
          return false;
        --Depth;
      } else if (Tok.is(tok::hashhash)) {
        // Pasting can name a macro that is absent from the replacement list.
        return false;
      } else if (const IdentifierInfo *II = Tok.getIdentifierInfo()) {
        const MacroInfo *MI =
            PP.getMacroDefinitionAtLoc(II, Loc).getMacroInfo();
        if (MI && Seen.insert(MI).second)
          Worklist.push_back(MI->tokens());
      }
    }
    if (Depth)
      return false;
  }
  return true;
}

// TypeLoc can end before the function type attributes in [dcl.fct].
// They precede 'override', unlike GNU attributes and the deleted body.
static SourceLocation skipAttributes(ArrayRef<Token> &Tokens,
                                     SourceLocation Loc, Preprocessor &PP,
                                     SmallVectorImpl<const MacroInfo *> &Active,
                                     const MacroInfo *Owner = nullptr) {
  SourceLocation End = Loc;
  while (!Tokens.empty()) {
    if (Tokens.front().is(tok::l_square)) {
      ArrayRef<Token> Attr = consumeGroup(Tokens, tok::l_square, tok::r_square);
      if (Attr.empty())
        return {};
      End = Attr.back().getEndLoc();
      continue;
    }
    const Token &Name = Tokens.front();
    if (Name.is(tok::equal))
      break;
    if (!Name.isOneOf(tok::identifier, tok::kw___attribute))
      return {};

    // [cpp.subst] and [cpp.concat] precede rescanning for macro names.
    const IdentifierInfo *II = Name.getIdentifierInfo();
    if (Owner && (Owner->getParameterNum(II) >= 0 ||
                  (Tokens.size() > 1 && Tokens[1].is(tok::hashhash))))
      return {};
    const MacroInfo *MI = PP.getMacroDefinitionAtLoc(II, Loc).getMacroInfo();
    if (!MI && Name.is(tok::kw___attribute))
      break;
    if (!MI || MI->isBuiltinMacro())
      return {};
    const bool Repeated = llvm::is_contained(Active, MI);
    ArrayRef<Token> Rest = Tokens.drop_front();
    ArrayRef<Token> Body = MI->tokens();
    const size_t Depth = Active.size();
    // [cpp.rescan] can pair an object-like macro's replacement name with
    // the argument list following the alias.
    while (MI->isObjectLike() && Body.size() == 1 &&
           Body.front().is(tok::identifier) && !Rest.empty() &&
           Rest.front().is(tok::l_paren)) {
      Active.push_back(MI);
      MI = PP.getMacroDefinitionAtLoc(Body.front().getIdentifierInfo(), Loc)
               .getMacroInfo();
      if (!MI || MI->isBuiltinMacro() || llvm::is_contained(Active, MI))
        return {};
      Body = MI->tokens();
    }
    const MacroInfo *BodyOwner = MI;
    ArrayRef<Token> MacroArgs;
    SourceLocation MacroEnd = Name.getEndLoc();
    if (MI->isFunctionLike()) {
      if (Active.size() != Depth &&
          (Body.empty() || Body.front().isNot(tok::l_square)))
        return {};
      ArrayRef<Token> Args = consumeGroup(Rest, tok::l_paren, tok::r_paren);
      if (Args.empty())
        return {};
      MacroEnd = Args.back().getEndLoc();
      if (MI->getNumParams() == 1 && Body.size() == 1 &&
          Body.front().is(tok::identifier) &&
          Body.front().getIdentifierInfo() == MI->params().front()) {
        Body = Args.drop_front().drop_back();
        BodyOwner = Owner;
      } else {
        MacroArgs = Args;
      }
    }
    // [cpp.subst] expands arguments before rescanning the replacement list.
    // A nested identity call in the file consumes a smaller source argument.
    if (Repeated && (BodyOwner || MI->isVariadic()))
      return {};
    Active.push_back(MI);
    SourceLocation AttrEnd = skipAttributes(Body, Loc, PP, Active, BodyOwner);
    Active.truncate(Depth);
    if (AttrEnd.isInvalid() || (Repeated && AttrEnd == Loc))
      return {};
    if (!Body.empty()) {
      // An attribute and '=' in the same expansion cannot be separated.
      if (AttrEnd != Loc)
        return {};
      break;
    }
    if (AttrEnd != Loc) {
      if (!MacroArgs.empty() && !hasSafeAttributeArgs(*MI, MacroArgs, Loc, PP))
        return {};
      End = MacroEnd;
    }
    Tokens = Rest;
  }
  return End;
}

void UseOverrideCheck::check(const MatchFinder::MatchResult &Result) {
  const auto *Method = Result.Nodes.getNodeAs<FunctionDecl>("method");
  const SourceManager &Sources = *Result.SourceManager;

  ASTContext &Context = *Result.Context;

  assert(Method != nullptr);
  if (Method->getInstantiatedFromMemberFunction() != nullptr)
    Method = Method->getInstantiatedFromMemberFunction();

  if (Method->isImplicit() || Method->getLocation().isMacroID() ||
      Method->isOutOfLine())
    return;

  const bool HasVirtual = Method->isVirtualAsWritten();
  const bool HasOverride = Method->getAttr<OverrideAttr>();
  const bool HasFinal = Method->getAttr<FinalAttr>();

  const bool OnlyVirtualSpecified = HasVirtual && !HasOverride && !HasFinal;
  const unsigned KeywordCount = HasVirtual + HasOverride + HasFinal;

  const bool AcceptsOverrideAndFinal =
      !HasVirtual && HasOverride && HasFinal && AllowOverrideAndFinal;
  const bool AcceptsVirtualAndOverride = HasVirtual && HasOverride &&
                                         AllowVirtualAndOverride &&
                                         (!HasFinal || AllowOverrideAndFinal);

  if ((!OnlyVirtualSpecified && KeywordCount == 1) || AcceptsOverrideAndFinal ||
      AcceptsVirtualAndOverride)
    return; // Nothing to do.

  std::string Message;
  if (OnlyVirtualSpecified) {
    Message = "prefer using '%0' or (rarely) '%1' instead of 'virtual'";
  } else if (KeywordCount == 0) {
    Message = "annotate this function with '%0' or (rarely) '%1'";
  } else {
    const StringRef Redundant =
        HasVirtual ? (HasOverride && HasFinal && !AllowOverrideAndFinal
                          ? "'virtual' and '%0' are"
                          : "'virtual' is")
                   : "'%0' is";
    const StringRef Correct = HasFinal ? "'%1'" : "'%0'";

    Message = (llvm::Twine(Redundant) +
               " redundant since the function is already declared " + Correct)
                  .str();
  }

  const auto Diag = diag(Method->getLocation(), Message)
                    << OverrideSpelling << FinalSpelling;

  const CharSourceRange FileRange = Lexer::makeFileCharRange(
      CharSourceRange::getTokenRange(Method->getSourceRange()), Sources,
      getLangOpts());

  if (!FileRange.isValid())
    return;

  // FIXME: Instead of re-lexing and looking for the 'virtual' token,
  // store the location of 'virtual' in each FunctionDecl.
  const SmallVector<Token, 16> Tokens = parseTokens(FileRange, *PP);

  const bool IsDeleted = Method->isDeletedAsWritten();
  CharSourceRange VirtualRange;
  if (HasVirtual) {
    ArrayRef<Token> Specifiers = Tokens;
    if (IsDeleted)
      Specifiers = Specifiers.take_while([&](const Token &Tok) {
        return Tok.isNot(tok::hash) &&
               Tok.getLocation() != Method->getLocation();
      });
    while (!Specifiers.empty()) {
      // 'virtual' can follow a type or an attribute. Skip their nested
      // tokens and macro arguments, which can themselves spell 'virtual'.
      const Token &Tok = Specifiers.front();
      if (IsDeleted && Tok.isOneOf(tok::l_paren, tok::l_square)) {
        const auto Close = Tok.is(tok::l_paren) ? tok::r_paren : tok::r_square;
        if (consumeGroup(Specifiers, Tok.getKind(), Close).empty())
          return;
        continue;
      }
      Specifiers = Specifiers.drop_front();
      if (Tok.isNot(tok::kw_virtual))
        continue;
      if (IsDeleted && PP->getMacroDefinitionAtLoc(Tok.getIdentifierInfo(),
                                                   Tok.getLocation()))
        break;
      if (auto NextToken = utils::lexer::findNextTokenIncludingComments(
              IsDeleted ? Tok.getLocation() : Tok.getEndLoc(), Sources,
              getLangOpts())) {
        VirtualRange = CharSourceRange::getCharRange(Tok.getLocation(),
                                                     NextToken->getLocation());
        break;
      }
    }
    if (IsDeleted && VirtualRange.isInvalid())
      return;
  }

  // Add 'override' on inline declarations that don't already have it.
  if (!HasFinal && !HasOverride) {
    // If the override macro has been specified just ensure it exists,
    // if not don't apply a fixit but keep the warning.
    if (OverrideSpelling != "override" &&
        !Context.Idents.get(OverrideSpelling).hasMacroDefinition())
      return;

    SourceLocation InsertLoc = Lexer::getLocForEndOfToken(
        Method->getTypeSourceInfo()->getTypeLoc().getEndLoc(), 0, Sources,
        getLangOpts());
    if (IsDeleted) {
      if (InsertLoc.isInvalid())
        return;
      ArrayRef<Token> Suffix = ArrayRef(Tokens).drop_while([&](const Token &T) {
        return Sources.isBeforeInTranslationUnit(T.getLocation(), InsertLoc);
      });
      SmallVector<const MacroInfo *, 4> Active;
      InsertLoc = skipAttributes(Suffix, InsertLoc, *PP, Active);
      // Argument expansion can close an inner attribute invocation early.
      // The deleted body must still follow the attributes in the file.
      if (InsertLoc.isInvalid() || Suffix.empty())
        return;
    }

    std::string Insertion = (" " + OverrideSpelling).str();
    Token NextToken;
    if (InsertLoc.isValid() &&
        !Lexer::getRawToken(InsertLoc, NextToken, Sources, getLangOpts()) &&
        NextToken.is(tok::raw_identifier))
      Insertion += ' ';
    Diag << FixItHint::CreateInsertion(InsertLoc, Insertion);
  }

  if (HasFinal && HasOverride && !AllowOverrideAndFinal)
    Diag << FixItHint::CreateRemoval(
        Method->getAttr<OverrideAttr>()->getLocation());

  if (VirtualRange.isValid())
    Diag << FixItHint::CreateRemoval(VirtualRange);
}

} // namespace clang::tidy::modernize
