/******************************************************************************
 File Name:    SemanticAnalysis.hh
 Description:  Semantic Analysis Visitor class definition for CMinus language
 Author:       Micah Schafer
 Date:         November 16, 2026

 *****************************************************************************/

/*****************************************************************************/
// Includes

#include <llvm/IR/Instructions.h>
#include <llvm/IR/Type.h>
#include <llvm/Support/raw_os_ostream.h>
#include <ranges>

#include "CodeGenVisitor.hh"
#include "ast/Ast.hh"
#include "utils/Util.hh"
#include <llvm/TargetParser/Host.h>

/*****************************************************************************/
// SemanticAnalysisVisitor Class Definition

CodeGenVisitor::CodeGenVisitor (std::string_view moduleName)
    : context_ (std::make_unique<llvm::LLVMContext> ()),
      module_ (std::make_unique<llvm::Module> (moduleName, *context_)),
      builder_ (std::make_unique<llvm::IRBuilder<>> (*context_))
{
  // Set target to silence warnings
  module_->setTargetTriple (
    llvm::Triple (llvm::sys::getDefaultTargetTriple ()));
}

// Primary code generation entry point.
void
CodeGenVisitor::codeGen (const AstNodePtr& root)
{
  visit (root);
}

// Outputs the generated LLVM IR.
void
CodeGenVisitor::printIR (std::ostream& out) const
{
  llvm::raw_os_ostream os (out);
  module_->print (os, nullptr);
}

/*********************************************************************
 * OPERATOR OVERLOADS
 *********************************************************************/

void
CodeGenVisitor::operator() (const ProgramNode& node)
{
  //   Build their function types: input is i32 () and output is void (i32).

  llvm::FunctionType* inputFunType =
    llvm::FunctionType::get (llvm::Type::getInt32Ty (*context_), false);

  llvm::FunctionType* outputFunType =
    llvm::FunctionType::get (llvm::Type::getVoidTy (*context_),
                             llvm::Type::getInt32Ty (*context_),
                             false);

  inputDecl.llvmValue = llvm::Function::Create (
    inputFunType, llvm::Function::ExternalLinkage, "input", *module_);

  outputDecl.llvmValue = llvm::Function::Create (
    outputFunType, llvm::Function::ExternalLinkage, "output", *module_);

  for (const auto& decl : node.declarations)
    visit (decl);
}

void
CodeGenVisitor::operator() (const VarDeclNode& node)
{
  auto intType = llvm::Type::getInt32Ty (*context_);
  llvm::Type* nodeType { intType };

  if (node.arraySize)
    nodeType = llvm::ArrayType::get (intType, node.arraySize.value ());

  // If Global Var
  if (currentFunction_ == nullptr)
  {
    node.llvmValue =
      new llvm::GlobalVariable (*module_,
                                nodeType,
                                false,
                                llvm::GlobalValue::ExternalLinkage,
                                llvm::UndefValue::get (nodeType),
                                node.identifier);
  }

  // If Local Var
  else
  {
    llvm::IRBuilder<> tmpBuilder (&currentFunction_->getEntryBlock (),
                                  currentFunction_->getEntryBlock ().begin ());
    node.llvmValue =
      tmpBuilder.CreateAlloca (nodeType, nullptr, node.identifier);
  }
}

void
CodeGenVisitor::operator() (const FunDeclNode& node)
{
  llvm::Type* nodeType { getLlvmType (node) };

  // Unwrap the param types that the function type needs
  std::vector<llvm::Type*> paramTypes =
    node.params |
    std::views::transform (
      [&] (const AstNodePtr& par)
      { return getLlvmType (std::get<ParamDeclNode> (par->data)); }) |
    std::ranges::to<std::vector> ();

  llvm::FunctionType* funcType =
    llvm::FunctionType::get (nodeType, paramTypes, false);

  // Create llvm function and attach to node
  auto* funct = llvm::Function::Create (
    funcType, llvm::Function::ExternalLinkage, node.identifier, *module_);
  node.llvmValue = funct;

  // Create entry basic block for function
  auto* entry = llvm::BasicBlock::Create (*context_, "entry", funct);
  builder_->SetInsertPoint (entry);
  currentFunction_ = funct;

  // Setup each param recursively
  for (unsigned i : std::views::iota (0u, node.params.size ()))
  {
    curArg_ = funct->getArg (i);
    visit (node.params[i]);
  }
  curArg_ = nullptr;

  // Setup body recursively
  visit (node.body);

  // Check if the block is the last of the function and add a return based on
  // the return type of the function
  if (!builder_->GetInsertBlock ()->getTerminator ())
  {
    if (nodeType->isVoidTy ())
      builder_->CreateRetVoid ();
    else
      builder_->CreateRet (builder_->getInt32 (0));
  }

  currentFunction_ = nullptr;
}

