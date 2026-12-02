/******************************************************************************
 File Name:    Parser.cc
 Description:  Parser class implementation for CMinus language
 Author:       Micah Schafer
 Date:         December 2, 2026
 *****************************************************************************/

/*****************************************************************************/
// Includes
#include <algorithm>
#include <format>
#include <vector>

#include "ast/Ast.hh"
#include "exceptions/Exceptions.hh"
#include "parsing/Parser.hh"
#include "tokenizing/Token.hh"

/*****************************************************************************/
// Parser Class Implementation

Parser::Parser (Scanner scanner)
    : scanner_ (std::move (scanner))
{
}

/****************************************************************************
 * Save the current token, and replace it with the next one.
 * If there's an error, throw a ScanError.
 * Return the saved token.
 ***************************************************************************/
AstNodePtr
Parser::parse ()
{
  advance ();
  AstNodePtr prog = parseProgram ();

  return prog;
}

/****************************************************************************
 * Takes an ostream and prints a formatted list of the file's tokens to it
 ***************************************************************************/
void
Parser::printTokens (std::ostream& out)
{
  out << ("Token           Lexeme           Location\n");
  out << ("=====           ======           ========\n");
  for (auto token : toks_)
  {
    out << std::format ("{:<16}{:<17}({},{})\n",
                        tokenToString (token.type),
                        token.lexeme,
                        token.location.line,
                        token.location.column);
  }
}

/****************************************************************************
 * Check if current token matches `expected`, and advance if so.
 * Otherwise, throw a ParseError.
 ***************************************************************************/
Token
Parser::advance ()
{
  Token save = current_;
  toks_.push_back (save);
  current_ = scanner_.scanNext ();
  if (check (TokenType::Error))
    throw InvalidTokenException (current_.location);
  return save;
}

/****************************************************************************
 * Takes an expected token and matches it against the token currently being
 * pointed to by the current_.location cursor
 * Throws exception on non-match,
 * Otherwise, consume token
 ***************************************************************************/
Token
Parser::match (TokenType expected)
{
  if (!check (expected))
  {
    throw InvalidSyntaxException (
      current_.location, { expected }, current_.lexeme);
    return {};
  }
  return advance ();
}

/****************************************************************************
 * Simple helper that checks the token currently being
 * pointed to by the current_.location cursor
 ***************************************************************************/
bool
Parser::check (TokenType type) const
{
  return (current_.type == type);
}

/****************************************************************************
 * Simple helper checks if a token is in an initializer list of any kind
 ***************************************************************************/
bool
Parser::findToken (std::initializer_list<TokenType> types) const
{
  return std::ranges::find (types, current_.type) != types.end ();
}

/****************************************************************************
 * Takes a function and a list of terminators,
 * Repeats the function until the currently selected token matches any
 * terminator
 ***************************************************************************/
template<std::invocable Fun>
void
Parser::repeatUntil (Fun rule, std::initializer_list<TokenType> terminators)
{
  while (!findToken (terminators) && current_.type != TokenType::EndOfFile)
    rule ();
}

/****************************************************************************
 * Takes a function and a list of terminators,
 * Repeats the function while the currently selected token matches any
 * terminator
 ***************************************************************************/
template<std::invocable Fun>
void
Parser::repeatWhile (Fun rule, std::initializer_list<TokenType> first)
{
  while (findToken (first))
    rule ();
}

/****************************************************************************
 * Parse program of form:
 * <program> ::= <declaration> { <declaration> } <EOF>
 ***************************************************************************/
AstNodePtr
Parser::parseProgram ()
{
  const SourceLocation start = current_.location;
  std::vector<AstNodePtr> decls;
  decls.push_back (parseDecl ());
  repeatUntil ([this, &decls] { decls.push_back (parseDecl ()); },
               { TokenType::EndOfFile });
  return makeAstNode<ProgramNode> (start, std::move (decls));
}

/****************************************************************************
 * Parse declaration of form:
 * <declaration> ::= <type-spec> <id> ( ";"
 *                                    | "[" <num> "]" ";"
 *                                    | "(" <full-params> ")" <compound-stmt>
 *                                    )
 ***************************************************************************/
