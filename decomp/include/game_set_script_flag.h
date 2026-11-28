#ifndef GURUMIN_GAME_SET_SCRIPT_FLAG_H
#define GURUMIN_GAME_SET_SCRIPT_FLAG_H

#include "game.h"

// The one body of Game::SetScriptFlag (0x10002300). app_0003.cpp defines the out-of-line Game::SetScriptFlag that
// every other unit calls as a forwarder to this function; the boss update unit (bs004_update.cpp) expands it inline
// at its call site, as its original did. Stores `value` in script flag `index` of `game` (flag 0 and indexes past
// 3999 stay as they are) and returns 0 for an index out of range, else 1.
inline int StoreScriptFlag(Game &game, int index, int value)
{
    if (index > 3999)
        return 0;
    if (index != 0)
        game.m_3ee694[index] = value;
    return 1;
}

#endif
