// Declarations of the APP.dll functions at 0x100d0000-0x100dffff that several source files call.
// One declaration of each: include this header (AGENTS.md rule 2). Each signature follows the
// matched definition where one exists, otherwise the matched callers.
#ifndef GURUMIN_APP_CALLS_100D_H
#define GURUMIN_APP_CALLS_100D_H

extern "C" int FUN_100d2110(int index);   // 0x100d2110
extern "C" int FUN_100dfcf0(int index);   // 0x100dfcf0 Char_RunBehaviour

#endif