AstNodePtr
Parser::parseDecl ()
{
  TypeSpecifier ty = parseTypeSpec ();
  Token identifier = match (TokenType::Id);
  std::string idName = identifier.lexeme;

  switch (current_.type)
  {
    case TokenType::Semi:
    {
      match (TokenType::Semi);
      return makeAstNode<VarDeclNode> (
        identifier.location, ty, std::move (idName));
    }
    case TokenType::LBrack:
    {
      match (TokenType::LBrack);
      int arraySize = std::stoi (match (TokenType::Num).lexeme);
      match (TokenType::RBrack);
      match (TokenType::Semi);
      return makeAstNode<VarDeclNode> (
        identifier.location, ty, std::move (idName), arraySize);
    }
    case TokenType::LParen:
    {
      match (TokenType::LParen);
      std::vector<AstNodePtr> params = parseFullParams ();
      match (TokenType::RParen);
      AstNodePtr cmpstmt = parseCompoundStmt ();
      return makeAstNode<FunDeclNode> (identifier.location,
                                       ty,
                                       std::move (idName),
                                       std::move (params),
                                       std::move (cmpstmt));
    }
    default:
    {
      throw InvalidSyntaxException (
        current_.location,
        { TokenType::Semi, TokenType::LBrack, TokenType::LParen },
        current_.lexeme);
    }
  }
}

/****************************************************************************
 * Parse variable declaration of form:
 * <var-declaration> ::= <type-spec> <id> [ "[" NUM "]" ] ";"
 ***************************************************************************/
AstNodePtr
Parser::parseVarDeclaration ()
{
  TypeSpecifier ty = parseTypeSpec ();
  Token identifier = match (TokenType::Id);
  std::string idName = identifier.lexeme;

  switch (current_.type)
  {
    case TokenType::Semi:
    {
      match (TokenType::Semi);
      return makeAstNode<VarDeclNode> (
        identifier.location, ty, std::move (idName));
    }
    case TokenType::LBrack:
    {
      match (TokenType::LBrack);
      int arraySize = std::stoi (match (TokenType::Num).lexeme);
      match (TokenType::RBrack);
      match (TokenType::Semi);
      return makeAstNode<VarDeclNode> (
        identifier.location, ty, std::move (idName), arraySize);
    }
    default:
    {
      throw InvalidSyntaxException (current_.location,
                                    { TokenType::Semi, TokenType::LBrack },
                                    current_.lexeme);
    }
  }
}

/****************************************************************************
 * Parse type specifier of form:
 * <type-spec> ::= "int" | "void"
 ***************************************************************************/
TypeSpecifier
Parser::parseTypeSpec ()
{
  switch (current_.type)
  {
    case TokenType::Int:
      match (TokenType::Int);
      return TypeSpecifier::Int;
    case TokenType::Void:
      match (TokenType::Void);
      return TypeSpecifier::Void;
    default:
      throw InvalidSyntaxException (current_.location,
                                    { TokenType::Int, TokenType::Void },
                                    current_.lexeme);
  }
}

/****************************************************************************
   * Parse parameters of form:
   * <full-params> ::= "void"
                     | <type-spec> <param-post-type-spec>
                     | <param>
                     | <full-params> { "," <param> }
   ***************************************************************************/
std::vector<AstNodePtr>
Parser::parseFullParams ()
{
  std::vector<AstNodePtr> params;
  bool isArray { false };
  if (check (TokenType::Void))
  {
    match (TokenType::Void);
    // If "void" is at the end of params
    if (check (TokenType::RParen))
      return params;
    Token identifier = match (TokenType::Id);
    std::string idName = identifier.lexeme;
    if (check (TokenType::LBrack))
    {
      match (TokenType::LBrack);
      match (TokenType::RBrack);
      isArray = true;
    }
    params.push_back (makeAstNode<ParamDeclNode> (
      identifier.location, TypeSpecifier::Void, std::move (idName), isArray));
  }
  else
    params.push_back (parseParam ());

  repeatWhile (
    [this, &params]
    {
      match (TokenType::Comma);
      params.push_back (parseParam ());
    },
    { TokenType::Comma });
  return params;
}

