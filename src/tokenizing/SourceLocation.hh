/******************************************************************************
 File Name:    SourceLocation.cc
 Author:       Micah Schafer
 Date:         December 2, 2026

 Defines a struct containing positional information for a token
 *****************************************************************************/

#pragma once

struct SourceLocation
{
  unsigned line { 1 };
  unsigned column { 1 };
};