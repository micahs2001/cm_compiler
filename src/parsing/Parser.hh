/******************************************************************************
 File Name:    Parser.hh
 Description:  Parser class definition for CMinus language
 Author:       Micah Schafer
 Date:         December 2, 2026

 Parser for CMinus language subset.
 Publicly exposed parse() interface returns tree of AST nodes describing the
 program passed to scanner
 *****************************************************************************/

/*****************************************************************************/
// Includes
#pragma once

#include "ast/Ast.hh"
#include "lexing/Scanner.hh"

/*****************************************************************************/
// Parser Class Definition

class Parser
{
public:
  explicit Parser (Scanner scanner);

  AstNodePtr
  parse ();

  void
  printTokens (std::ostream& out);

private:
  Token
  advance ();

  Token
  match (TokenType expected);

  [[nodiscard]]
  bool
  check (TokenType type) const;

  [[nodiscard]]
  bool
  findToken (std::initializer_list<TokenType> types) const;

  template<std::invocable Fun>
  void
  repeatUntil (Fun rule, std::initializer_list<TokenType> terminators);

  template<std::invocable Fun>
  void
  repeatWhile (Fun rule, std::initializer_list<TokenType> first);

  AstNodePtr
  parseProgram ();

  AstNodePtr
  parseDecl ();

  AstNodePtr
  parseVarDeclaration ();

  TypeSpecifier
  parseTypeSpec ();

  std::vector<AstNodePtr>
  parseFullParams ();

  AstNodePtr
  parseParam ();

  AstNodePtr
  parseCompoundStmt ();

  AstNodePtr
  parseStatement ();

  AstNodePtr
  parseExpressionStmt ();

  AstNodePtr
  parseSelectionStmt ();

  AstNodePtr
  parseIterationStmt ();

  AstNodePtr
  parseReturnStmt ();

  AstNodePtr
  parseExpression ();

  bool
  isRelop ();

  AstNodePtr
  parseAdditiveExpr ();

  AstNodePtr
  parseTerm ();

  AstNodePtr
  parseFactor ();

  std::vector<AstNodePtr>
  parseArgs ();

  /*****************************************************************************/
  // Class Fields

private:
  Scanner scanner_;
  Token current_;
  std::vector<Token> toks_;
};