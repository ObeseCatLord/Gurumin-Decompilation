// Declarations of the APP.dll functions at 0x10030000-0x1003ffff that several source files call.
// One declaration of each: include this header (AGENTS.md rule 2). Each signature follows the
// matched definition where one exists, otherwise the matched callers.
#ifndef GURUMIN_APP_CALLS_1003_H
#define GURUMIN_APP_CALLS_1003_H

struct Vec4;

extern "C" int FUN_100347d0(int index);   // 0x100347d0 Char_FollowLeader
extern "C" int FUN_10034c80(int index);   // 0x10034c80 Char_StartDefeat
extern "C" int FUN_10034cc0(int self, const Vec4 &step, int range);   // 0x10034cc0 Party_BlocksMove
extern "C" int FUN_10034e80(int index, const Vec4 *offset, int range);   // 0x10034e80 Char_NearParty
extern "C" void FUN_10034fe0(void);   // 0x10034fe0 Groups_Clear
extern "C" int FUN_1003ac20(const char *name, const Vec4 *position, float volume);   // 0x1003ac20 Sound_PlayWav
extern "C" int FUN_1003b670(int value);   // 0x1003b670 GameOver_Start
extern "C" int FUN_1003bba0(unsigned int flags, char *out);   // 0x1003bba0 Ability_BuildList
extern "C" int FUN_1003c370(int item, float alpha, int x);   // 0x1003c370 Item_DrawCaption
extern "C" int FUN_1003e650(int value, int x, int y, int z, const char *name, int id);   // 0x1003e650 EffectSlot_StartModel

#endif