void
CodeGenVisitor::operator() (const ParamDeclNode& node)
{
  curArg_->setName (node.identifier);

  if (node.isArray)
    node.llvmValue = curArg_;
  else
  {
    auto* alloca =
      builder_->CreateAlloca (curArg_->getType (), nullptr, node.identifier);
    builder_->CreateStore (curArg_, alloca);
    node.llvmValue = alloca;
  }
}

void
CodeGenVisitor::operator() (const IfStmtNode& node)
{
  // Get correct type from comparing condVal (an int) against 0
  auto condVal =
    builder_->CreateICmpNE (visitWrap (node.condition), builder_->getInt32 (0));

  // Setup 2 or 3 blocks (Depending on if there is an else statement)
  auto* thenBlock =
    llvm::BasicBlock::Create (*context_, "then", currentFunction_);

  bool hasElse { node.elseStmt != nullptr };

  llvm::BasicBlock* elseBlock {};
  if (hasElse)
    elseBlock = llvm::BasicBlock::Create (*context_, "else", currentFunction_);

  auto* postIfBlock =
    llvm::BasicBlock::Create (*context_, "postIf", currentFunction_);

  // Jump to thenBlock if true, or the else/postIf block depending on if
  // there's an else
  builder_->CreateCondBr (
    condVal, thenBlock, (hasElse ? elseBlock : postIfBlock));

  // Set insert point to then block, visit to handle statement codeGen
  builder_->SetInsertPoint (thenBlock);
  visitWrap (node.thenStmt);
  builder_->CreateBr (postIfBlock);

  // If there is an else, set insert point to else block, visit to handle
  // statement codeGen
  if (hasElse)
  {
    builder_->SetInsertPoint (elseBlock);
    visitWrap (node.elseStmt);
    builder_->CreateBr (postIfBlock);
  }

  // Set insert at the merge point after taking care of branches
  builder_->SetInsertPoint (postIfBlock);
}

void
CodeGenVisitor::operator() (const WhileStmtNode& node)
{
  // Setup 3 blocks (cond, body, and a post-while block)
  auto* condBlock =
    llvm::BasicBlock::Create (*context_, "condition", currentFunction_);

  auto* bodyBlock =
    llvm::BasicBlock::Create (*context_, "body", currentFunction_);

  auto* postWhileBlock =
    llvm::BasicBlock::Create (*context_, "postWhile", currentFunction_);

  // Jump to condition to test
  builder_->CreateBr (condBlock);
  builder_->SetInsertPoint (condBlock);

  // Get correct type from comparing condVal (an int) against 0
  auto condVal =
    builder_->CreateICmpNE (visitWrap (node.condition), builder_->getInt32 (0));

  // Branch to body if true, or postWhile if false
  builder_->CreateCondBr (condVal, bodyBlock, postWhileBlock);

  // Visit will handle codeGen for body,
  // Afterward, check cond again
  builder_->SetInsertPoint (bodyBlock);
  visitWrap (node.body);
  builder_->CreateBr (condBlock);

  // After breaking because of condition being false falls through to post-while
  // block
  builder_->SetInsertPoint (postWhileBlock);
}

void
CodeGenVisitor::operator() (const ReturnStmtNode& node)
{
  if (node.expr != nullptr)
    builder_->CreateRet (visitWrap (node.expr));
  else
    builder_->CreateRetVoid ();

  // Any code after a return stmt are caught in a dead block
  auto* dead =
    llvm::BasicBlock::Create (*context_, "afterRet", currentFunction_);
  builder_->SetInsertPoint (dead);
}

void
CodeGenVisitor::operator() (const AssignExprNode& node)
{
  llvm::Value* rVal = visitWrap (node.expression);

  llvm::Value* lVal = codeGenLValue (std::get<VarExprNode> (node.var->data));

  builder_->CreateStore (rVal, lVal);

  curRes_ = rVal;
}

