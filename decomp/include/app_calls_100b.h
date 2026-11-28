// Declarations of the APP.dll functions at 0x100b0000-0x100bffff that several source files call.
// One declaration of each: include this header (AGENTS.md rule 2). Each signature follows the
// matched definition where one exists, otherwise the matched callers.
#ifndef GURUMIN_APP_CALLS_100B_H
#define GURUMIN_APP_CALLS_100B_H

extern "C" int FUN_100b1520(int index);   // 0x100b1520 Npc_WatchForPlayer
extern "C" int FUN_100b1800(int index);   // 0x100b1800 Npc_GroupWatch
extern "C" int FUN_100b1ff0(int index);   // 0x100b1ff0 Npc_FaceAndTalk
extern "C" int FUN_100b23b0(int index);   // 0x100b23b0 Npc_ChildFollow
extern "C" int FUN_100b3430(int index);   // 0x100b3430 Npc_RiseWhenSeen
extern "C" int FUN_100b4300(int index);   // 0x100b4300 Npc_RaiseAlarm
extern "C" int FUN_100b4930(int index);   // 0x100b4930 Npc_RideAlarm
extern "C" int FUN_100b5550(int index);   // 0x100b5550 Npc_GreetWhenNear
extern "C" int FUN_100b58a0(int index, int wakeEnemies);   // 0x100b58a0 Npc_TalkWhenNear
extern "C" int FUN_100b5ae0(int index);   // 0x100b5ae0 Npc_Idle
extern "C" int FUN_100b6290(int index);   // 0x100b6290 Npc_RunToMarker
extern "C" int FUN_100b7b10(int index);   // 0x100b7b10 Npc_Lookout
extern "C" int FUN_100b8220(int index);   // 0x100b8220 Npc_Greet
extern "C" int FUN_100b9930(int index);   // 0x100b9930 Enemy_DragToPit
extern "C" int FUN_100ba040(void);   // 0x100ba040 Npc_PlayGreeting
extern "C" int FUN_100bcb30(int index);   // 0x100bcb30 Enemy_UpdateBehaviour

#endif