/****************************************************************************
 * Parse parameter of form:
 * <param> ::= <type-spec> <param-post-type-spec>
 ***************************************************************************/
AstNodePtr
Parser::parseParam ()
{
  bool isArray { false };
  TypeSpecifier ty = parseTypeSpec ();
  Token identifier = match (TokenType::Id);
  std::string idName = identifier.lexeme;
  if (check (TokenType::LBrack))
  {
    match (TokenType::LBrack);
    match (TokenType::RBrack);
    isArray = true;
  }
  return makeAstNode<ParamDeclNode> (
    identifier.location, ty, std::move (idName), isArray);
}

/****************************************************************************
 * Parse compound statement of form:
 * <compound-stmt> ::= "{" { <var-declaration> } { <statement> } "}"
 ***************************************************************************/
AstNodePtr
Parser::parseCompoundStmt ()
{
  const SourceLocation start = current_.location;
  match (TokenType::LBrace);
  std::vector<AstNodePtr> localDecls;
  repeatWhile ([this, &localDecls]
               { localDecls.push_back (parseVarDeclaration ()); },
               { TokenType::Int, TokenType::Void });
  std::vector<AstNodePtr> stmtList;
  repeatUntil ([this, &stmtList] { stmtList.push_back (parseStatement ()); },
               { TokenType::RBrace });
  match (TokenType::RBrace);
  return makeAstNode<CompoundStmtNode> (
    start, std::move (localDecls), std::move (stmtList));
}

/****************************************************************************
 * Parse statement of form:
 * <statement> ::= <expression-stmt>
 *               | <compound-stmt>
 *               | <selection-stmt>
 *               | <iteration-stmt>
 *               | <return-stmt>
 ***************************************************************************/
AstNodePtr
Parser::parseStatement ()
{
  switch (current_.type)
  {
    case TokenType::Semi:
    case TokenType::LParen:
    case TokenType::Id:
    case TokenType::Num:
      return parseExpressionStmt ();
    case TokenType::LBrace:
      return parseCompoundStmt ();
    case TokenType::If:
      return parseSelectionStmt ();
    case TokenType::While:
      return parseIterationStmt ();
    case TokenType::Return:
      return parseReturnStmt ();
    default:
      throw InvalidSyntaxException (current_.location,
                                    { TokenType::Semi,
                                      TokenType::LParen,
                                      TokenType::Id,
                                      TokenType::Num,
                                      TokenType::LBrace,
                                      TokenType::If,
                                      TokenType::While,
                                      TokenType::Return },
                                    current_.lexeme);
  }
}

/****************************************************************************
 * Parse expression statement of form:
 * <expression-stmt> ::= [ <expression> ] ";"
 ***************************************************************************/
AstNodePtr
Parser::parseExpressionStmt ()
{
  const SourceLocation start = current_.location;
  AstNodePtr exp;
  switch (current_.type)
  {
    case TokenType::LParen:
    case TokenType::Id:
    case TokenType::Num:
      exp = parseExpression ();
      break;
    case TokenType::Semi:
      break;
    default:
      throw InvalidSyntaxException (
        current_.location,
        { TokenType::Semi, TokenType::LParen, TokenType::Id, TokenType::Num },
        current_.lexeme);
  }
  match (TokenType::Semi);
  return makeAstNode<ExprStmtNode> (start, std::move (exp));
}

/****************************************************************************
 * Parse selection statement of form:
 * <selection-stmt> ::= "if" "(" <expression> ")" <statement>
 *                      [ "else" <statement> ]
 ***************************************************************************/
AstNodePtr
Parser::parseSelectionStmt ()
{
  const SourceLocation start = current_.location;
  match (TokenType::If);
  match (TokenType::LParen);
  AstNodePtr condition = parseExpression ();
  match (TokenType::RParen);
  AstNodePtr thenStmt = parseStatement ();
  AstNodePtr elseStmt;
  if (check (TokenType::Else))
  {
    match (TokenType::Else);
    elseStmt = parseStatement ();
  }
  return makeAstNode<IfStmtNode> (
    start, std::move (condition), std::move (thenStmt), std::move (elseStmt));
}

