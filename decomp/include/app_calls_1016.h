// Declarations of the APP.dll functions at 0x10160000-0x1016ffff that several source files call.
// One declaration of each: include this header (AGENTS.md rule 2). Each signature follows the
// matched definition where one exists, otherwise the matched callers.
#ifndef GURUMIN_APP_CALLS_1016_H
#define GURUMIN_APP_CALLS_1016_H

struct MeshData;
struct Matrix4;
struct Node;
struct TextureRef;
struct Vec4;

extern "C" int FUN_101614c0(unsigned char *data, int size, char *name, int *sum, unsigned int *check);   // 0x101614c0 ItmScramble
extern "C" int FUN_101616e0(int slot, int left, int top, int right, int bottom, float u0, float v0, float u1, float v1, float z, float alpha, float angle);   // 0x101616e0 Texture_DrawSpritePixels
extern "C" void FUN_10161980(void);   // 0x10161980 ModelTable_Clear
extern "C" int FUN_101619a0(void);   // 0x101619a0 ModelTable_ClearFlags
extern "C" int FUN_10169760(void);   // 0x10169760 ModelNames_FindFree
extern "C" int FUN_10169780(int index, const char *folder, const char *name);   // 0x10169780 ModelNames_SetJoined
extern "C" int FUN_10169840(const char *folder, const char *name, int *freeSlot);   // 0x10169840 ModelNames_Find
extern "C" int FUN_10169970(const MeshData *mesh);   // 0x10169970 MeshCache_AddRef
extern "C" int FUN_10169990(const MeshData *mesh);   // 0x10169990 MeshCache_Release
extern "C" int FUN_101699d0(void);   // 0x101699d0 TextureNames_HasFree
extern "C" int FUN_101699f0(int index, const char *folder, const char *name);   // 0x101699f0 TextureNames_SetJoined
extern "C" int FUN_10169ab0(const char *folder, const char *name, int *freeSlot);   // 0x10169ab0 TextureNames_Find
extern "C" int FUN_10169be0(const TextureRef *texture);   // 0x10169be0 TextureFile_AddRef
extern "C" int FUN_10169c00(const TextureRef *texture);   // 0x10169c00 TextureFile_Release
extern "C" int FUN_1016a8f0(void);   // 0x1016a8f0 Player_ResetMotion
extern "C" int FUN_1016a980(void);   // 0x1016a980 Camera_Reset
extern "C" int FUN_1016ac50(const Vec4 *eye, const Vec4 *target, Matrix4 *a, Matrix4 *b);   // 0x1016ac50 Camera_LookAt
extern "C" int FUN_1016ac90(Node *root, Node *node, int *count);   // 0x1016ac90 Camera_CollectPaths
extern "C" int FUN_1016af50(Node *value);   // 0x1016af50 Camera_StartMove
extern "C" int FUN_1016b010(int mode);   // 0x1016b010 Camera_SetEffectMode
extern "C" float FUN_1016b6c0(void);   // 0x1016b6c0 Camera_TrackPathFrame
extern "C" int FUN_1016be80(Vec4 *target, Vec4 *point);   // 0x1016be80 Camera_LiftOverGround
extern "C" int FUN_1016f900(void);   // 0x1016f900 EffectDefs_Allocate

#endif
