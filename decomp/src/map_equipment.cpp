// Showing the player's equipment and the house parts on the map model: every part has several versions (nodes
// "h03", "h03a", "h03b", ...); all are hidden first (node state bit 0x20 set, bit 4 cleared), then the version
// chosen by the part's script flag is shown. Version 2 parts also have alpha nodes ("Q0", "QQ0", "QQ0Alpha") that
// are listed for the alpha pass.

#include "node.h"

#include "char_vars.h"
#include "game_vars.h"
#include "map_vars.h"
#include "app_calls_1001.h"


// Finds node `name` in the map model and sets or clears node state bits on it (when it exists).
#define SET_NODE(name, bits)     node = DAT_10255f08->Find(name, 0);     if (node != 0)         node->SetFlags(bits)
#define CLEAR_NODE(name, bits)     node = DAT_10255f08->Find(name, 0);     if (node != 0)         node->ClearFlags(bits)

// Hides every version of one equipment part, then shows the version chosen by its script flag. Version 2 parts also
// list their alpha nodes (`bodyNode`, `alphaNode`, `alphaFade`) for the alpha pass. Called four times by Map_ShowEquipment.
static __forceinline void ShowEquipmentPart(int flag, const char *part, const char *versionA, const char *versionB,
                                     const char *versionBA, const char *alphaNode, const char *alphaFade,
                                     const char *versionCA, const char *bodyNode)
{
    Node *node;
    SET_NODE(part, 0x20);
    CLEAR_NODE(versionA, 4);
    SET_NODE(versionB, 0x20);
    CLEAR_NODE(versionBA, 4);
    SET_NODE(alphaNode, 0x20);
    SET_NODE(alphaFade, 0x20);
    CLEAR_NODE(versionCA, 4);
    CLEAR_NODE(bodyNode, 4);
    if (DAT_10c62edc[flag] == 0)
    {
        CLEAR_NODE(part, 0x20);
        SET_NODE(versionA, 4);
        return;
    }
    if (DAT_10c62edc[flag] == 1)
    {
        CLEAR_NODE(versionB, 0x20);
        SET_NODE(versionBA, 4);
        return;
    }
    if (DAT_10c62edc[flag] == 2)
    {
        CLEAR_NODE(versionB, 0x20);
        SET_NODE(versionBA, 4);
        CLEAR_NODE(alphaNode, 0x20);
        CLEAR_NODE(alphaFade, 0x20);
        SET_NODE(versionCA, 4);
        DAT_1049ef90[DAT_1032d868] = DAT_10255f08->Find(bodyNode, 0);
        DAT_102550c0[DAT_1032d868] = DAT_10255f08->Find(alphaNode, 0);
        DAT_1020aefc[DAT_1032d868] = DAT_10255f08->Find(alphaFade, 0);
        DAT_1032d868++;
    }
}

// 0x100135b0 (Map_ShowEquipment). Shows the versions of the four equipment parts chosen by flags 0x6d6-0x6d9, the
// object set of flag 0x6db (0 = "object", else "object2") and the house of the same flag (3 = the second house),
// then sets bit 4 on the first four listed alpha nodes. When DAT_104bfe6c is set the listed count moves to
// DAT_10219bb8 and the list is emptied. Returns 0.
extern "C" int FUN_100135b0(void)
{
    Node *node;
    ShowEquipmentPart(0x6d6, "h03", "h03a", "h03b", "h03ba", "QQ0", "QQ0Alpha", "h03ca", "Q0");
    ShowEquipmentPart(0x6d7, "h01", "h01a", "h01b", "h01ba", "QQ1", "QQ1Alpha", "h01ca", "Q1");
    ShowEquipmentPart(0x6d8, "h06", "h06a", "h06b", "h06ba", "QQ2", "QQ2Alpha", "h06ca", "Q2");
    ShowEquipmentPart(0x6d9, "h07", "h07a", "h07b", "h07ba", "QQ3", "QQ3Alpha", "h07ca", "Q3");

    SET_NODE("object", 0x20);
    CLEAR_NODE("objecta", 4);
    SET_NODE("object2", 0x20);
    CLEAR_NODE("object2a", 4);
    int room = DAT_10c62edc[0x6db];
    if (room == 0)
    {
        CLEAR_NODE("object", 0x20);
        SET_NODE("objecta", 4);
    }
    else
    {
        CLEAR_NODE("object2", 0x20);
        SET_NODE("object2a", 4);
    }
    SET_NODE("RSObject", 0x20);
    SET_NODE("hibiwall", 0x20);
    SET_NODE("RSObjectAlpha", 0x20);
    CLEAR_NODE("CA_house", 4);
    CLEAR_NODE("houseAyuka", 4);
    CLEAR_NODE("houseAkabe", 4);
    SET_NODE("RSObject2", 0x20);
    SET_NODE("wall", 0x20);
    SET_NODE("RSObject2Alpha", 0x20);
    CLEAR_NODE("CA_house2", 4);
    CLEAR_NODE("houseA2yuka", 4);
    CLEAR_NODE("houseA2kabe", 4);
    if (room != 3)
    {
        CLEAR_NODE("RSObject", 0x20);
        CLEAR_NODE("hibiwall", 0x20);
        CLEAR_NODE("RSObjectAlpha", 0x20);
        SET_NODE("CA_house", 4);
        SET_NODE("houseAyuka", 4);
        SET_NODE("houseAkabe", 4);
    }
    else
    {
        CLEAR_NODE("RSObject2", 0x20);
        CLEAR_NODE("wall", 0x20);
        CLEAR_NODE("RSObject2Alpha", 0x20);
        SET_NODE("CA_house2", 4);
        SET_NODE("houseA2yuka", 4);
        SET_NODE("houseA2kabe", 4);
    }
    if (DAT_1049ef90[0] != 0)
        DAT_1049ef90[0]->SetFlags(4);
    if (DAT_1049ef90[1] != 0)
        DAT_1049ef90[1]->SetFlags(4);
    if (DAT_1049ef90[2] != 0)
        DAT_1049ef90[2]->SetFlags(4);
    if (DAT_1049ef90[3] != 0)
        DAT_1049ef90[3]->SetFlags(4);
    if (DAT_104bfe6c != 0)
    {
        DAT_10219bb8 = DAT_1032d868;
        DAT_1032d868 = 0;
    }
    return 0;
}