/****************************************************************************
 * Parse iteration statement of form:
 * <iteration-stmt> ::= "while" "(" <expression> ")" <statement>
 ***************************************************************************/
AstNodePtr
Parser::parseIterationStmt ()
{
  const SourceLocation start = current_.location;
  match (TokenType::While);
  match (TokenType::LParen);
  AstNodePtr condition = parseExpression ();
  match (TokenType::RParen);
  AstNodePtr body = parseStatement ();
  return makeAstNode<WhileStmtNode> (
    start, std::move (condition), std::move (body));
}

/****************************************************************************
 * Parse return statement of form:
 * <return-stmt> ::= "return" [ <expression> ] ";"
 ***************************************************************************/
AstNodePtr
Parser::parseReturnStmt ()
{
  const SourceLocation start = current_.location;
  AstNodePtr expr;
  match (TokenType::Return);
  if (!check (TokenType::Semi))
    expr = parseExpression ();
  match (TokenType::Semi);
  return makeAstNode<ReturnStmtNode> (start, std::move (expr));
}

/****************************************************************************
 * Parse expression of form:
 * <expression> ::= <var> "=" <expression>
 *                | <simple-expression>
 *                | <additive-expression> <simple-expr-post-add-expr>
 ***************************************************************************/
AstNodePtr
Parser::parseExpression ()
{
  AstNodePtr leftTree;
  // If assignExpr or first factor is callExpr or varExpr
  if (check (TokenType::Id))
  {
    Token identifier = match (TokenType::Id);
    std::string idName = identifier.lexeme;

    // If <var>
    // Parse and return Assignment exp or set factor = <var>
    if (not check (TokenType::LParen))
    {
      AstNodePtr varIndex;
      if (check (TokenType::LBrack))
      {
        match (TokenType::LBrack);
        varIndex = parseExpression ();
        match (TokenType::RBrack);
      }
      // Roll <var> into factor
      leftTree = makeAstNode<VarExprNode> (
        identifier.location, std::move (idName), std::move (varIndex));
      // If assign expr
      if (check (TokenType::Assign))
      {
        match (TokenType::Assign);
        AstNodePtr assignExpr = parseExpression ();
        const SourceLocation assignmentLocation = leftTree->location;
        return makeAstNode<AssignExprNode> (
          assignmentLocation, std::move (leftTree), std::move (assignExpr));
      }
    }
    else
    // Roll <call> into factor
    {
      match (TokenType::LParen);
      std::vector<AstNodePtr> args = parseArgs ();
      match (TokenType::RParen);
      leftTree = makeAstNode<CallExprNode> (
        identifier.location, std::move (idName), std::move (args));
    }
  }
  else
  {
    leftTree = parseFactor ();
  }

  // leftTree is first factor of expression
  repeatWhile (
    [this, &leftTree]
    {
      // Build tree for first term
      Token operatorToken = match (current_.type);
      AstNodePtr rightTree = parseFactor ();
      leftTree = makeAstNode<BinaryExprNode> (operatorToken.location,
                                              operatorToken.type,
                                              std::move (leftTree),
                                              std::move (rightTree));
    },
    { TokenType::Multiply, TokenType::Divide });

  repeatWhile (
    [this, &leftTree]
    {
      // Build tree for first additive expression
      Token operatorToken = match (current_.type);
      AstNodePtr rightTree = parseTerm ();
      leftTree = makeAstNode<BinaryExprNode> (operatorToken.location,
                                              operatorToken.type,
                                              std::move (leftTree),
                                              std::move (rightTree));
    },
    { TokenType::Plus, TokenType::Minus });

  // Attach right side additive expression if relop is seen
  if (isRelop ())
  {
    Token operatorToken = match (current_.type);
    AstNodePtr rightTree = parseAdditiveExpr ();
    leftTree = makeAstNode<BinaryExprNode> (operatorToken.location,
                                            operatorToken.type,
                                            std::move (leftTree),
                                            std::move (rightTree));
  }
  return leftTree;
}

