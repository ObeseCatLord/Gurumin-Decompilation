// Declarations of functions without an address-style name that several source files call.
// One declaration of each: include this header (AGENTS.md rule 2). Each signature follows the
// matched definition where one exists, otherwise the matched callers.
#ifndef GURUMIN_APP_CALLS_MISC_H
#define GURUMIN_APP_CALLS_MISC_H

struct Bgm_CheckHeader;
struct TestDat_Load;

extern "C" int Bgm_CheckHeader(char *name, int sum, unsigned int check);   // 0xBgm_CheckHeader
extern "C" int TestDat_Load(void);   // 0xTestDat_Load

#endif
