// World_HandleTouchEvent: the game's hook for touches reported by the collision test (DAT_11b044fc).

#include <math.h>
#include <string.h>

#include "vec4.h"
#include "matrix4.h"
#include "node.h"
#include "anim_model.h"
#include "char_slot.h"
#include "char_state.h"
#include "char_tables.h"
#include "char_vars.h"
#include "engine_library.h"
#include "game.h"
#include "game_frame.h"
#include "game_vars.h"
#include "map_setup.h"
#include "map_trigger_setup.h"
#include "menu_save_load.h"
#include "render_vars.h"
#include "scene_command_ids.h"
#include "script_system.h"
#include "sound_vars.h"
#include "ui_vars.h"
#include "item_dictionary.h"
#include "dodge_game.h"
#include "hikari_button.h"
#include "effect_hit_hook.h"
#include "node_collision.h"
#include "touch_event.h"

// Damage of the light and heavy attack by difficulty (DAT_10c635f8: 0 normal, 1 easy, 2 hard). On hard the damage
// depends on the hard level (DAT_10c66cc0).
#define DIFFICULTY_NORMAL 0
#define DIFFICULTY_EASY 1
#define DIFFICULTY_HARD 2
#define HARD_LEVEL_BRUTAL 1
#define HEAVY_DAMAGE_NORMAL 4
#define HEAVY_DAMAGE_EASY 2
#define HEAVY_DAMAGE_HARD 8
#define HEAVY_DAMAGE_HARD_EXTRA 0x2a
#define HEAVY_DAMAGE_BRUTAL 10
#define LIGHT_DAMAGE_NORMAL 2
#define LIGHT_DAMAGE_OTHER 1
#define LIGHT_DAMAGE_HARD 4
#define LIGHT_DAMAGE_HARD_EXTRA 0x10
#define LIGHT_DAMAGE_BRUTAL 6

// Helmet bits (DAT_104c02c8) that change what a hit does: both = a hit heals one point, 0x20000 = a hit does nothing,
// 0x10000 = half damage.
#define HELMET_HIT_HEALS 0x30000
#define HELMET_HIT_HARMLESS 0x20000
#define HELMET_HIT_HALVED 0x10000
// Helmet bits that cut the damage of a blow from an enemy that is attacking.
#define HELMET_BLOW_QUARTER 0x40
#define HELMET_BLOW_THIRD_MASK 0x30
#define HELMET_BLOW_HALF 0x20
#define HELMET_BLOW_THREE_QUARTERS 0x10

#define HIT_SOUND_PERIOD 15           // the hit sound plays on every 15th frame
#define HIT_SOUND 0x2b2
#define PROTECTION_FRAMES 60          // frames the player is protected after a hit that healed
#define HEALED_FLASH 8                // DAT_104c011d: the health bar flashes after a gain
#define EVENT_SLOT_HIT 0              // FUN_10011aa0 id for a hit that did nothing

// Slots from here are enemies: the touch codes below this are never enemy slots.
#define FIRST_ENEMY_TOUCH_SLOT 0x5c
#define SLOT_KIND_BLAST_FROM_PLAYER 'P'   // kinds that are blasted away from the player when touched
#define SLOT_KIND_BLAST_POT 'z'
#define SLOT_KIND_BLAST_B 'B'
#define SLOT_KIND_SWITCH_A 0x13
#define SLOT_KIND_SWITCH_B 0x14
#define SLOT_KIND_RESPAWN_WAITING 3       // the respawn point's owner kind
#define INVALID_POSITION_X (-100000.0f)   // a slot at or beyond this x is not placed
#define BLAST_ANGLE_SCALE 1000.0f         // blastAngle is in 1/1000 radians
#define BLAST_PUSH_SCALE 0.4f
#define BLAST_PUSH_STEP 13
#define BLAST_PUSH_BASE 3
#define BLAST_PUSH_MAX 0x28
#define PUSH_AWAY_SPEED 15.0f
#define PUSH_FLAG_PLAYER 2
#define PUSH_FLAG_ENEMY 5
#define PLAYER_PUSH_STRENGTH 0xc
#define PLAYER_PUSH_FLAG 4
#define RESPAWN_PROTECTED_HEALTH 100      // DAT_10daaae8[].stats[6] value of an unarmed owner
#define ZONE_55_VALUE 14
#define COSTUME_THREE_NODES 6
#define MODE_ZONE_56 20000
#define MODE_ZONE_57 30000
#define ZONE_COUNTER_FRAMES 10
#define ZONE_58_HEIGHT_LIMIT 2921.0f
#define ZONE_58_HEADING 3.1415f
#define MODE_RESTORE 200
#define NO_CAMERA_PATH (-1)

