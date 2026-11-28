// Declarations of the APP.dll functions at 0x10010000-0x1001ffff that several source files call.
// One declaration of each: include this header (AGENTS.md rule 2). Each signature follows the
// matched definition where one exists, otherwise the matched callers.
#ifndef GURUMIN_APP_CALLS_1001_H
#define GURUMIN_APP_CALLS_1001_H

struct Node;
struct Vec4;

extern "C" void FUN_100102a0(int index);   // 0x100102a0 SoundLoop_Stop
extern "C" void FUN_100102e0(void);   // 0x100102e0 SoundLoops_StopAll
extern "C" int FUN_10010310(const char *name, float x, float y, float z, int loop, float volume);   // 0x10010310 Sound_PlayAt
extern "C" int FUN_10010420(const char *name, int unused1, int unused2, int loop, float volume);   // 0x10010420 Sound_PlayFile
extern "C" void FUN_10010480(const char *name, int a, int b, int c, int d, int fade);   // 0x10010480 Bgm_StartStream
extern "C" int FUN_10011d40(float a, float b, float c);   // 0x10011d40 Enemy_Respawn
extern "C" int FUN_10011dd0(int index);   // 0x10011dd0 Npc_StandOnGround
extern "C" int FUN_10011f80(int index);   // 0x10011f80 Char_MarkDefeated
extern "C" int FUN_10012100(int value);   // 0x10012100 GameOver_StartQuiet
extern "C" void FUN_10012220(int a, int b);   // 0x10012220 Model_ApplyCommands
extern "C" void FUN_100123d0(void);   // 0x100123d0 Chars_ReloadModels
extern "C" int FUN_10012780(int mode, int index);   // 0x10012780 Char_SetHandToolPlain
extern "C" int FUN_100135b0(void);   // 0x100135b0 Map_ShowEquipment
extern "C" int FUN_100143f0(int index, const char *name);   // 0x100143f0 Char_SetHelmet
extern "C" int FUN_100144c0(int flags, char *text);   // 0x100144c0 Ability_GetDescription
extern "C" int FUN_10014d30(int item);   // 0x10014d30 Helmet_FaceSettings
extern "C" void FUN_10015910(void);   // 0x10015910
extern "C" void FUN_100169c0(int slot, int style);   // 0x100169c0 Ground_BuildHeights
extern "C" int FUN_10017aa0(int id);   // 0x10017aa0 Enemy_FindByKind
extern "C" int FUN_10017ad0(int id);   // 0x10017ad0 Enemy_FindById
extern "C" int FUN_10017bb0(int id);   // 0x10017bb0 EffectSlots_GetValue
extern "C" int FUN_10017c00(const char *name, int x, int y, int z);   // 0x10017c00 Object_Spawn
extern "C" int FUN_10017f20(int code, int value);   // 0x10017f20
extern "C" int FUN_10017fc0(void);   // 0x10017fc0 FadeNodes_Update
extern "C" Node *FUN_10018100(const Vec4 *point);   // 0x10018100 Map_FindRegionAt
extern "C" int FUN_100182a0(void);   // 0x100182a0 Map_UpdateWalls
extern "C" int FUN_1001a390(int index);   // 0x1001a390 Char_PulseScale
extern "C" int FUN_1001a450(int slot, const Vec4 *point);   // 0x1001a450 Slot_HasNoGround
extern "C" int FUN_1001a590(int slot, const Vec4 *unused, float distance);   // 0x1001a590 Shot_ProbeGround
extern "C" int FUN_1001a990(int index, int weapon, int right, int left, int slot);   // 0x1001a990 Char_AttachWeapon
extern "C" int FUN_1001b5b0(int index);   // 0x1001b5b0 Char_UnpackParameter
extern "C" int FUN_1001b7b0(int index);   // 0x1001b7b0
extern "C" int FUN_1001b840(int index);   // 0x1001b840 Char_RandomIdle
extern "C" int FUN_1001b880(int index);   // 0x1001b880 Npc_TalkFacingSimple
extern "C" int FUN_1001c210(int index);   // 0x1001c210 Npc_TalkFacing
extern "C" int FUN_1001d2d0(int index);   // 0x1001d2d0 DigitCounter_Update
extern "C" int FUN_1001d7d0(int index);   // 0x1001d7d0 Char_TickKindCooldown
extern "C" int FUN_1001d920(void);   // 0x1001d920 Carry_StackOnObject
extern "C" int FUN_1001e240(void);   // 0x1001e240 Map_IconTexture
extern "C" int FUN_100119d0(int id, int value, char flag);   // 0x100119d0

#endif
