// Declarations of the APP.dll functions at 0x100e0000-0x100effff that several source files call.
// One declaration of each: include this header (AGENTS.md rule 2). Each signature follows the
// matched definition where one exists, otherwise the matched callers.
#ifndef GURUMIN_APP_CALLS_100E_H
#define GURUMIN_APP_CALLS_100E_H

extern "C" int FUN_100e2080(int index);   // 0x100e2080 Enemy_UpdateAI_A
extern "C" int FUN_100e2110(int index);   // 0x100e2110 Enemy_UpdateAI_B
extern "C" int FUN_100e2440(int index);   // 0x100e2440 Enemy_UpdateAI_C
extern "C" int FUN_100e24d0(int index);   // 0x100e24d0 Enemy_UpdateAI_D
extern "C" int FUN_100e2560(int index);   // 0x100e2560 Enemy_UpdateAI_E

#endif