// The six maps whose pots are not blasted away (and map 0x191).
static __forceinline int PotsBlastOnThisMap()
{
    return DAT_10c62ed0 != 0x16 && DAT_10c62ed0 != 0x17 && DAT_10c62ed0 != 0x18 && DAT_10c62ed0 != 0x15 &&
           DAT_10c62ed0 != 0x19 && DAT_10c62ed0 != 0x1a && DAT_10c62ed0 != 0x1b && DAT_10c62ed0 != 0x191;
}

// Turns slot `slot` away from the player and sets how hard it is thrown (blastAngle, blastPush).
static __forceinline void BlastSlotFromPlayer(int slot)
{
    Vec4 playerPosition;
    Vec4 slotPosition;
    playerPosition.Copy(DAT_10db6ee8[0].matrix.GetTranslation());
    slotPosition.Copy(DAT_10db6ee8[slot].matrix.GetTranslation());
    float turn = (float)atan2((double)(slotPosition.x - playerPosition.x), (double)(slotPosition.y - playerPosition.y));
    DAT_10db6ee8[slot].blastAngle = (int)(turn * BLAST_ANGLE_SCALE);
    int push = (int)((slotPosition - playerPosition).Length2D() * BLAST_PUSH_SCALE);
    push = push / BLAST_PUSH_STEP * BLAST_PUSH_STEP + BLAST_PUSH_BASE;
    if (push >= BLAST_PUSH_MAX)
        push = BLAST_PUSH_MAX;
    DAT_10db6ee8[slot].blastPush = push;
}

// What a damaging touch does once the player can be hit: the helmet turns it into a heal, nothing, or less damage.
static __forceinline void HurtPlayerThroughHelmet(int damage)
{
    if ((DAT_104c02c8 & HELMET_HIT_HEALS) == HELMET_HIT_HEALS)
    {
        FUN_10011aa0(EVENT_SLOT_HIT, 1);
        DAT_10253e98[0] = PROTECTION_FRAMES;
        int health = DAT_10daaaec + 1;
        if (health > DAT_10daaaf0)
            health = DAT_10daaaf0;
        if (DAT_10daaaec != health)
            DAT_104c011d = HEALED_FLASH;
        DAT_10daaaec = health;
        FUN_1000e750();
    }
    else if ((DAT_104c02c8 & HELMET_HIT_HARMLESS) != 0)
        FUN_10011aa0(EVENT_SLOT_HIT, 1);
    else
    {
        if ((DAT_104c02c8 & HELMET_HIT_HALVED) != 0)
            damage /= 2;
        FUN_1005dbf0(damage);
    }
}

// Damages the player by `damage`, but never by less than 1.
static __forceinline void HurtPlayerAtLeastOne(int damage)
{
    if (damage <= 1)
        damage = 1;
    FUN_1005dbf0(damage);
}

