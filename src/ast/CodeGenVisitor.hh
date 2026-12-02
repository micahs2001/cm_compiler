#pragma once

#include <iostream>
#include <memory>
#include <string_view>

#include <llvm/IR/IRBuilder.h>
#include <llvm/IR/LLVMContext.h>
#include <llvm/IR/Module.h>
#include <llvm/IR/Value.h>

#include "Ast.hh"
#include "Visitor.hh"

class CodeGenVisitor : public Visitor
{
public:
  explicit CodeGenVisitor (std::string_view moduleName = "CMinusModule");

  // Primary code generation entry point.
  void
  codeGen (const AstNodePtr& root);

  // Operator Overloads

  void
  operator() (const ProgramNode& node) override;

  void
  operator() (const VarDeclNode& node) override;

  void
  operator() (const FunDeclNode& node) override;

  void
  operator() (const ParamDeclNode& node) override;

  void
  operator() (const IfStmtNode& node) override;

  void
  operator() (const WhileStmtNode& node) override;

  void
  operator() (const ReturnStmtNode& node) override;

  void
  operator() (const AssignExprNode& node) override;

  void
  operator() (const BinaryExprNode& node) override;

  void
  operator() (const VarExprNode& node) override;

  void
  operator() (const CallExprNode& node) override;

  void
  operator() (const NumExprNode& node) override;

  // Outputs the generated LLVM IR.
  void
  printIR (std::ostream& out = std::cout) const;

private:
  llvm::Value*
  visitWrap (const AstNodePtr& node);

  llvm::Type*
  getLlvmType (const VarDeclNode& node);

  llvm::Type*
  getLlvmType (const ParamDeclNode& node);

  llvm::Type*
  getLlvmType (const FunDeclNode& node);

  // Node-specific codegen helpers.
  llvm::Value*
  codeGenNode (const ProgramNode& n);

  // ...

  llvm::Value*
  codeGenLValue (const VarExprNode& node);

private:
  // LLVM context infrastructure.
  std::unique_ptr<llvm::LLVMContext> context_;
  std::unique_ptr<llvm::Module> module_;
  std::unique_ptr<llvm::IRBuilder<>> builder_;

  // Code generation state tracking.
  llvm::Function* currentFunction_ { nullptr };

  // Two properties added so that the visitor can retain the virtual visitor's
  // void returntype and can inheret instead of creating new structure
  llvm::Value* curRes_ { nullptr };
  llvm::Value* curArg_ { nullptr };
};