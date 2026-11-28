// Declarations of the APP.dll functions at 0x10130000-0x1013ffff that several source files call.
// One declaration of each: include this header (AGENTS.md rule 2). Each signature follows the
// matched definition where one exists, otherwise the matched callers.
#ifndef GURUMIN_APP_CALLS_1013_H
#define GURUMIN_APP_CALLS_1013_H

extern "C" int FUN_1013e170(char *path, const char *user, const char *base);   // 0x1013e170 UserFolder_Build
extern "C" int FUN_1013e260(char *path, const char *user, const char *base);   // 0x1013e260 UserFolder_FindNt
extern "C" unsigned char *FUN_1013e9d0(int *width, int *height);   // 0x1013e9d0 Screenshot_ReadBackBuffer
extern "C" void FUN_1013f9a0(void);   // 0x1013f9a0 ColourBlends_Update

#endif