/****************************************************************************
 * Simple helper to check if current token is a relop
 ***************************************************************************/
bool
Parser::isRelop ()
{
  return (check (TokenType::LessEqual) || check (TokenType::Less) ||
          check (TokenType::Greater) || check (TokenType::GreaterEqual) ||
          check (TokenType::Equal) || check (TokenType::NotEqual));
}

/****************************************************************************
 * Parse additive expression of form:
 * <additive-expression> ::= <term> { <addop> <term> }
 * Where <addop> ::= "+" | "-"
 ***************************************************************************/
AstNodePtr
Parser::parseAdditiveExpr ()
{
  AstNodePtr leftTree = parseTerm ();
  repeatWhile (
    [this, &leftTree]
    {
      Token operatorToken = match (current_.type);
      AstNodePtr rightTree = parseTerm ();
      leftTree = makeAstNode<BinaryExprNode> (operatorToken.location,
                                              operatorToken.type,
                                              std::move (leftTree),
                                              std::move (rightTree));
    },
    { TokenType::Plus, TokenType::Minus });
  return leftTree;
}

/****************************************************************************
 * Parse term of form:
 * <term> ::= <factor> { <mulop> <factor> }
 * Where <mulop> ::= "*" | "/"
 ***************************************************************************/
AstNodePtr
Parser::parseTerm ()
{
  AstNodePtr leftTree = parseFactor ();
  repeatWhile (
    [this, &leftTree]
    {
      Token operatorToken = match (current_.type);
      AstNodePtr rightTree = parseFactor ();
      leftTree = makeAstNode<BinaryExprNode> (operatorToken.location,
                                              operatorToken.type,
                                              std::move (leftTree),
                                              std::move (rightTree));
    },
    { TokenType::Multiply, TokenType::Divide });
  return leftTree;
}

/****************************************************************************
 * Parse factor of form:
 * <factor> ::= "(" <expression> ")" | <var> | <call> | NUM
 ***************************************************************************/
AstNodePtr
Parser::parseFactor ()
{
  switch (current_.type)
  {
    case TokenType::LParen:
    {
      match (TokenType::LParen);
      AstNodePtr expr = parseExpression ();
      match (TokenType::RParen);
      return expr;
    }
    case TokenType::Num:
    {
      Token number = match (TokenType::Num);
      int value = std::stoi (number.lexeme);
      return makeAstNode<NumExprNode> (number.location, value);
    }
    case TokenType::Id:
    {
      Token identifier = match (TokenType::Id);
      std::string idName = identifier.lexeme;
      switch (current_.type)
      {
        case TokenType::LBrack:
        {
          // Var Factor with index
          match (TokenType::LBrack);
          AstNodePtr varIndex;
          varIndex = parseExpression ();
          match (TokenType::RBrack);
          return makeAstNode<VarExprNode> (
            identifier.location, std::move (idName), std::move (varIndex));
        }
        // Call Factor
        case TokenType::LParen:
        {
          match (TokenType::LParen);
          std::vector<AstNodePtr> args = parseArgs ();
          match (TokenType::RParen);
          return makeAstNode<CallExprNode> (
            identifier.location, std::move (idName), std::move (args));
        }
        default:
          // Var Factor without index
          return makeAstNode<VarExprNode> (identifier.location,
                                           std::move (idName));
      }
    }
    break;
    default:
      throw InvalidSyntaxException (current_.location,
                                    {
                                      TokenType::LParen,
                                      TokenType::Id,
                                      TokenType::Num,
                                    },
                                    current_.lexeme);
  }
}

/****************************************************************************
 * Parse args of form:
 * <expression> { "," <expression> }
 ***************************************************************************/
std::vector<AstNodePtr>
Parser::parseArgs ()
{
  std::vector<AstNodePtr> args;
  if (check (TokenType::RParen))
    return args;
  args.push_back (parseExpression ());
  repeatWhile (
    [this, &args]
    {
      match (TokenType::Comma);
      args.push_back (parseExpression ());
    },
    { TokenType::Comma });
  return args;
}