// 0x10091e10. The collision hook (DAT_11b044fc): `event` names what was touched, `code` is the touched node or slot
// and `flag` is 1 when the touch begins. Returns 0.
// Events 50200/50201 (attacks that hurt the player), 50000..50099 (respawn points) and 55..58, 55555, 70001..70005,
// 99700, 99800..99831 and 99998 (zones, pads, camera paths, the obstacle) set up what they stand for. The contact
// events 99995 (an enemy touched the player's model: it is blasted away, switches turn on) and 99999 (the enemy hit
// the player: damage, knock-back) come from Node::CollideModel. Anything else is passed to the script engine's event
// list while the script system runs.
int World_HandleTouchEvent(int event, int code, int flag)
{
    if (DAT_104c00d0 == 0)
    {
        if (event == TOUCH_HEAVY_HIT)
        {
            if (flag != 1)
                return 0;
            if (DAT_104bf890 % HIT_SOUND_PERIOD == 0)
                FUN_10065b10(0, HIT_SOUND, 0, 0);
            if (DAT_104686b0[0] <= 0 && DAT_10253e98[0] <= 0 && DAT_104bfe1c == 0)
            {
                int damage = 0;
                if (DAT_10c635f8 == DIFFICULTY_NORMAL)
                    damage = HEAVY_DAMAGE_NORMAL;
                else if (DAT_10c635f8 == DIFFICULTY_EASY)
                    damage = HEAVY_DAMAGE_EASY;
                else if (DAT_10c635f8 == DIFFICULTY_HARD)
                {
                    if (DAT_10c66cc0 == HARD_LEVEL_BRUTAL)
                        damage = HEAVY_DAMAGE_BRUTAL;
                    else
                        damage = (DAT_10c66cc0 != 0 ? HEAVY_DAMAGE_HARD_EXTRA : 0) + HEAVY_DAMAGE_HARD;
                }
                HurtPlayerThroughHelmet(damage);
            }
            return 0;
        }
        if (event == TOUCH_LIGHT_HIT)
        {
            if (flag != 1)
                return 0;
            if (DAT_104bf890 % HIT_SOUND_PERIOD == 0)
                FUN_10065b10(0, HIT_SOUND, 0, 0);
            if (DAT_104686b0[0] <= 0 && DAT_10253e98[0] <= 0 && DAT_104bfe1c == 0)
            {
                int damage = LIGHT_DAMAGE_OTHER;
                if (DAT_10c635f8 == DIFFICULTY_NORMAL)
                    damage = LIGHT_DAMAGE_NORMAL;
                else if (DAT_10c635f8 == DIFFICULTY_HARD)
                {
                    if (DAT_10c66cc0 == HARD_LEVEL_BRUTAL)
                        damage = LIGHT_DAMAGE_BRUTAL;
                    else
                        damage = (DAT_10c66cc0 != 0 ? LIGHT_DAMAGE_HARD_EXTRA : 0) + LIGHT_DAMAGE_HARD;
                }
                HurtPlayerThroughHelmet(damage);
            }
            return 0;
        }
        if (event >= TOUCH_RESPAWN_FIRST && event < TOUCH_RESPAWN_END && DAT_104c0068 == 0)
        {
            for (int i = 0; i < (unsigned char)DAT_104c01f4; i++)
            {
                if (DAT_1030c1f8[i] != event)
                    continue;
                if (flag == 1)
                {
                    // The player reached respawn point i: close whatever overlay is open and start the fade.
                    FUN_1016a8c0();
                    DAT_104bfe90 = 0;
                    if (DAT_104bfe1c != 0)
                    {
                        DAT_1030c54c = 0;
                        DAT_104bfd78 = 0;
                        DAT_104b7200.CloseWindow(0x22c);
                        FUN_100106a0();
                        FUN_1000cb30("");
                        FUN_1000cb90("");
                        DAT_104bf8d4 = 1;
                        if (DAT_104c03c8 != 0)
                        {
                            DAT_104c03dc = 0;
                            DAT_104c03c8->Release();
                            DAT_11b1ba40(DAT_104c03c8);
                            DAT_104c03c8 = 0;
                            DAT_104c03cc = 0;
                            DAT_104c03d0 = 0;
                            DAT_104c03d4 = 0;
                            DAT_104c03d8 = 0;
                            DAT_104c03e0 = 0;
                            DAT_104c03e4 = 0;
                            for (int texture = 0; texture < 0x22; texture++)
                            {
                                if (DAT_1030b870[texture] > -1)
                                {
                                    FUN_10174c70(DAT_1030b870[texture], 1);
                                    DAT_1030b870[texture] = -1;
                                }
                            }
                        }
                        FUN_100106a0();
                        memset(DAT_1030c500, 0, sizeof(DAT_1030c500));
                        DAT_104bfe1c = 0;
                    }
                    DAT_104bfd74 = 1;
                    DAT_104c00d0 = TOUCH_RESPAWN_MODE;
                    DAT_1030c274 = i;
                    DAT_1032d4b0 = (TOUCH_RESPAWN_FADE_TARGET - DAT_104bf8f0) / TOUCH_RESPAWN_FADE_FRAMES;
                    DAT_104bf8e8 = TOUCH_RESPAWN_FADE_TARGET;
                    DAT_104bf8ec = 0;
                    DAT_104bf8e4 = TOUCH_RESPAWN_FADE_FRAMES;
                }
                else
                {
                  if (DAT_1021f3c0[DAT_104c01f0] == SLOT_KIND_RESPAWN_WAITING)
                  {
                    if (DAT_1021f9c0[DAT_104c01f0] != 0)
                        DAT_10daaae8[DAT_104c01f0].stats[0] = 0;
                    else
                        DAT_10daaae8[DAT_104c01f0].stats[6] = RESPAWN_PROTECTED_HEALTH;
                }
                }
            }
            return 0;
        }
    }
    if (flag != 1)
        return 0;
    if (event == TOUCH_OBSTACLE)
    {
        DAT_104bfe3c = 1;
        DAT_104bfe44 = (Node *)code;
        return 0;
    }
    if (event == TOUCH_PAD_3)
    {
        DAT_104c01d8 = TOUCH_PAD_FRAMES;
        return 0;
    }
    if (event == TOUCH_PAD_1)
    {
        DAT_104c01c8 = TOUCH_PAD_FRAMES;
        return 0;
    }
    if (event == TOUCH_ZONE_55)
    {
        if (DAT_10c655f0 != COSTUME_THREE_NODES)
        {
            DAT_104c023d = ZONE_55_VALUE;
            return 0;
        }
    }
    else if (event == TOUCH_ZONE_56)
    {
        if (DAT_104c00d0 == 0 && DAT_104c00e0 == 0)
        {
            DAT_104c00d0 = MODE_ZONE_56;
            return 0;
        }
    }
    else
    {
        if (event == TOUCH_ZONE_57)
        {
            if (DAT_104c025d == 0 && DAT_104c00d0 == 0 && DAT_104c00e0 == 0)
                DAT_104c00d0 = MODE_ZONE_57;
            DAT_104c025d = ZONE_COUNTER_FRAMES;
            return 0;
        }
        if (event == TOUCH_ZONE_58)
        {
            if (DAT_104c0300 == 0 && DAT_104c00e0 == 0)
            {
                if (DAT_10db6ee8[DAT_104bf8b4].matrix._42 < ZONE_58_HEIGHT_LIMIT)
                {
                    DAT_10db6ee8[DAT_104bf8b4].targetHeading = ZONE_58_HEADING;
                    DAT_104c0300 = ZONE_COUNTER_FRAMES;
                    return 0;
                }
                DAT_10db6ee8[DAT_104bf8b4].targetHeading = 0;
            }
            DAT_104c0300 = ZONE_COUNTER_FRAMES;
            return 0;
        }
        if (event == TOUCH_PAD_2)
        {
            DAT_104c01cc = TOUCH_PAD_FRAMES;
            return 0;
        }
        if (event == TOUCH_PAD_4)
        {
            DAT_104c01d0 = TOUCH_PAD_FRAMES;
            return 0;
        }
        if (event == TOUCH_PAD_5)
        {
            DAT_104c01d4 = TOUCH_PAD_FRAMES;
            return 0;
        }
        if (event == TOUCH_RESTORE_SPOT)
        {
            if (DAT_104bfe78 == 0 && DAT_10daaaec > 0 && DAT_10daaaec != DAT_10daaaf0)
            {
                DAT_104c00d4 = 1;
                if (DAT_104c00d0 == 0)
                {
                    FUN_100114a0();
                    if (DAT_10daaaec != DAT_10daaaf0)
                    {
                        DAT_104c00d0 = MODE_RESTORE;
                        return 0;
                    }
                }
            }
        }
        else
        {
            if (event >= TOUCH_CAMERA_PATH_FIRST && event < TOUCH_CAMERA_PATH_END)
            {
                FUN_1016b050(event % 100);
                return 0;
            }
            if (event == TOUCH_CAMERA_PATH_CLEAR)
            {
                FUN_1016b050(NO_CAMERA_PATH);
                return 0;
            }
            if (event == CONTACT_PASS_EVENT)
            {
                int slot = code;
                if (slot >= FIRST_ENEMY_TOUCH_SLOT)
                {
                    if (DAT_1021f3c0[slot] == SLOT_KIND_BLAST_FROM_PLAYER ||
                        (DAT_1021f3c0[slot] == SLOT_KIND_BLAST_POT && PotsBlastOnThisMap() && DAT_104c01e0 == 0))
                    {
                        Vec4 playerPosition;
                        Vec4 slotPosition;
                        playerPosition.Copy(DAT_10db6ee8[0].matrix.GetTranslation());
                        slotPosition.Copy(DAT_10db6ee8[slot].matrix.GetTranslation());
                        if (slotPosition.x > INVALID_POSITION_X)
                        {
                            float turn = (float)atan2((double)(slotPosition.x - playerPosition.x),
                                                      (double)(slotPosition.y - playerPosition.y));
                            DAT_10db6ee8[slot].blastAngle = (int)(turn * BLAST_ANGLE_SCALE);
                            int push = (int)((slotPosition - playerPosition).Length2D() * BLAST_PUSH_SCALE);
                            push = push / BLAST_PUSH_STEP * BLAST_PUSH_STEP + BLAST_PUSH_BASE;
                            if (push >= BLAST_PUSH_MAX)
                                push = BLAST_PUSH_MAX;
                            DAT_10db6ee8[slot].blastPush = push;
                        }
                    }
                    if (DAT_1021f3c0[slot] == SLOT_KIND_BLAST_B)
                        BlastSlotFromPlayer(slot);
                    if ((DAT_1021f3c0[slot] == SLOT_KIND_SWITCH_A || DAT_1021f3c0[slot] == SLOT_KIND_SWITCH_B) &&
                        DAT_1020b128[slot] == 0 && DAT_102191c0[slot] == 0)
                    {
                        FUN_1005f530(slot);
                        return 0;
                    }
                }
            }
            else if (event == CONTACT_FAIL_EVENT)
            {
                int slot = code;
                if (DAT_104686b0[0] == 0 && DAT_104686b0[slot] == 0 && DAT_104bfdf0 == 0 && slot != 0)
                {
                    int defence = DAT_10daaae8[0].stats[STAT_VALUE_4];
                    if (defence < 1)
                    {
                        defence = 1;
                        DAT_10daaae8[0].stats[STAT_VALUE_4] = defence;
                    }
                    if (DAT_1021f6c0[slot] == 0)
                    {
                        // The player walked into the enemy: pushed away from it.
                        if (DAT_104bfe4c == 0 && DAT_104bfe30 == 0 && DAT_104bfdc8 == 0)
                        {
                            Vec4 playerPosition = DAT_10db6ee8[0].matrix.GetTranslation();
                            Vec4 slotPosition = DAT_10db6ee8[slot].matrix.GetTranslation();
                            if (DAT_104c00d0 == 0)
                            {
                                playerPosition.Copy(playerPosition - slotPosition);
                                if (playerPosition.x != 0.0f || playerPosition.y != 0.0f || playerPosition.z != 0.0f)
                                {
                                    playerPosition.Normalized3();
                                    playerPosition.Copy(playerPosition * PUSH_AWAY_SPEED);
                                    DAT_10db6ee8[0].SetPendingPush(playerPosition.x, playerPosition.y, 0, PUSH_FLAG_PLAYER);
                                    return 0;
                                }
                            }
                        }
                    }
                    else if (DAT_104c0171 == 0 && (DAT_104c01a4 == 0 || DAT_104c00e0 == 0))
                    {
                        // The attacking enemy hits the player: damage from its strength less the player's defence,
                        // cut by the helmet, at least 1.
                        if ((DAT_104c02c8 & HELMET_BLOW_QUARTER) != 0)
                        {
                            FUN_10011aa0(0, 1);
                            HurtPlayerAtLeastOne((DAT_10daaae8[slot].stats[STAT_EFFECT_PARAM] - defence) / 4);
                        }
                        else if ((DAT_104c02c8 & HELMET_BLOW_THIRD_MASK) == HELMET_BLOW_THIRD_MASK)
                            HurtPlayerAtLeastOne((DAT_10daaae8[slot].stats[STAT_EFFECT_PARAM] - defence) / 3);
                        else if ((DAT_104c02c8 & HELMET_BLOW_HALF) != 0)
                            HurtPlayerAtLeastOne((DAT_10daaae8[slot].stats[STAT_EFFECT_PARAM] - defence) / 2);
                        else if ((DAT_104c02c8 & HELMET_BLOW_THREE_QUARTERS) != 0)
                            HurtPlayerAtLeastOne((DAT_10daaae8[slot].stats[STAT_EFFECT_PARAM] - defence) * 3 / 4);
                        else
                            HurtPlayerAtLeastOne(DAT_10daaae8[slot].stats[STAT_EFFECT_PARAM] - defence);
                        if (DAT_104bfe4c == 0 && DAT_104bfe30 == 0 && DAT_104bfdc8 == 0)
                        {
                            Vec4 slotPosition = DAT_10db6ee8[slot].matrix.GetTranslation();
                            FUN_10011b70(PLAYER_PUSH_STRENGTH, PLAYER_PUSH_FLAG, 0, &slotPosition);
                            if (DAT_104c00e0 != 0)
                            {
                                DAT_104c00e0 = 0;
                                DAT_10db9380 = 1;
                                return 0;
                            }
                        }
                    }
                    else if (DAT_104bfe4c == 0 && DAT_104bfe30 == 0 && DAT_104bfdc8 == 0)
                    {
                        Vec4 slotPosition = DAT_10db6ee8[slot].matrix.GetTranslation();
                        Vec4 playerPosition = DAT_10db6ee8[0].matrix.GetTranslation();
                        slotPosition.Copy(slotPosition - playerPosition);
                        if (slotPosition.x != 0.0f || slotPosition.y != 0.0f || slotPosition.z != 0.0f)
                        {
                            slotPosition.Normalized3();
                            slotPosition.Copy(slotPosition * PUSH_AWAY_SPEED);
                            DAT_10db6ee8[slot].SetPendingPush(slotPosition.x, slotPosition.y, 0, PUSH_FLAG_ENEMY);
                            return 0;
                        }
                    }
                }
            }
            else if (DAT_1020235c != 0 && DAT_104bfe78 == 0 && DAT_104bfe6c == 0 && DAT_1032d69c != 0)
                DAT_10874848.RegisterEvent(event);
        }
    }
    return 0;
}
