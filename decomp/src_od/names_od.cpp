// Functions from a translation unit compiled without optimisation but with intrinsics (/Od /Oi): frame pointer,
// every local on the stack, int3 padding, strcpy expanded inline.
// Build with: tools/variants.py ..\src_od\<file> 1 /Od /Oi  (not part of build_all).
#include <string.h>

#include "name_paths.h"

// 0x1013e6f0. Registers `name` in slot `index` with the path that replaces it in Names_Expand. Returns 0.
extern "C" int FUN_1013e6f0(int index, const char *name, const char *path)
{
    strcpy(DAT_10f0ec60[index], name);
    strcpy(DAT_10f0d548[index], path);
    return 0;
}

// 0x1013e790 (Names_Expand). Copies `text` to `out`, replacing every occurrence of the four registered names
// (FUN_1013e6f0) by their paths; at each step the name found earliest in the rest of the text is replaced. Returns 1.
extern "C" int FUN_1013e790(char *out, const char *text)
{
    // The local names matter: in /Od code the compiler orders the frame slots by a hash of the names, and these
    // names give the original's order.
    const char *src = text;
    int nearest;
    int found;
    int where[NAME_PATH_SLOTS];   // where each name occurs next (0 = not found)
    int j;
    out[0] = 0;
    while (1)
    {
        found = nearest = 0;
        for (j = 0; j < NAME_PATH_SLOTS; j++)
        {
            where[j] = 0;
            if (DAT_10f0ec60[j][0] != 0)
                where[j] = (int)strstr(src, DAT_10f0ec60[j]);
            if (where[j] != 0 && (found == 0 || where[j] < where[nearest]))
            {
                found = 1;
                nearest = j;
            }
        }
        if (found != 0)
        {
            int length = strlen(out);
            int count = where[nearest] - (int)src;
            strncpy(out + length, src, count);
            out[length + count] = 0;
            strcat(out, DAT_10f0d548[nearest]);
            src = (const char *)where[nearest] + strlen(DAT_10f0ec60[nearest]);
        }
        else
        {
            strcat(out, src);
            break;
        }
    }
    return 1;
}
