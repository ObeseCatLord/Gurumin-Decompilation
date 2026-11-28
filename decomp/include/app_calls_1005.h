// Declarations of the APP.dll functions at 0x10050000-0x1005ffff that several source files call.
// One declaration of each: include this header (AGENTS.md rule 2). Each signature follows the
// matched definition where one exists, otherwise the matched callers.
#ifndef GURUMIN_APP_CALLS_1005_H
#define GURUMIN_APP_CALLS_1005_H

struct Vec4;

extern "C" int FUN_100509e0(int index, Vec4 *wall, Vec4 *ground, float *wallDistance, float *height, float *drop, float reach);   // 0x100509e0 Char_ProbeSideStep
extern "C" int FUN_1005f640(int slot);   // 0x1005f640 Switch_TurnOff

#endif
