// The BS_003 model (a boss of the game, loaded on a character slot) in one of five texture variants: four textures
// are loaded for the variant and put on the model's parts (BS_003.lwo, BS_003w.lwo, ...).

#include "bs003_variant.h"

// 0x10034920 (Bs003_SetVariant). Out-of-line copy of Bs003ApplyVariant (bs003_variant.h); returns 0.
extern "C" int FUN_10034920(int index, int variant)
{
    return Bs003ApplyVariant(index, variant);
}
