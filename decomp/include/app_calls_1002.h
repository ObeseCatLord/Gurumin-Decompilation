// Declarations of the APP.dll functions at 0x10020000-0x1002ffff that several source files call.
// One declaration of each: include this header (AGENTS.md rule 2). Each signature follows the
// matched definition where one exists, otherwise the matched callers.
#ifndef GURUMIN_APP_CALLS_1002_H
#define GURUMIN_APP_CALLS_1002_H

struct Matrix4;
struct Node;
struct Vec4;

extern "C" int FUN_10020090(Node *root, const char *tag, unsigned int mask, Vec4 *position, Vec4 *velocity, Vec4 *hit);   // 0x10020090 Collide_RayThroughRegions
extern "C" int FUN_10020560();   // 0x10020560 Regions_Build
extern "C" int FUN_10020f60(void);   // 0x10020f60 Markers_ProbeGround
extern "C" int FUN_10021380(int map);   // 0x10021380 Map_SetEntryFlags
extern "C" int FUN_10021c80(void);   // 0x10021c80 Sound_UpdateListener
extern "C" int FUN_100225b0(int x, int y);   // 0x100225b0
extern "C" int FUN_100235e0(int mode);   // 0x100235e0 Slots_Reset
extern "C" int FUN_10023900(void);   // 0x10023900 Map_ResetOnEnter
extern "C" int FUN_10024ac0(Node *node, const Vec4 *offset, Matrix4 *matrix, Vec4 *normal, Vec4 *average, int *count, float *depth);   // 0x10024ac0 Collision_AverageNormals
extern "C" int FUN_10026730(int index);   // 0x10026730 Watcher_Update
extern "C" int FUN_10026af0(int index);   // 0x10026af0 Enemy_PickAction_40_25_35
extern "C" int FUN_10026b70(int index);   // 0x10026b70 Enemy_PickAction_60_20_20
extern "C" int FUN_10026bf0(int index);   // 0x10026bf0 Enemy_PickAction_65_35
extern "C" int FUN_10026c50(int index);   // 0x10026c50 EnemyAI_PickSingle
extern "C" int FUN_10026c80(int index);   // 0x10026c80 Enemy_PickAction_60_10_30
extern "C" int FUN_10026d00(int index);   // 0x10026d00 Enemy_PickAction_20_60_20
extern "C" int FUN_10026d80(int index, float minimum);   // 0x10026d80 Enemy_WanderNearHome
extern "C" int FUN_10027400(int index);   // 0x10027400 Enemy_WatchPlayer
extern "C" int FUN_10027560(int index);   // 0x10027560 Enemy_IdleMotion
extern "C" int FUN_10027630(int index, int wander);   // 0x10027630 Enemy_ChasePlayer
extern "C" int FUN_10028360(int index, int endChance);   // 0x10028360 Enemy_TurnToPlayer
extern "C" int FUN_1002a110(int slot, int run);   // 0x1002a110 Char_WalkRoute
extern "C" int FUN_1002a340(int index);   // 0x1002a340 Char_RunScript
extern "C" int FUN_1002a490(int index);   // 0x1002a490 Block_Update
extern "C" int FUN_1002ebf0(int index);   // 0x1002ebf0 DamageZone_Update
extern "C" int FUN_1002ee70(int slot);   // 0x1002ee70 Char_UpdateShoves

#endif