void
CodeGenVisitor::operator() (const BinaryExprNode& node)
{
  auto lVal = visitWrap (node.left);
  auto rVal = visitWrap (node.right);

  switch (node.op)
  {
    case TokenType::Plus:
      curRes_ = builder_->CreateAdd (lVal, rVal);
      return;
    case TokenType::Minus:
      curRes_ = builder_->CreateSub (lVal, rVal);
      return;
    case TokenType::Multiply:
      curRes_ = builder_->CreateMul (lVal, rVal);
      return;
    case TokenType::Divide:
      curRes_ = builder_->CreateSDiv (lVal, rVal);
      return;
    case TokenType::Less:
      curRes_ = builder_->CreateZExt (builder_->CreateICmpSLT (lVal, rVal),
                                      builder_->getInt32Ty ());
      return;
    case TokenType::LessEqual:
      curRes_ = builder_->CreateZExt (builder_->CreateICmpSLE (lVal, rVal),
                                      builder_->getInt32Ty ());
      return;
    case TokenType::Greater:
      curRes_ = builder_->CreateZExt (builder_->CreateICmpSGT (lVal, rVal),
                                      builder_->getInt32Ty ());
      return;
    case TokenType::GreaterEqual:
      curRes_ = builder_->CreateZExt (builder_->CreateICmpSGE (lVal, rVal),
                                      builder_->getInt32Ty ());
      return;
    case TokenType::Equal:
      curRes_ = builder_->CreateZExt (builder_->CreateICmpEQ (lVal, rVal),
                                      builder_->getInt32Ty ());
      return;
    case TokenType::NotEqual:
      curRes_ = builder_->CreateZExt (builder_->CreateICmpNE (lVal, rVal),
                                      builder_->getInt32Ty ());
      return;
    default:
      curRes_ = nullptr;
      return;
  }
}

void
CodeGenVisitor::operator() (const VarExprNode& node)
{

  llvm::Value* val = codeGenLValue (node);

  // If array with no index, return baseptr of array as val
  if (node.index == nullptr && isArray (node.declNode))
    curRes_ = val;
  else
    // Emit the load
    curRes_ = builder_->CreateLoad (
      llvm::Type::getInt32Ty (*context_), val, node.identifier);
}

void
CodeGenVisitor::operator() (const CallExprNode& node)
{

  // If there isn't a decl node, assume built-in and lookup in the module
  llvm::Function* funct =
    node.declNode ? llvm::cast<llvm::Function> (node.declNode->llvmValue)
                  : module_->getFunction (node.identifier);

  std::vector<llvm::Value*> argsVec;
  for (const auto& arg : node.args)
  {
    auto val = visitWrap (arg);
    argsVec.push_back (val);
  }

  curRes_ = builder_->CreateCall (funct, argsVec);
}

void
CodeGenVisitor::operator() (const NumExprNode& node)
{
  curRes_ = builder_->getInt32 (node.value);
}

/*********************************************************************
 * HELPERS
 *********************************************************************/

// Three helpers for getting the llvm type of different nodes
// Overloaded for VarDecl, ParamDecl, and FunDecl
llvm::Type*
CodeGenVisitor::getLlvmType (const VarDeclNode& node)
{
  auto* intType = llvm::Type::getInt32Ty (*context_);
  if (node.arraySize)
    return llvm::ArrayType::get (intType, node.arraySize.value ());
  return intType;
}

llvm::Type*
CodeGenVisitor::getLlvmType (const ParamDeclNode& node)
{
  if (node.isArray)
    return llvm::PointerType::getUnqual (*context_);
  return llvm::Type::getInt32Ty (*context_);
}

llvm::Type*
CodeGenVisitor::getLlvmType (const FunDeclNode& node)
{
  if (node.returnType == TypeSpecifier::Int)
    return llvm::Type::getInt32Ty (*context_);
  return llvm::Type::getVoidTy (*context_);
}

llvm::Value*
CodeGenVisitor::codeGenLValue (const VarExprNode& node)
{
  // Get value from llvmValue fields shared by both ParamDecl and
  // VarDecl
  llvm::Value* val =
    std::visit ([] (const auto& n) { return n->llvmValue; }, node.declNode);

  // If it's an array, calculate the index
  if (node.index != nullptr)
  {
    visit (node.index);
    val =
      builder_->CreateGEP (llvm::Type::getInt32Ty (*context_), val, curRes_);
  }
  return val;
}

llvm::Value*
CodeGenVisitor::visitWrap (const AstNodePtr& node)
{
  visit (node);
  return curRes_;
}