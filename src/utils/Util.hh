/******************************************************************************
 File Name:    Util.hh
 Author:       Micah Schafer
 Date:         December 2, 2026

 Defines extra utilities and functions
 *****************************************************************************/

#ifndef UTIL_HH
#define UTIL_HH

#include "ast/Ast.hh"

bool
isArray (VarDeclSymbol sym);

inline FunDeclNode inputDecl { .returnType = TypeSpecifier::Int,
                               .identifier = "input" };

inline FunDeclNode outputDecl { .returnType = TypeSpecifier::Void,
                                .identifier = "output" };

#endif