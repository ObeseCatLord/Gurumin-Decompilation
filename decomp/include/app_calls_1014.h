// Declarations of the APP.dll functions at 0x10140000-0x1014ffff that several source files call.
// One declaration of each: include this header (AGENTS.md rule 2). Each signature follows the
// matched definition where one exists, otherwise the matched callers.
#ifndef GURUMIN_APP_CALLS_1014_H
#define GURUMIN_APP_CALLS_1014_H

struct IDirect3DTexture9Like;
struct IUnknownLike;

extern "C" int FUN_10144040(void);   // 0x10144040 Render_DrawBlueSquare
extern "C" int FUN_101441b0(void);   // 0x101441b0 Render_DrawBlackSquare
extern "C" void FUN_10147760(void);   // 0x10147760 BufferPool_ReleaseDynamic
extern "C" int FUN_101477c0(int slot);   // 0x101477c0 Texture_ReleaseSlot
extern "C" int FUN_10147880(IUnknownLike **vertexBuffer, int vertexBytes, IUnknownLike **indexBuffer, int indexBytes);   // 0x10147880 MeshBuffers_Create
extern "C" int FUN_10147a00(void);   // 0x10147a00 TextureSlots_Age
extern "C" void FUN_10148280(void);   // 0x10148280 BufferPool_ReleaseAll
extern "C" int FUN_10148350(void);   // 0x10148350 TexCache_ReleaseAll
extern "C" int FUN_101483a0(void);   // 0x101483a0 BufferPool_ReleaseAll
extern "C" int FUN_101483f0(void);   // 0x101483f0 TexCache_Age
extern "C" int FUN_10148410(void);   // 0x10148410 BufferPool_Alloc
extern "C" int FUN_101484b0(int index, int width, int height);   // 0x101484b0 TexCache_Invalidate
extern "C" int FUN_10148520(int index, int width, int height);   // 0x10148520 TexCache_Free
extern "C" IUnknownLike *FUN_10148590(int index, IDirect3DTexture9Like *source, int width, int height, int mode);   // 0x10148590 TexturePool_Get
extern "C" void FUN_1014b390(void);   // 0x1014b390

#endif
