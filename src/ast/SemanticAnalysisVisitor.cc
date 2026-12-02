/*
    Assigning to array or function names.

    Calling non-functions.

    Types of arguments and parameters not being compatible.

    Too few or too many function arguments.

    Returning a value from a void function.

    Not having at least one return expression for a non-void function.

    Declaring variables or parameters as void.

    Not declaring main last.
*/

/******************************************************************************
 File Name:    SemanticAnalysis.hh
 Description:  Semantic Analysis Visitor class definition for CMinus language
 Author:       Micah Schafer
 Date:         November 16, 2026

 *****************************************************************************/

/*****************************************************************************/
// Includes

#include <format>
#include <ostream>
#include <print>
#include <variant>

#include "SemanticAnalysisVisitor.hh"
#include "ast/Ast.hh"
#include "exceptions/CompilerException.hh"
#include "exceptions/Exceptions.hh"
#include "exceptions/InvalidSyntaxException.hh"
#include "exceptions/SemanticErrorException.hh"

/*****************************************************************************/
// SemanticAnalysisVisitor Class Definition

SemanticAnalysisVisitor::SemanticAnalysisVisitor (std::ostream& out)
    : out_ (out)
{
}

/*****************************************************************************/

// Returns reference to the vector of accumulated exception pointers
const std::vector<std::exception_ptr>&
SemanticAnalysisVisitor::getErrors ()
{
  return errors_;
}

// Checks that node is of type int
const bool
SemanticAnalysisVisitor::checkForInt (NodeVariant& node)
{
  if (std::holds_alternative<VarExprNode> (node))
  {
    auto left = std::visit ([&] (const auto& node) { return node->type; },
                            std::get<VarExprNode> (node).declNode);
    return (left == TypeSpecifier::Int);
  }

  if (std::holds_alternative<CallExprNode> (node))
  {
    auto left = std::get<CallExprNode> (node).declNode->returnType;
    return (left == TypeSpecifier::Int);
  }

  return (std::holds_alternative<NumExprNode> (node));
}

// Operator Overloads
// Defines visit(node) functionality for AST Nodes

// void
// SemanticAnalysisVisitor::operator() (const ProgramNode& node)
// {
// }

// void
// SemanticAnalysisVisitor::operator() (const VarDeclNode& node)
// {
// }

// void
// SemanticAnalysisVisitor::operator() (const FunDeclNode& node) override;

// void
// SemanticAnalysisVisitor::operator() (const ParamDeclNode& node) override;

// void
// SemanticAnalysisVisitor::operator() (const CompoundStmtNode& node)
// override;

// void
// SemanticAnalysisVisitor::operator() (const ExprStmtNode& node) override;

// void
// SemanticAnalysisVisitor::operator() (const IfStmtNode& node) override;

// void
// SemanticAnalysisVisitor::operator() (const WhileStmtNode& node) override;

// void
// operator() (const ReturnStmtNode& node) override;

/******************************************************************/

// void
// operator() (const AssignExprNode& node)
// {
// }

/*********************************************************************
 * Throws error if either right or left operand of binary expr isn't a
 * VarExprNpde, CallExprNode, or NumExprNode of type int.
 *********************************************************************/
void
SemanticAnalysisVisitor::operator() (const BinaryExprNode& node)
{
  // if (not checkForInt (node.left->data))
  //   errors_.emplace_back (std::make_exception_ptr (SemanticErrorException (
  //     "Left Operand must be integer type.", currentLocation ())));
  // if (not checkForInt (node.right->data))
  //   errors_.emplace_back (std::make_exception_ptr (SemanticErrorException (
  //     "Right Operand must be integer type.", currentLocation ())));
}

/*********************************************************************
 * Throws error if an unindexed VarExprNode is being called with an
 * index
 *********************************************************************/
void
SemanticAnalysisVisitor::operator() (const VarExprNode& node)
{
  if (node.index)
  {
    if (std::holds_alternative<const VarDeclNode*> (node.declNode) and
        !std::get<const VarDeclNode*> (node.declNode)->arraySize)
    {
      errors_.emplace_back (std::make_exception_ptr (SemanticErrorException (
        std::format ("Variable \'{}\' cannot be indexed", node.identifier),
        currentLocation ())));
    }

    if (std::holds_alternative<const ParamDeclNode*> (node.declNode) and
        !std::get<const ParamDeclNode*> (node.declNode)->isArray)
    {
      errors_.emplace_back (std::make_exception_ptr (SemanticErrorException (
        std::format ("Variable \'{}\' cannot be indexed", node.identifier),
        currentLocation ())));
    }
  }
}

// void
// SemanticAnalysisVisitor::operator() (const CallExprNode& node)
// {
// }

// void
// SemanticAnalysisVisitor::operator() (const NumExprNode& node)
// {
// }