// Declarations of the APP.dll functions at 0x10070000-0x1007ffff that several source files call.
// One declaration of each: include this header (AGENTS.md rule 2). Each signature follows the
// matched definition where one exists, otherwise the matched callers.
#ifndef GURUMIN_APP_CALLS_1007_H
#define GURUMIN_APP_CALLS_1007_H

extern "C" int FUN_10079470(int slot, int halfSpeed);   // 0x10079470 Char_HikariButtonRide
extern "C" int FUN_1007b870(int index);   // 0x1007b870 Npc_GatedRouteCarrier

#endif
