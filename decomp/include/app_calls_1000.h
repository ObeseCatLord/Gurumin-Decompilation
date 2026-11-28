// Declarations of the APP.dll functions at 0x10000000-0x1000ffff that several source files call.
// One declaration of each: include this header (AGENTS.md rule 2). Each signature follows the
// matched definition where one exists, otherwise the matched callers.
#ifndef GURUMIN_APP_CALLS_1000_H
#define GURUMIN_APP_CALLS_1000_H

struct AnimModel;
struct HWND__;
struct Matrix4;
struct Vec4;
typedef struct HWND__ *HWND;

extern "C" HWND FUN_10001570(void);   // 0x10001570 SoundArc_GetWindow
extern "C" int FUN_10001a90(int stream, const char *path, int a, int b, int c, int d);   // 0x10001a90 SoundArc_PlayStream
extern "C" long FUN_10001ba0(int stream);   // 0x10001ba0 SoundArc_StopStream
extern "C" long FUN_10001bf0(int stream, int fadeTime);   // 0x10001bf0 SoundArc_FadeStream
extern "C" long FUN_10001c50(long param);   // 0x10001c50 SoundArc_Command224
extern "C" long FUN_10001c80(long param);   // 0x10001c80 SoundArc_Command225
extern "C" int FUN_1000c020(char *out, const char *text);   // 0x1000c020 Text_Substitute
extern "C" int FUN_1000c620(Matrix4 *world, const Matrix4 *view, int a3, const Matrix4 *shadowMatrix, float shadowX, float shadowY, float shadowZ, int shadowTexture, float shadowScale, int shadowSize, const Vec4 *lightDirection, float modelSize, AnimModel *model, float alpha);   // 0x1000c620 MapRoot_DrawNearbyModels
extern "C" int FUN_1000eb90(void);   // 0x1000eb90 AntiDebug_Check
extern "C" int FUN_1000ebf0(void);   // 0x1000ebf0 ScreenFade_StartIn
extern "C" int FUN_1000e750(void);   // 0x1000e750 AntiTamper_StoreValues

#endif
