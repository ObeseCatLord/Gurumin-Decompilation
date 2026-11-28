// The script language's library built-ins (script_operators.cpp): the math functions, rand, abs, the int/float
// conversions and strcmp that every script can call. Their handler is registered by ListBank::InitLibrary
// (listbank.cpp). This is the one declaration of these: include this header, never redeclare them.
#ifndef GURUMIN_SCRIPT_LIBRARY_BUILTIN_H
#define GURUMIN_SCRIPT_LIBRARY_BUILTIN_H

#include "listbank.h"

// Ids of the library built-ins (the id is the second argument of ListBank::RegisterBuiltin); the handler picks the
// function by id, so the ids run without gaps from sin to strcmp.
enum LibraryBuiltin
{
    LIBRARY_BUILTIN_SIN = 0x2774,    // float sin(float)
    LIBRARY_BUILTIN_COS,             // float cos(float)
    LIBRARY_BUILTIN_TAN,             // float tan(float)
    LIBRARY_BUILTIN_ATAN,            // float atan(float)
    LIBRARY_BUILTIN_ATAN2,           // float atan2(float, float)
    LIBRARY_BUILTIN_SQRT,            // float sqrt(float)
    LIBRARY_BUILTIN_RAND,            // int rand(): the next entry of the game's random table
    LIBRARY_BUILTIN_ABS,             // int abs(int)
    LIBRARY_BUILTIN_FABS,            // float fabs(float)
    LIBRARY_BUILTIN_ITOF,            // float itof(int)
    LIBRARY_BUILTIN_FTOI,            // int ftoi(float): truncates
    LIBRARY_BUILTIN_ASIN,            // float asin(float)
    LIBRARY_BUILTIN_ACOS,            // float acos(float)
    LIBRARY_BUILTIN_SINH,            // float sinh(float)
    LIBRARY_BUILTIN_COSH,            // float cosh(float)
    LIBRARY_BUILTIN_TANH,            // float tanh(float)
    LIBRARY_BUILTIN_POW,             // float pow(float, float)
    LIBRARY_BUILTIN_CEIL,            // float ceil(float)
    LIBRARY_BUILTIN_FLOOR,           // float floor(float)
    LIBRARY_BUILTIN_EXP,             // float exp(float)
    LIBRARY_BUILTIN_LOG,             // float log(float)
    LIBRARY_BUILTIN_LOG10,           // float log10(float)
    LIBRARY_BUILTIN_MAX,             // float _max(float, float)
    LIBRARY_BUILTIN_MIN,             // float _min(float, float)
    LIBRARY_BUILTIN_STRCMP           // int strcmp(string, string): kana-insensitive (katakana = hiragana)
};

// 0x10005a70 (Script_LibraryBuiltin), script_operators.cpp (C++ linkage, like Script_GameBuiltin).
// Runs the library built-in `id` with its arguments `args`; leaves the result of the call in `bank`.
void Script_LibraryBuiltin(int id, ScriptArgument *args, ListBank *bank);

#endif
