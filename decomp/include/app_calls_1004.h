// Declarations of the APP.dll functions at 0x10040000-0x1004ffff that several source files call.
// One declaration of each: include this header (AGENTS.md rule 2). Each signature follows the
// matched definition where one exists, otherwise the matched callers.
#ifndef GURUMIN_APP_CALLS_1004_H
#define GURUMIN_APP_CALLS_1004_H

extern "C" int FUN_10044560(int index);   // 0x10044560 Enemy_Pendulum
extern "C" int FUN_10044b10(int index);   // 0x10044b10 Npc_PatrolRoute
extern "C" int FUN_100451c0(int index);   // 0x100451c0 Npc_WalkRoute
extern "C" int FUN_10045830(int index);   // 0x10045830 Npc_SleepUntilWoken
extern "C" int FUN_10045b80(int index);   // 0x10045b80 Char_IdleWatchPlayer
extern "C" int FUN_10045c30(int index);   // 0x10045c30 Npc_WaitFacingAway
extern "C" int FUN_10045ed0(int slot);   // 0x10045ed0 Npc_ApproachPlayer
extern "C" int FUN_10046f10(int index);   // 0x10046f10 Enemy_AppearNearby
extern "C" int FUN_10047400(int index);   // 0x10047400 Char_UpdateGroup
extern "C" int FUN_10047a10(int index);   // 0x10047a10 Npc_RideBehindMarker
extern "C" int FUN_10048050(int index);   // 0x10048050 Npc_HoverCarrier
extern "C" int FUN_10048e90(int index);   // 0x10048e90 Enemy_DropIn
extern "C" int FUN_10049240(int index);   // 0x10049240 Enemy_DropInWhenNear
extern "C" int FUN_1004d4b0();   // 0x1004d4b0 Regions_Update

#endif
