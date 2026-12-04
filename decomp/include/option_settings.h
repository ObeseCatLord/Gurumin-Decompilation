// The option block the game loads at startup (0x10c66590). Only the two fields below are read in this DLL (by
// FUN_10015910, app_0010.cpp); the rest of the block up to DAT_10c6670c is not referenced by any code here.
#ifndef GURUMIN_OPTION_SETTINGS_H
#define GURUMIN_OPTION_SETTINGS_H

struct OptionSettings
{
    int mode;   // 0..2, copied to DAT_104c0131
    int flag;   // on/off, copied to DAT_104c0130
};
extern "C" OptionSettings g_optionSettings;

#endif
