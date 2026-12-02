/******************************************************************************
 File Name:    CMFlags.hh
 Author:       Micah Schafer
 Date:         December 2, 2026

 Defines a struct to keep track of a session's invoked flags
 *****************************************************************************/

struct CMFlags
{
  bool fileInputted { false };
  bool printTokens { false };
  bool outputTokens { false };
  bool printAst { false };
  bool outputAst { true };
};