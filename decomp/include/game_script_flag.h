#ifndef GURUMIN_GAME_SCRIPT_FLAG_H
#define GURUMIN_GAME_SCRIPT_FLAG_H

#include "game.h"

// The body of Game::TestScriptFlag (0x100022b0). It lives apart from game.h because the translation units that
// include this header expand the test inline, while the boss update units (bs004_update.cpp, bs005_update.cpp)
// never saw the body and call the out-of-line copy at every site. Those two units include only game.h.
// Tests script flag `index` (4000 flags in m_3ee694, saved with the game). A negative index tests that the
// flag is clear. Flag 0 is always set; out-of-range indexes read as clear (or as set for the negated test).
inline int Game::TestScriptFlag(int index)
{
    if (index < 0)
    {
        index = -index;
        if (index > 3999)
            return 1;
        return m_3ee694[index] == 0;
    }
    if (index > 3999)
        return 0;
    if (index == 0)
        return 1;
    return m_3ee694[index];
}

#endif
