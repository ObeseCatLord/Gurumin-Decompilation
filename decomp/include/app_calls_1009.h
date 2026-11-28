// Declarations of the APP.dll functions at 0x10090000-0x1009ffff that several source files call.
// One declaration of each: include this header (AGENTS.md rule 2). Each signature follows the
// matched definition where one exists, otherwise the matched callers.
#ifndef GURUMIN_APP_CALLS_1009_H
#define GURUMIN_APP_CALLS_1009_H

extern "C" int FUN_10092af0(int code, int value);   // 0x10092af0 Scene_HostCallback
extern "C" int FUN_10098be0(int index);   // 0x10098be0 Enemy_ShoveAndBlast
extern "C" int FUN_10099040(int index);   // 0x10099040 Enemy_StrafeAndLunge
extern "C" int FUN_10099b30(int index);   // 0x10099b30 Enemy_StrafeAndBurst
extern "C" int FUN_1009a690(int index);   // 0x1009a690 Enemy_StrafeAndShoot
extern "C" int FUN_1009b120(int index);   // 0x1009b120 Enemy_HopAndStrafe
extern "C" int FUN_1009c070(int index);   // 0x1009c070 Enemy_FlyAndStrafe
extern "C" int FUN_1009d100(int index);   // 0x1009d100 Enemy_ChaseAndBlast
extern "C" int FUN_1009d490(int index);   // 0x1009d490 Enemy_ChaseAndSlash
extern "C" int FUN_1009ddd0(int slot);   // 0x1009ddd0 Kind4a_Update
extern "C" int FUN_1009dfd0(int index);   // 0x1009dfd0 Enemy_FollowAndBlast
extern "C" int FUN_1009e2d0(int index);   // 0x1009e2d0 Char_UpdateKind47to51

#endif
