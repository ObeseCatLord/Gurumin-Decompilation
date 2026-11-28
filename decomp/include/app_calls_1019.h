// Declarations of the APP.dll functions at 0x10190000-0x1019ffff that several source files call.
// One declaration of each: include this header (AGENTS.md rule 2). Each signature follows the
// matched definition where one exists, otherwise the matched callers.
#ifndef GURUMIN_APP_CALLS_1019_H
#define GURUMIN_APP_CALLS_1019_H

struct Matrix4;
struct Node;
struct Vec4;

extern "C" void FUN_101997f0(void);   // 0x101997f0 RenderOptions_Reset
extern "C" int FUN_10199880(Node *node, const void *extra, const Matrix4 *matrix, const Vec4 *a, const Vec4 *b, char flags);   // 0x10199880 RenderQueue_Push
extern "C" int FUN_10199dc0(float red, float green, float blue, float density, float nearZ, float farZ);   // 0x10199dc0 Projection_Set

#endif
