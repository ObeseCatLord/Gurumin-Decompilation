#ifndef GURUMIN_GAME_SET_SCRIPT_FLAG_H
#define GURUMIN_GAME_SET_SCRIPT_FLAG_H

#include "game.h"

// The body of Game::SetScriptFlag (0x10002300), expanded inline by the boss update unit (bs004_update.cpp); every
// other unit calls the out-of-line copy defined in app_0003.cpp. Stores `value` in script flag `index` (flag 0 and
// indexes past 3999 stay as they are) and returns 0 for an index out of range, else 1.
inline int Game::SetScriptFlag(int index, int value)
{
    if (index > 3999)
        return 0;
    if (index != 0)
        m_3ee694[index] = value;
    return 1;
}

#endif
