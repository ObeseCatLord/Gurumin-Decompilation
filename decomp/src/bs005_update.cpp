// The BS_005 boss: the stone golem of the dodge game (map 0x132). Its slot (kind 0x3f) first runs the ending scene when
// the game is over (DAT_10210d30), otherwise the fight: the golem rests, picks an attack from how many of its rock
// pieces (slots 0x3d..0x4c, dodge_golem.h) are gone and how hurt it is, turns towards the player, and swings its two
// fists (the nodes Dummy01 and Dummy02) while effects follow their movement.

#include <math.h>
#include <windows.h>
#include "vec4.h"
#include "matrix4.h"
#include "node.h"
#include "anim_model.h"
#include "char_slot.h"
#include "char_state.h"
#include "effect_manager.h"
#include "texture_manager.h"
#include "bs005.h"
#include "bgm_track.h"
#include "dodge_golem.h"
#include "doppler_loops.h"
#include "game.h"
#include "game_main.h"
#include "hikari_button.h"
#include "hop_spit_enemy.h"
#include "last_position.h"
#include "route_flier.h"
#include "target_race.h"
#include "texture_load.h"
#include "title_screen.h"
#include "camera_vars.h"
#include "char_links.h"
#include "char_tables.h"
#include "char_vars.h"
#include "game_vars.h"
#include "map_vars.h"
#include "render_vars.h"
#include "script_system.h"
#include "text_window.h"
#include "world.h"

#define BS005_PI 3.1415f
#define BS005_TWO_PI 6.283f
#define BS005_QUARTER_TURN 1.5708f
#define BS005_FIRST_PIECE 0x3d                  // the fists (0x3d, 0x3e) and rocks: slots 0x3d..0x4c
#define BS005_PIECE_COUNT 16
#define BS005_FIRST_ROCK 0x3f
#define BS005_ROCK_COUNT 14
#define BS005_PIECE_TARGET_WORD 2               // CharState::words[2] of a piece: the character slot it stands for
#define BS005_FIST_A_PIECE 0x3e                 // the piece of Dummy01
#define BS005_FIST_B_PIECE 0x3d                 // the piece of Dummy02
#define BS005_SCRIPT_FLAG_DIFFICULTY 0x1c7      // script flag holding the DAT_10c635f8 (0, 1 or 2)
#define BS005_ROOM_FLAG_BASE 1000               // + 2 * room: flag word of the ending
#define BS005_PEOPLE_FIRST 0x3a
#define BS005_DESTROYED_SLOT_FLAG 0x29a
#define BS005_OFFSTAGE_X (-250000.0f)
#define BS005_FAR_X (-200000.0f)
#define BS005_ENDING_MODEL_A 88                 // the two models of the ending (bs_005en.it3 and bs_005pa.it3)
#define BS005_ENDING_MODEL_B 89
#define BS005_ENDING_START (-30)
#define BS005_HIT_CAMERA_FLAG 4
#define BS005_EFFECT_OWNER_BASE 300

// States of the golem (Bs005State::state).
#define BS005_STATE_SET_UP 0
#define BS005_STATE_WAKE_PIECES 1
#define BS005_STATE_REST 2
#define BS005_STATE_SLAM 3                      // lunges at the player (hits on frames 0x88..0x92 and 0x99..0xa4)
#define BS005_STATE_BACKHAND 4
#define BS005_STATE_SWEEP 5
#define BS005_STATE_STOMP 6
#define BS005_STATE_ROCK_THROW 7
#define BS005_STATE_ROAR_WAVES 8
#define BS005_STATE_SHATTER 9                   // sends its rock pieces at the player
#define BS005_STATE_BEAM 10
#define BS005_STATE_LIFT 11                     // lifts the player and rains rock
#define BS005_STATE_TURN 12
#define BS005_STATE_CLOSE_ATTACK_A 13
#define BS005_STATE_CLOSE_ATTACK_B 14
#define BS005_STATE_CLOSE_STOMP 15
#define BS005_STATE_PICK 100

// Values of Bs005State::frames that mark the later parts of a state.
#define BS005_FRAMES_PART_TWO 1000
#define BS005_FRAMES_PART_THREE 2000
#define BS005_FRAMES_PART_FOUR 3000

#define BS005_MOTION_IDLE 2
#define BS005_MOTION_NONE (-1)

#define BS005_VOICE_COOLDOWN_SHORT 0x1e
#define BS005_VOICE_COOLDOWN_LONG 0x2d

// The boss kinds share a voice arbitration: a line is said only when the voice counter that guards the kind is clear
// (the golem and the prince keep it in their own slot, the others in a neighbour's), then the counter is started.
static __forceinline void SayLine(int index, int sound, int cooldown)
{
    int kind = DAT_10daaae8[index].kind;
    int word;
    if (kind == 100)
        word = 10;
    else if (kind == 0x46)
        word = 0xb;
    else if (kind == 0x69)
        word = 8;
    else if (kind == 0x2d)
        word = 1;
    else if (kind == BS005_KIND)
        word = 9;
    else if (kind == 0x43)
        word = 0xf;
    else
        return;
    if ((kind == BS005_KIND || kind == 0x43) && DAT_1020b430[index].words[word] == 0)
    {
        FUN_10065b10(index, sound, 1, 1);
        DAT_1020b430[index].words[word] = cooldown;
    }
    else if (kind == 0x2d && DAT_1020b430[index + 2].words[word] == 0)
    {
        FUN_10065b10(index, sound, 1, 1);
        DAT_1020b430[index + 2].words[word] = cooldown;
    }
    else if (kind == 0x69 && DAT_1020b430[index - 1].words[word] == 0)
    {
        FUN_10065b10(index, sound, 1, 1);
        DAT_1020b430[index - 1].words[word] = cooldown;
    }
    else if (kind != 0x69 && kind != 0x2d && kind != BS005_KIND && kind != 0x43 && DAT_1020b430[index + 1].words[word] == 0)
    {
        FUN_10065b10(index, sound, 1, 1);
        DAT_1020b430[index + 1].words[word] = cooldown;
    }
}

// Starts effect `effect` on the golem with `pose` as its placement.
static void StartPoseEffect(int index, int effect, Matrix4 &pose, float scale, int frame, const Matrix4 *owner)
{
    EffectOptions options;
    Vec4 position;
    options.m_0000 = 0;
    options.m_0004 = DAT_10daaae8[index].stats[STAT_EFFECT_PARAM];
    options.m_0008 = scale;
    options.m_000e = 0;
    position.Fill(0.0f);
    FUN_1001d8b0(index, effect, position, -1, -1, owner, 0, frame, &pose, &options);
}

// The debris of one of the golem stomps: the caption, then effect 0x7a4 turned towards `target` (the player), sometimes
// jolted by up to 300 units. The flame of the fist is armed through `flame` and `scale`; the effect itself starts only
// when a roll of `rollRange` comes out below `rollBelow`.
static __forceinline void StompBurst(int index, const Vec4 &target, int rollRange, int rollBelow, int &flame, float &scale)
{
    FUN_1016b230("46283746");
    Vec4 at;
    Matrix4 pose;
    EffectOptions options;
    options.m_0000 = 0;
    options.m_0004 = DAT_10daaae8[index].stats[STAT_EFFECT_PARAM];
    options.m_0008 = 0.9f;
    float yaw = FUN_10001f80(target.x, target.y);
    pose.SetIdentity();
    pose = RotationZ(yaw);
    pose.SetTranslation(target);
    at.Fill(0.0f);
    if (FUN_1013f880() % 3 == 1)
    {
        FUN_10055ee0();
        pose.m[12] += (float)(FUN_1013f880() % 600 - 300);
        pose.m[14] = 0.0f;
        pose.m[13] += (float)(FUN_1013f880() % 600 - 300);
    }
    flame = 1;
    scale = 0.9f;
    pose.SetTranslation(target);
    pose.m[14] = 0.0f;
    if (FUN_1013f880() % rollRange < rollBelow)
        FUN_1001d8b0(index, 0x7a4, at, -1, -1, 0, 0, FUN_1013f880() % 0x1e, &pose, &options);
}

// 0x100cc2a0 (Bs005_Update). One frame of the stone golem in slot `index`. Before the fight (DAT_10210d30) it runs
// the ending scene: the camera slides along the golem while the screen fades. In the fight the states of the golem
// run as described at the BS005_STATE_ constants, the motion and fist effects follow, and the golem turns towards
// the player by at most a limited angle per frame. Returns 0 (1 in the first frame of the ending scene).
int Bs005_Update(int index)
{
    if (DAT_104bfdf0 != 0)
        return 0;
    if (DAT_104bfe1c != 0)
        return 0;
    if (DAT_104c0135 != 0)
        return 0;
    float turnScale = 1.0f;
    float effectScale = 1.0f;
    DAT_10db6ee8[index].locked = 1;
    DAT_10255a88[index] = 0;
    DAT_104c0110 = index;
    DAT_1021f6c0[index] = 0;
    DAT_10db6ee8[index].uniformScale = 0.15f;
    DAT_11b04510 = 1;
    int motion = BS005_MOTION_NONE;
    int restart = 0;
    int refreshMotion = 1;
    int rightHit = 0;
    int leftHit = 0;
    int power = 0;
    int flameA = 0;
    int flameB = 0;
    int period = DAT_10c635f8 == 1 ? 60 : (DAT_10c635f8 == 2 ? 15 : 30);
    Vec4 playerPos;
    Vec4 ownPos;
    playerPos.Copy(DAT_10db6ee8[0].matrix.GetTranslation());
    ownPos.Copy(DAT_10db6ee8[index].matrix.GetTranslation());
    (playerPos - ownPos).Length2D();
    (playerPos - ownPos).Length();
    DAT_1101dddc = 150.0f;
    DAT_1020344c = 1.5f;
    if (DAT_10210d30[index] != 0)
    {
        Vec4 look;
        Vec4 spareA; // the original constructs these two (the calls are in its prologue) and never reads them
        Vec4 spareB;
        if (DAT_1020b430[index].bs005.endingSetUp == 0)
        {
            for (int word = 0; word < 0x10; word++)
            {
                DAT_1020b430[index].words[word] = 0;
                if (word < 4)
                    DAT_10255160[index][word] = 0.0f;
                if (word < 6)
                    DAT_10868838[index][word].SetIdentity();
            }
            DAT_1020b430[index].bs005.endingSetUp = 1;
            DAT_10802bf8[index].position.Fill(0.0f);
            DAT_10802bf8[index].step.Fill(0.0f);
            if (DAT_10255f08 != 0)
            {
                Node *camera = DAT_10255f08->Find("CAboss", 0);
                if (camera != 0)
                    camera->ClearFlags(BS005_HIT_CAMERA_FLAG);
                camera = DAT_10255f08->Find("CAboss2", 0);
                if (camera != 0)
                    camera->ClearFlags(BS005_HIT_CAMERA_FLAG);
            }
            return 1;
        }
        AnimModel &endingA = DAT_10db6ee8[BS005_ENDING_MODEL_A];
        AnimModel &endingB = DAT_10db6ee8[BS005_ENDING_MODEL_B];
        int room = DAT_10c63ffc;
        DAT_104c0354 = 2;
        DAT_10daaae8[index].m_0141 = 1;
        DAT_10daaae8[index].stats[STAT_EFFECT_PARAM] = 0;
        DAT_10daaae8[index].stats[STAT_BUSY] = 1;
        int roomFlags = DAT_10874848.TestScriptFlag(room * 2 + BS005_ROOM_FLAG_BASE);
        DAT_10874848.SetScriptFlag(room * 2 + BS005_ROOM_FLAG_BASE, roomFlags | (1 << (index - BS005_PEOPLE_FIRST)));
        int t = DAT_1020b430[index].bs005.endingTimer;
        if (t < 30)
        {
            if (t % 10 == 0 || FUN_1013f880() % 100 == 0)
            {
                if (FUN_1013f880() % 2)
                {
                    Vec4 burstPosition = DAT_10db6ee8[index].matrix.GetTranslation();
                    FUN_1001d8b0(index, 0x322, burstPosition, -1, -1, 0, 0, 0, 0, 0);
                }
                else
                {
                    Vec4 burstPosition = DAT_10db6ee8[index].matrix.GetTranslation();
                    FUN_1001d8b0(index, 0x321, burstPosition, -1, -1, 0, 0, 0, 0, 0);
                }
            }
        }
        else if (t == 30)
        {
            FUN_1013fb10(3, 200, 30);
            FUN_100b9bb0(index, 0x46, 1, 0);
        }
        if (DAT_1020b430[index].bs005.endingTimer == 0xb4)
        {
            FUN_1000db30(0, 0, 0);
            FUN_1000db30(0, 100, 20);
        }
        else if (DAT_1020b430[index].bs005.endingTimer == 0xc3)
        {
            FUN_1013fb10(3, 0, 10);
            DAT_10874848.MarkKilled(DAT_10daaae8[index].routeRecord);
            DAT_10db6ee8[index].SetPosition(BS005_FAR_X, 0.0f, 0.0f);
            endingA.SetPosition(BS005_FAR_X, 0.0f, 0.0f);
            endingB.SetPosition(BS005_FAR_X, 0.0f, 0.0f);
            DAT_104c00c8 = 0;
            DAT_104c0354 = 0;
            DAT_11018734 = 1;
        }
        if (DAT_1020b430[index].bs005.endingMotionStarted == 0)
        {
            FUN_10011c60();
            DAT_10db6ee8[index].PlayMotion(0x24, 1, 5, 1.0f);
            FUN_10065b10(index, 0x2fd, 1, 0);
            DAT_1020b430[index].bs005.cameraHidden = 0x24;
            if (DAT_104bfe78 == 0)
                DAT_1020b430[index].bs005.endingMotionStarted = 1;
            endingA.heading = DAT_10db6ee8[index].targetHeading;
            endingB.targetHeading = DAT_10db6ee8[index].targetHeading;
            endingA.targetHeading = DAT_10db6ee8[index].heading;
            endingB.heading = DAT_10db6ee8[index].heading;
            DAT_1020b430[index].bs005.endingTimer = BS005_ENDING_START;
            endingA.m_0000.Copy(DAT_10db6ee8[index].matrix.GetTranslation());
            endingB.m_0000.Copy(DAT_10db6ee8[index].matrix.GetTranslation());
            DAT_10db6ee8[index].root->M_101946b0(0, 0xffffffff);
            endingA.root->M_101946b0(0, 0xffffffff);
            endingB.root->M_101946b0(0, 0xffffffff);
            DAT_10db6ee8[index].alpha = 1.0f;
            DAT_104c00c8 = 1;
            DAT_10453008[index] = -10001;
            endingA.alpha = 0.0f;
            endingB.alpha = 0.0f;
        }
        int clock = DAT_1020b430[index].bs005.endingTimer;
        if (clock > 0)
        {
            if (clock < 90)
            {
                DAT_10db6ee8[index].alpha = 1.0f - (float)clock / 90.0f;
                if (clock == 0x4b)
                {
                    for (int person = BS005_PEOPLE_FIRST; person < BS005_PEOPLE_FIRST + 0x1c; person++)
                    {
                        if (DAT_10daaae8[person].kind == 0x43)
                        {
                            Node *spot = DAT_10db6ee8[index].root->Find("@prince", 0);
                            DAT_10daaae8[person].m_0098 = -1;
                            DAT_10daaae8[person].stats[STAT_BUSY] = 1;
                            DAT_10daaae8[person].m_0141 = 1;
                            DAT_10db6ee8[person].targetHeading = DAT_10db6ee8[index].heading;
                            DAT_10db6ee8[person].heading = DAT_10db6ee8[index].heading;
                            if (spot != 0)
                                DAT_10db6ee8[person].SetPosition(spot->worldMatrix.m[12], spot->worldMatrix.m[13],
                                                                 spot->worldMatrix.m[14]);
                            else
                                DAT_10db6ee8[person].SetPosition(DAT_10db9240, DAT_10db9244, DAT_10db9248 + 550.0f);
                            break;
                        }
                    }
                    if (DAT_10c64f8c == 0)
                    {
                        DAT_104c012c = 0;
                        Bgm_Play(0, 0);
                    }
                }
            }
            else
            {
                DAT_10db6ee8[index].m_0294 = 1;
                DAT_10db6ee8[index].motionFrame = endingA.motionFrame;
                DAT_10db6ee8[index].alpha = 0.0f;
            }
        }
        clock = DAT_1020b430[index].bs005.endingTimer;
        if (clock > 0)
        {
            if (clock < 0x3c)
                {
                endingA.scale.x = 1.0f;
                endingA.scale.y = 0.0f;
                endingA.scale.z = 0.0f;
                endingA.scale.w = endingA.scale.w + (float)(0x3c - clock) / 1830.0f;
            }
            else if (clock < 90)
                {
                endingA.scale.x = 1.0f;
                endingA.scale.y = 0.0f;
                endingA.scale.z = 0.0f;
                endingA.scale.w = 1.0f;
            }
            else if (clock < 0xa8)
            {
                if (clock == 90)
                    FUN_10065b10(index, 0x2fe, 1, 0);
                float fade = (float)(0xa8 - clock);
                float rise = (float)(clock - 90);
                endingA.scale.Set(1.0f, endingA.scale.y + fade * fade * 0.004213826f,
                                  endingA.scale.z - rise * rise * 0.009481108f, endingA.scale.w - rise / 3081.0f);
                if (endingA.scale.w < 0.0f)
                    DAT_10db6ee8[124].scale.w = 0.0f;
            }
            else
                endingA.scale.Fill(0.0f);
        }
        clock = DAT_1020b430[index].bs005.endingTimer;
        if (clock > 0x29)
        {
            if (clock < 0x72)
            {
                float step = (float)(clock - 0x2a);
                endingB.scale.z = 0.0f;
                endingB.scale.x = (float)(0x72 - clock) * 0.000152207f + endingB.scale.x;
                endingB.scale.y = step / 8.0f;
                endingB.scale.w = step / 144.0f + 0.5f;
                if (endingB.scale.x < 0.0f)
                    endingB.scale.x = 0.0f;
            }
            else if (clock < 0xd2)
            {
                if (clock == 0x72)
                    endingB.scale.x = 0.3f;
                float since = (float)(clock - 0x72);
                float left = (float)(0xd2 - clock);
                endingB.scale.x = endingB.scale.x - since * 8.591065e-05f;
                endingB.scale.y = left * 0.08591065f + endingB.scale.y;
                endingB.scale.z = since * 0.128866f + endingB.scale.z;
                endingB.scale.w = (left * left) / 9216.0f;
                if (endingB.scale.x < 0.0f)
                    endingB.scale.x = 0.0f;
                endingB.heading = endingB.heading - (float)(clock - 0x60) * 5e-05f;
                endingB.targetHeading = endingB.heading;
            }
            else
                endingB.scale.Fill(0.0f);
        }
        endingA.m_0294 = 1;
        endingB.m_0294 = 1;
        endingA.motionFrame = DAT_10db6ee8[index].motionFrame;
        DAT_1020b430[index].bs005.endingTimer++;
        endingB.motionFrame = DAT_10db6ee8[index].motionFrame;
        endingA.SetPosition(DAT_10db9240, DAT_10db9244, DAT_10db9248);
        endingB.SetPosition(DAT_10db9240, DAT_10db9244, DAT_10db9248);
        endingA.alpha = endingA.scale.w;
        endingB.alpha = endingB.scale.w;
        look.Fill(0.0f);
        look.y += 1425.0f;
        look.z -= 50.0f;
        float swing = -(FUN_10001f80(DAT_10868818.x - DAT_10da9150.x, DAT_10868818.y - DAT_10da9150.y) + BS005_PI);
        float elapsed = (float)(DAT_1020b430[index].bs005.endingTimer + 30);
        look.RotateZ(swing - elapsed * elapsed * 3e-05f - 0.04363f);
        DAT_10edbd48.Copy(DAT_10db6ee8[index].matrix.GetTranslation());
        DAT_10edbd48.z += 600.0f;
        DAT_10866d98.Copy(DAT_10edbd48 + look * 1.6f);
        if (DAT_1020b430[index].bs005.endingTimer < 0xa1)
        {
            float k = (float)(0xa0 - DAT_1020b430[index].bs005.endingTimer);
            k = (k + 1.0f) * k * 0.5f;
            k = k * k;
            float blend = 1.0f - k / 3.292411e+08f;
            DAT_10866d98.Copy(DAT_10da9150 + (DAT_10866d98 - DAT_10da9150) * blend);
            DAT_10edbd48.Copy(DAT_10868818 + (DAT_10edbd48 - DAT_10868818) * blend);
        }
        Vec4 contact;
        if (DAT_10866d98.Length2D() > 2325.0f && DAT_10255f08 != 0 &&
            DAT_10255f08->CastSegment("CA", 4, &DAT_10866d98, &DAT_10edbd48, &contact, 0) != 0)
        {
            float gap = (contact - DAT_10edbd48).Length();
            gap = gap <= 60.0f ? gap * 0.75f : gap - 50.0f;
            look.Copy(DAT_10866d98 - DAT_10edbd48);
            look.Normalized3();
            look.Copy(look * gap);
            DAT_10866d98.Copy(DAT_10edbd48 + look);
            look.Copy(DAT_10da9150 - DAT_10868818);
            look.RotateZ(-0.1309f);
            DAT_10da9150.Copy(DAT_10868818 + look);
        }
        float distance = (DAT_10edbd48 - DAT_10866d98).Length();
        float &closest = DAT_10255160[index][0];
        if (distance <= closest)
            closest = distance;
        else
        {
            closest = (distance - closest) * 0.3f + closest;
            look.Copy(DAT_10866d98 - DAT_10edbd48);
            look.Normalized3();
            DAT_10866d98.Copy(DAT_10edbd48 + look * closest);
        }
        DAT_11af3e28.Copy(DAT_10866d98);
        DAT_118e6c78.Copy(DAT_10edbd48);
        return 1;
    }
    DAT_1021f9c0[index] = 0;
    if (DAT_10daaae8[index].held == 0)
        DAT_1020b430[index].bs005.calmFrames++;
    unsigned char level = DAT_102550e0[index];
    if (level == 0)
    {
        if (DAT_10db6ee8[index].m_0294 != 0)
            DAT_10db6ee8[index].m_0294 = 0;
    }
    else
    {
        refreshMotion = 0;
        if ((DAT_10c635f8 == 2 && DAT_10c66cc0 == 2 && level > 2) || level > 0x14)
        {
            if (DAT_1020b430[index].bs005.motionFrame < 0)
                DAT_10db6ee8[index].PlayMotion(DAT_1020b430[index].bs005.motionLayer, 1, 3, 1.0f);
            else
            {
                DAT_10db6ee8[index].PlayMotion(DAT_1020b430[index].bs005.motionLayer, 1, 0, 1.0f);
                DAT_10db6ee8[index].motion->m_0004 = (float)DAT_1020b430[index].bs005.motionFrame;
                DAT_10db6ee8[index].motion->frame = DAT_1020b430[index].bs005.motionFrame;
                DAT_10db6ee8[index].motionFrame = DAT_1020b430[index].bs005.motionFrame;
                DAT_10db6ee8[index].motion->Advance();
            }
            DAT_10db6ee8[index].m_0294 = 1;
            if (DAT_10c635f8 == 0)
                DAT_102550e0[index] = 4;
            else
                DAT_102550e0[index] = DAT_10c635f8 == 1 ? 7 : 1;
            if (DAT_1020b430[index].bs005.attacking != 0)
                DAT_102550e0[index] = 1;
        }
        if (DAT_102550e0[index] == 1)
        {
            DAT_102550e0[index] = 0;
            DAT_10db6ee8[index].m_0294 = 0;
        }
    }
    if (DAT_10db6ee8[index].m_0294 == 0)
    {
        switch (DAT_10db6ee8[index].motionFrame)
        {
        case 0x6d: case 0x77:
            FUN_10065b10(index, 0x21a, 1, 0);
            break;
        case 0x12d:
        {
            Vec4 heard = DAT_1021bdf8[index][0]->worldMatrix.GetTranslation();
            FUN_1003ad20(0x20d, &heard, 1.0f);
            break;
        }
        case 0x142:
        {
            Vec4 heard = DAT_1021bdf8[index][0]->worldMatrix.GetTranslation();
            FUN_1003ad20(0x21b, &heard, 1.0f);
            break;
        }
        case 0x18b:
        {
            Vec4 heard = DAT_1021bdf8[index][1]->worldMatrix.GetTranslation();
            FUN_1003ad20(0x20d, &heard, 1.0f);
            break;
        }
        case 0x19c:
        {
            Vec4 heard = DAT_1021bdf8[index][1]->worldMatrix.GetTranslation();
            FUN_1003ad20(0x21b, &heard, 1.0f);
            break;
        }
        case 0x20c: case 0x23b: case 0x267:
        {
            Vec4 heard = DAT_1021bdf8[index][0]->worldMatrix.GetTranslation();
            FUN_1003ad20(0x212, &heard, 1.0f);
            break;
        }
        case 0x1f5: case 0x224: case 0x251:
        {
            Vec4 heard = DAT_1021bdf8[index][1]->worldMatrix.GetTranslation();
            FUN_1003ad20(0x212, &heard, 1.0f);
            break;
        }
        case 0x2b4:
            FUN_10065b10(index, 0x217, 1, 0);
            break;
        case 0x3b4:
        {
            Vec4 heard = (DAT_1021bdf8[index][0]->worldMatrix.GetTranslation() +
                          DAT_1021bdf8[index][1]->worldMatrix.GetTranslation()) * 0.5f;
            FUN_1003ad20(0x214, &heard, 1.0f);
            break;
        }
        case 0x2c2:
            FUN_10065b10(index, 0x21c, 1, 0);
            break;
        case 0x3bd:
        {
            Vec4 heard = (DAT_1021bdf8[index][0]->worldMatrix.GetTranslation() +
                          DAT_1021bdf8[index][1]->worldMatrix.GetTranslation()) * 0.5f;
            FUN_1003ad20(0x213, &heard, 1.0f);
            break;
        }
        case 0x458:
            FUN_10065b10(index, 0x215, 1, 0);
            break;
        case 0x422:
            FUN_10065b10(index, 0x216, 1, 0);
            break;
        case 0x88: case 0x4ad:
        {
            Vec4 heard = DAT_1021bdf8[index][0]->worldMatrix.GetTranslation();
            FUN_1003ad20(0x20e, &heard, 1.0f);
            break;
        }
        case 0x99: case 0x4bd:
        {
            Vec4 heard = DAT_1021bdf8[index][1]->worldMatrix.GetTranslation();
            FUN_1003ad20(0x20e, &heard, 1.0f);
            break;
        }
        case 0xb7: case 0x4e0:
        {
            Vec4 heard = DAT_1021bdf8[index][0]->worldMatrix.GetTranslation();
            FUN_1003ad20(0x20f, &heard, 1.0f);
            break;
        }
        case 0xed: case 0x51a:
        {
            Vec4 heard = DAT_1021bdf8[index][1]->worldMatrix.GetTranslation();
            FUN_1003ad20(0x20f, &heard, 1.0f);
            break;
        }
        case 0x216: case 0x243: case 0x270: case 0x584: case 0x5ac: case 0x5d4:
        {
            Vec4 heard = DAT_1021bdf8[index][0]->worldMatrix.GetTranslation();
            FUN_1003ad20(0x210, &heard, 1.0f);
            break;
        }
        case 0x200: case 0x22d: case 0x25a: case 0x570: case 0x598: case 0x5c0:
        {
            Vec4 heard = DAT_1021bdf8[index][1]->worldMatrix.GetTranslation();
            FUN_1003ad20(0x210, &heard, 1.0f);
            break;
        }
        case 0x57d: case 0x5a4: case 0x5cc:
        {
            Vec4 heard = DAT_1021bdf8[index][0]->worldMatrix.GetTranslation();
            FUN_1003ad20(0x211, &heard, 1.0f);
            break;
        }
        case 0x56a: case 0x590: case 0x5b7:
        {
            Vec4 heard = DAT_1021bdf8[index][1]->worldMatrix.GetTranslation();
            FUN_1003ad20(0x211, &heard, 1.0f);
            break;
        }
        }
    }
    if (DAT_102550e0[index] != 0)
        goto finish;
    if (DAT_1020b430[index].bs005.state == BS005_STATE_SET_UP)
    {
        DAT_1020b430[index].bs005.state = BS005_STATE_WAKE_PIECES;
        DAT_10db6ee8[index].PlayMotion(BS005_MOTION_IDLE, 1, 0, 1.0f);
        DAT_1021bdf8[index][0] = DAT_10db6ee8[index].root->Find("Dummy01", 0);
        DAT_1021bdf8[index][1] = DAT_10db6ee8[index].root->Find("Dummy02", 0);
        DAT_1021bdf8[index][2] = DAT_10db6ee8[index].root->Find("Bip01 Pelvis", 0);
        DAT_10db6ee8[BS005_ENDING_MODEL_A].LoadFile(FUN_1013f8a0("bs_005en.it3", 0));
        DAT_10db6ee8[BS005_ENDING_MODEL_B].LoadFile(FUN_1013f8a0("bs_005pa.it3", 0));
        DAT_10db6ee8[BS005_ENDING_MODEL_A].LoadModel(FUN_1013f8a0("bs_005m.it3", 0));
        DAT_10db6ee8[BS005_ENDING_MODEL_B].LoadModel(FUN_1013f8a0("bs_005m.it3", 0));
        DAT_10db6ee8[BS005_ENDING_MODEL_A].mode = 0;
        DAT_10db6ee8[BS005_ENDING_MODEL_B].mode = 0;
        DAT_10db6ee8[BS005_ENDING_MODEL_A].scale.Fill(0.0f);
        DAT_10db6ee8[BS005_ENDING_MODEL_B].scale.Fill(0.0f);
        DAT_10db6ee8[BS005_ENDING_MODEL_A].SetPosition(BS005_FAR_X, 0.0f, 0.0f);
        DAT_10db6ee8[BS005_ENDING_MODEL_B].SetPosition(BS005_FAR_X, 0.0f, 0.0f);
        DAT_10836c70.ResetFrameTimer();
        goto finish;
    }
    if (DAT_1020b430[index].bs005.state == BS005_STATE_WAKE_PIECES)
    {
        for (int piece = 0; piece < BS005_PIECE_COUNT; piece++)
            DodgeGame_UpdateGolemPiece(BS005_FIRST_PIECE + piece);
        DAT_1020b430[index].bs005.state = BS005_STATE_REST;
        DAT_1020b430[index].bs005.frames = 0;
        if (DAT_10255f08 != 0)
        {
            Node *camera = DAT_10255f08->Find("CAboss", 0);
            if (camera != 0)
            {
                camera->ClearFlags(BS005_HIT_CAMERA_FLAG);
                DAT_1020b430[index].bs005.cameraHidden = 0;
            }
            camera = DAT_10255f08->Find("CAboss2", 0);
            if (camera != 0)
                camera->SetFlags(BS005_HIT_CAMERA_FLAG);
        }
        DAT_1020b430[index].bs005.lastHealth = DAT_10daaae8[index].stats[STAT_HEALTH];
        DAT_1020b430[index].bs005.healthMark = DAT_10daaae8[index].stats[STAT_HEALTH];
        if (DAT_10c635f8 == 1)
            DAT_10daaae8[index].stats[4] -= 8;
        goto finish;
    }
    if (DAT_1020b430[index].bs005.state == BS005_STATE_REST)
    {
        DAT_1020b430[index].bs005.frames++;
        motion = BS005_MOTION_IDLE;
        if ((DAT_10c635f8 == 0 && DAT_1020b430[index].bs005.frames > 0x5a && FUN_1013f880() % 100 < 10) ||
            (DAT_10c635f8 == 1 && DAT_1020b430[index].bs005.frames > 0x96 && FUN_1013f880() % 100 < 10) ||
            (DAT_10c635f8 == 2 && DAT_1020b430[index].bs005.frames > 0x2d && FUN_1013f880() % 100 < 10) ||
            DAT_10daaae8[index].stats[STAT_HEALTH] != DAT_1020b430[index].bs005.lastHealth)
        {
            DAT_1020b430[index].bs005.state = BS005_STATE_PICK;
            motion = BS005_MOTION_NONE;
        }
        goto finish;
    }
    if (DAT_1020b430[index].bs005.state == BS005_STATE_SLAM)
    {
        DAT_1020b430[index].bs005.frames++;
        motion = 9;
        if (DAT_1020b430[index].bs005.frames == 1 && DAT_1020b430[index].bs005.motionLayer == 2)
        {
            restart = 1;
            if (DAT_10c66cc0 != 0)
                SayLine(index, 0x45, BS005_VOICE_COOLDOWN_SHORT);
        }
        if (DAT_1020b430[index].bs005.frames > 0x1e && DAT_1020b430[index].bs005.motionLayer == 2)
        {
            DAT_1020b430[index].bs005.state = BS005_STATE_PICK;
            motion = BS005_MOTION_NONE;
        }
        if (DAT_10db6ee8[index].motionFrame > 0x87 && DAT_10db6ee8[index].motionFrame < 0x93)
        {
            rightHit = 1;
            power = DAT_10daaae8[index].stats[STAT_EFFECT_PARAM] - 3;
        }
        else if (DAT_10db6ee8[index].motionFrame > 0x98 && DAT_10db6ee8[index].motionFrame < 0xa5)
        {
            leftHit = 1;
            power = DAT_10daaae8[index].stats[STAT_EFFECT_PARAM] - 3;
        }
        goto finish;
    }
    if (DAT_1020b430[index].bs005.state == BS005_STATE_BACKHAND)
    {
        DAT_1020b430[index].bs005.frames++;
        if (DAT_1020b430[index].bs005.frames == 1)
        {
            DAT_1020b430[index].bs005.variant = FUN_1013f880() % 2;
            restart = 1;
            if (DAT_10c66cc0 != 0)
                SayLine(index, 0x43, BS005_VOICE_COOLDOWN_SHORT);
        }
        if (DAT_1020b430[index].bs005.variant)
        {
            motion = 0xb;
            if (DAT_10db6ee8[index].motionFrame > 0xb6 && DAT_10db6ee8[index].motionFrame < 0xce)
            {
                rightHit = 1;
                power = DAT_10daaae8[index].stats[STAT_EFFECT_PARAM] - 2;
            }
        }
        else
        {
            motion = 0xc;
            if (DAT_10db6ee8[index].motionFrame > 0xec && DAT_10db6ee8[index].motionFrame < 0x109)
            {
                leftHit = 1;
                power = DAT_10daaae8[index].stats[STAT_EFFECT_PARAM] - 2;
            }
        }
        if (DAT_1020b430[index].bs005.frames > 0x1e && DAT_1020b430[index].bs005.motionLayer == 2)
        {
            DAT_1020b430[index].bs005.state = BS005_STATE_PICK;
            motion = BS005_MOTION_NONE;
        }
        goto finish;
    }
    if (DAT_1020b430[index].bs005.state == BS005_STATE_SWEEP)
    {
        DAT_1020b430[index].bs005.frames++;
        if (DAT_1020b430[index].bs005.frames == 1)
        {
            DAT_1020b430[index].bs005.variant = FUN_1013f880() % 2;
            restart = 1;
            FUN_100b9bb0(index, 0x42, 0, 0);
        }
        if (DAT_1020b430[index].bs005.variant)
        {
            motion = 0xd;
            if ((DAT_10db6ee8[index].motionFrame > 0x12c && DAT_10db6ee8[index].motionFrame < 0x140) || (DAT_10db6ee8[index].motionFrame > 0x141 && DAT_10db6ee8[index].motionFrame < 0x15e))
            {
                rightHit = 1;
                power = DAT_10daaae8[index].stats[STAT_EFFECT_PARAM];
            }
        }
        else
        {
            motion = 0xe;
            if ((DAT_10db6ee8[index].motionFrame > 0x18a && DAT_10db6ee8[index].motionFrame < 0x199) || (DAT_10db6ee8[index].motionFrame > 0x19b && DAT_10db6ee8[index].motionFrame < 0x1b3))
            {
                leftHit = 1;
                power = DAT_10daaae8[index].stats[STAT_EFFECT_PARAM];
            }
        }
        if (DAT_1020b430[index].bs005.frames > 0x1e && DAT_1020b430[index].bs005.motionLayer == 2)
        {
            DAT_1020b430[index].bs005.state = BS005_STATE_PICK;
            motion = BS005_MOTION_NONE;
        }
        goto finish;
    }
    if (DAT_1020b430[index].bs005.state == BS005_STATE_STOMP)
    {
        DAT_1020b430[index].bs005.frames++;
        motion = 0xf;
        if (DAT_1020b430[index].bs005.frames == 1 && DAT_1020b430[index].bs005.motionLayer == 2)
        {
            restart = 1;
            if (DAT_10c66cc0 != 0)
                SayLine(index, 0x41, BS005_VOICE_COOLDOWN_LONG);
        }
        if (DAT_1020b430[index].bs005.frames == 0x1e)
            FUN_100b9bb0(index, 0x43, 0, 0);
        if (DAT_10db6ee8[index].motionFrame == 0x200 || DAT_10db6ee8[index].motionFrame == 0x22d || DAT_10db6ee8[index].motionFrame == 0x25a)
            StompBurst(index, playerPos, 5, 3, flameB, effectScale);
        else if (DAT_10db6ee8[index].motionFrame == 0x216 || DAT_10db6ee8[index].motionFrame == 0x243 || DAT_10db6ee8[index].motionFrame == 0x270)
            StompBurst(index, playerPos, 3, 2, flameA, effectScale);
        if ((DAT_10db6ee8[index].motionFrame > 0x20b && DAT_10db6ee8[index].motionFrame < 0x219) || (DAT_10db6ee8[index].motionFrame > 0x23a && DAT_10db6ee8[index].motionFrame < 0x247) ||
            (DAT_10db6ee8[index].motionFrame > 0x266 && DAT_10db6ee8[index].motionFrame < 0x273))
        {
            rightHit = 1;
            power = DAT_10daaae8[index].stats[STAT_EFFECT_PARAM];
        }
        if ((DAT_10db6ee8[index].motionFrame > 0x1f4 && DAT_10db6ee8[index].motionFrame < 0x203) || (DAT_10db6ee8[index].motionFrame > 0x223 && DAT_10db6ee8[index].motionFrame < 0x230) ||
            (DAT_10db6ee8[index].motionFrame > 0x250 && DAT_10db6ee8[index].motionFrame < 0x25c))
        {
            leftHit = 1;
            power = DAT_10daaae8[index].stats[STAT_EFFECT_PARAM];
        }
        if (DAT_1020b430[index].bs005.frames > 0x1e && DAT_1020b430[index].bs005.motionLayer == 2)
        {
            DAT_1020b430[index].bs005.state = BS005_STATE_PICK;
            motion = BS005_MOTION_NONE;
        }
        goto finish;
    }
    if (DAT_1020b430[index].bs005.state == BS005_STATE_ROCK_THROW)
    {
        DAT_1020b430[index].bs005.attacking = 1;
        DAT_1020b430[index].bs005.frames++;
        motion = 0x10;
        if (DAT_1020b430[index].bs005.frames == 1)
        {
            restart = 1;
            DAT_1020b430[index].bs005.variant = FUN_1013f880() % BS005_ROCK_COUNT;
            FUN_100b9bb0(index, 0x44, 0, 0);
        }
        if (DAT_10db6ee8[index].motionFrame > 0x2b3 && DAT_10db6ee8[index].motionFrame < 0x2ff)
        {
            rightHit = 1;
            leftHit = 1;
            power = DAT_10daaae8[index].stats[STAT_EFFECT_PARAM] + 2;
        }
        if (DAT_10db6ee8[index].motionFrame > 0x2c0 && DAT_10db6ee8[index].motionFrame < 0x2d0 && DAT_10db6ee8[index].motionFrame > 0x2c1)
        {
            int rock = ((DAT_1020b430[index].bs005.variant - 0x2c2 + DAT_10db6ee8[index].motionFrame) * 3) % BS005_ROCK_COUNT + BS005_FIRST_ROCK;
            int target = DAT_1020b430[rock].words[BS005_PIECE_TARGET_WORD];
            if (DAT_1021f3c0[target] > 0)
            {
                DAT_10db6ee8[target].m_0288 = 6;
                DAT_10db6ee8[target].m_028c = 0;
                DAT_1021f3c0[target] = SLOT_KIND_DESTROYED;
                DAT_10874848.SetScriptFlag(DAT_10db6ee8[target].scriptFlag, BS005_DESTROYED_SLOT_FLAG);
                DAT_10db6ee8[target].SetPosition(BS005_OFFSTAGE_X, 0.0f, 0.0f);
                DAT_1020b430[rock].state = 4;
                DAT_1020b430[rock].words[1] = 0;
            }
        }
        if (DAT_1020b430[index].bs005.frames > 0x1e && DAT_1020b430[index].bs005.motionLayer == 2)
        {
            if (DAT_10255f08 != 0)
            {
                Node *camera = DAT_10255f08->Find("CAboss", 0);
                if (camera != 0)
                {
                    camera->ClearFlags(BS005_HIT_CAMERA_FLAG);
                    DAT_1020b430[index].bs005.cameraHidden = 0;
                }
            }
            DAT_1020b430[index].bs005.state = BS005_STATE_PICK;
            motion = BS005_MOTION_NONE;
        }
        goto finish;
    }
    if (DAT_1020b430[index].bs005.state == BS005_STATE_ROAR_WAVES)
    {
        DAT_1020b430[index].bs005.frames++;
        DAT_1020b430[index].bs005.attacking = 1;
        if ((DAT_10c635f8 == 0 && DAT_1020b430[index].bs005.frames < 0x78) || (DAT_10c635f8 == 1 && DAT_1020b430[index].bs005.frames < 0xb4) ||
            (DAT_10c635f8 == 2 && DAT_1020b430[index].bs005.frames < 0x3c))
        {
            motion = 0x11;
            if (DAT_1020b430[index].bs005.frames == 1 && DAT_1020b430[index].bs005.motionLayer == 2)
            {
                restart = 1;
                if (DAT_10c66cc0 != 0)
                    SayLine(index, 0x40, BS005_VOICE_COOLDOWN_LONG);
            }
        }
        else if (DAT_1020b430[index].bs005.frames < BS005_FRAMES_PART_TWO)
        {
            motion = 0x19;
            restart = 1;
            DAT_1020b430[index].bs005.frames = BS005_FRAMES_PART_TWO;
        }
        else if ((DAT_10874848.TestScriptFlag(BS005_SCRIPT_FLAG_DIFFICULTY) == 0 && DAT_1020b430[index].bs005.frames < 0x44c) ||
                 (DAT_10874848.TestScriptFlag(BS005_SCRIPT_FLAG_DIFFICULTY) == 1 && DAT_1020b430[index].bs005.frames < 0x415) ||
                 (DAT_10874848.TestScriptFlag(BS005_SCRIPT_FLAG_DIFFICULTY) == 2 && DAT_1020b430[index].bs005.frames < 0x47e))
        {
            if (DAT_1020b430[index].bs005.motionLayer == 0x19)
                motion = 0x19;
            DAT_10db6ee8[index].targetHeading = FUN_10001f80(playerPos.x - ownPos.x, playerPos.y - ownPos.y) + BS005_PI;
            turnScale = DAT_10874848.TestScriptFlag(BS005_SCRIPT_FLAG_DIFFICULTY) == 2 ? 0.4f : 0.5f;
            if (DAT_1020b430[index].bs005.frames % 0x1e == 0)
            {
                Matrix4 pose;
                EffectOptions options;
                Vec4 spot;
                spot.Copy(DAT_1021bdf8[index][2]->worldMatrix.GetTranslation());
                pose = RotationX(-BS005_QUARTER_TURN) * RotationZ(DAT_10db6ee8[index].heading);
                pose.SetTranslation(spot);
                spot.Fill(0.0f);
                options.m_0000 = 0;
                options.m_0004 = DAT_10daaae8[index].stats[STAT_EFFECT_PARAM];
                options.m_0008 = 1.3f;
                options.m_000e = 0;
                FUN_1001d8b0(index, 0x7ba, spot, -1, -1, 0, 0, 0, &pose, &options);
                FUN_10065b10(index, 0x21d, 1, 0);
            }
        }
        else
        {
            motion = 0x1c;
            if (DAT_1020b430[index].bs005.frames < BS005_FRAMES_PART_THREE)
            {
                restart = 1;
                DAT_1020b430[index].bs005.frames = BS005_FRAMES_PART_THREE;
            }
        }
        if (DAT_1020b430[index].bs005.frames > 0x1e && DAT_1020b430[index].bs005.motionLayer == 2)
        {
            DAT_1020b430[index].bs005.state = BS005_STATE_PICK;
            motion = BS005_MOTION_NONE;
        }
        goto finish;
    }
    if (DAT_1020b430[index].bs005.state == BS005_STATE_SHATTER)
    {
        DAT_1020b430[index].bs005.attacking = 1;
        if (DAT_1020b430[index].bs005.cameraHidden == 0)
        {
            Vec4 look;
            Vec4 camPos;
            Vec4 hit;
            look.Copy(playerPos - ownPos);
            look.Normalized3();
            look.Copy(look * 1000.0f);
            look.z = 300.0f;
            camPos.Copy(DAT_118e6cb8);
            if (DAT_10255f08 != 0)
            {
                Node *camera = DAT_10255f08->Find("CAboss", 0);
                if (camera != 0 && camera->Collide(0, -1, &look, &camPos, &hit) == 0)
                {
                    camera->SetFlags(BS005_HIT_CAMERA_FLAG);
                    DAT_1020b430[index].bs005.cameraHidden = 1;
                }
            }
        }
        DAT_1020b430[index].bs005.frames++;
        if (DAT_1020b430[index].bs005.frames == 1)
        {
            DAT_1020b430[index].bs005.savedStat4 = DAT_10daaae8[index].stats[4];
            motion = 0x12;
            restart = 1;
            DAT_10daaae8[index].stats[4] = (DAT_10874848.TestScriptFlag(BS005_SCRIPT_FLAG_DIFFICULTY) != 1 ? 7 : 0) + 3;
            FUN_10065b10(index, 0x18b, 1, 0);
            FUN_100b9bb0(index, 0x43, 0, 0);
        }
        else if (DAT_1020b430[index].bs005.frames < 100)
        {
            motion = 0x12;
            if (DAT_1020b430[index].bs005.motionLayer == 0x13)
            {
                motion = 0x13;
                DAT_1020b430[index].bs005.frames = 100;
            }
        }
        else
        {
            motion = 0x13;
            if (DAT_1020b430[index].bs005.frames < BS005_FRAMES_PART_TWO)
            {
                if (DAT_10db6ee8[index].motionFrame == 0x387)
                    DAT_1020b430[index].bs005.variant++;
                if ((DAT_1020b430[index].bs005.variant > 0 && DAT_10874848.TestScriptFlag(BS005_SCRIPT_FLAG_DIFFICULTY) == 2) ||
                    (DAT_1020b430[index].bs005.variant > 1 && DAT_10874848.TestScriptFlag(BS005_SCRIPT_FLAG_DIFFICULTY) == 1) ||
                    (DAT_1020b430[index].bs005.variant > 2 && DAT_10874848.TestScriptFlag(BS005_SCRIPT_FLAG_DIFFICULTY) == 0))
                {
                    DAT_1020b430[index].bs005.frames = BS005_FRAMES_PART_TWO;
                    DAT_1020b430[index].bs005.variant = 0;
                }
                if (DAT_1020b430[index].bs005.frames < 0x75)
                {
                    int piece = (DAT_1020b430[index].bs005.frames * 3 - 0x12f) % 0x10 + BS005_FIRST_PIECE;
                    if (DAT_1021f3c0[DAT_1020b430[piece].words[BS005_PIECE_TARGET_WORD]] < 0)
                    {
                        DAT_1020b430[piece].state = 2;
                        DAT_1020b430[piece].words[1] = 0;
                    }
                }
            }
            else
            {
                if (DAT_10db6ee8[index].motionFrame == 0x387)
                {
                    DAT_1020b430[index].bs005.variant++;
                    if (DAT_1020b430[index].bs005.variant > 2)
                    {
                        DAT_10daaae8[index].stats[4] = DAT_1020b430[index].bs005.savedStat4;
                        DAT_1020b430[index].bs005.state = BS005_STATE_PICK;
                        if (DAT_1020b430[index].bs005.cameraHidden == 0 && DAT_10255f08 != 0)
                        {
                            Node *camera = DAT_10255f08->Find("CAboss", 0);
                            if (camera != 0)
                            {
                                camera->SetFlags(BS005_HIT_CAMERA_FLAG);
                                DAT_1020b430[index].bs005.cameraHidden = 1;
                            }
                        }
                    }
                    Vec4 toward;
                    Vec4 camPos;
                    Vec4 hit;
                    toward.Copy(playerPos - ownPos);
                    toward.Normalized3();
                    toward.Copy(toward * 1000.0f);
                    toward.z = 300.0f;
                    camPos.Copy(DAT_118e6cb8);
                    if (DAT_10255f08 != 0 && DAT_10255f08->Find("CAboss", 0)->Collide(0, 0xffffff, &toward, &camPos, &hit) != 0)
                    {
                        hit.Copy(playerPos);
                        hit.y -= 900.0f;
                        hit.z = 0.0f;
                        hit.Normalized3();
                        hit.Copy(hit * 400.0f);
                        DAT_10db9240 = hit.x;
                        DAT_10db9244 = hit.y + 900.0f;
                    }
                }
                if (DAT_1020b430[index].bs005.frames < 0x40a)
                {
                    int piece = (DAT_1020b430[index].bs005.frames * 3 - 0xbbb) % 0x10 + BS005_FIRST_PIECE;
                    if (DAT_1021f3c0[DAT_1020b430[piece].words[BS005_PIECE_TARGET_WORD]] < 0)
                    {
                        DAT_1020b430[piece].state = 3;
                        DAT_1020b430[piece].words[1] = 0;
                    }
                }
            }
        }
        if (DAT_1020b430[index].bs005.frames > 0x64 && DAT_1020b430[index].bs005.frames < 0x406 &&
            DAT_1020b430[index].bs005.frames % period == 0 && FUN_1013f880() % 3 == 0)
        {
            Vec4 at;
            Matrix4 pose;
            EffectOptions options;
            options.m_0000 = 0;
            options.m_0004 = DAT_10daaae8[index].stats[STAT_EFFECT_PARAM];
            options.m_0008 = 0.9f;
            float yaw = FUN_10001f80(playerPos.x, playerPos.y);
            pose.SetIdentity();
            pose = RotationZ(yaw);
            pose.SetTranslation(playerPos);
            at.Fill(0.0f);
            pose.m[14] = 0.0f;
            FUN_1001d8b0(index, 0x7a4, at, -1, -1, 0, 0, 0, &pose, &options);
        }
        goto finish;
    }
    if (DAT_1020b430[index].bs005.state == BS005_STATE_BEAM)
    {
        DAT_1020b430[index].bs005.frames++;
        motion = 0x14;
        if (DAT_1020b430[index].bs005.frames == 1 && DAT_1020b430[index].bs005.motionLayer == 2)
        {
            restart = 1;
            FUN_100b9bb0(index, 0x41, 0, 0);
        }
        if (DAT_1020b430[index].bs005.frames == 0x1e)
            FUN_100b9bb0(index, 0x43, 0, 1);
        if (DAT_10db6ee8[index].motionFrame == 0x3bd)
        {
            FUN_1016b230("19191919191919191928283737464646");
            FUN_10055ee0();
            Vec4 middle;
            Matrix4 pose;
            EffectOptions options;
            options.m_0004 = DAT_10daaae8[index].stats[STAT_EFFECT_PARAM];
            options.m_0008 = 1.1f;
            options.m_000e = 0;
            middle.Copy((DAT_1021bdf8[index][0]->worldMatrix.GetTranslation() + DAT_1021bdf8[index][1]->worldMatrix.GetTranslation()) * 0.5f);
            middle.z = 0.0f;
            pose.SetIdentity();
            pose.SetTranslation(middle);
            middle.Fill(0.0f);
            if (DAT_1021f3c0[DAT_1020b430[BS005_FIST_A_PIECE].words[BS005_PIECE_TARGET_WORD]] < 0)
                options.m_0008 *= 0.9f;
            if (DAT_1021f3c0[DAT_1020b430[BS005_FIST_A_PIECE].words[1]] < 0)
                options.m_0008 *= 0.9f;
            FUN_1001d8b0(index, 0x70c, middle, -1, -1, 0, 0, 0, &pose, &options);
        }
        if (DAT_10db6ee8[index].motionFrame > 0x3b3 && DAT_10db6ee8[index].motionFrame < 0x3be)
        {
            rightHit = 1;
            leftHit = 1;
            power = DAT_10daaae8[index].stats[STAT_EFFECT_PARAM] + 2;
        }
        if ((DAT_10874848.TestScriptFlag(BS005_SCRIPT_FLAG_DIFFICULTY) == 0 && DAT_1020b430[index].bs005.frames > 0xa5) ||
            (DAT_10874848.TestScriptFlag(BS005_SCRIPT_FLAG_DIFFICULTY) == 1 && DAT_1020b430[index].bs005.frames > 0x78) ||
            (DAT_10874848.TestScriptFlag(BS005_SCRIPT_FLAG_DIFFICULTY) == 2 && DAT_1020b430[index].bs005.frames > 0x5a))
            motion = 0x23;
        if (DAT_1020b430[index].bs005.frames < 0x1e)
            DAT_10db6ee8[index].targetHeading = FUN_10001f80(playerPos.x - ownPos.x, playerPos.y - ownPos.y) + BS005_PI;
        if (DAT_1020b430[index].bs005.frames > 0x1e && DAT_1020b430[index].bs005.motionLayer == 2)
        {
            DAT_1020b430[index].bs005.state = BS005_STATE_PICK;
            motion = BS005_MOTION_NONE;
        }
        goto finish;
    }
    if (DAT_1020b430[index].bs005.state == BS005_STATE_LIFT)
    {
        DAT_1020b430[index].bs005.attacking = 1;
        DAT_1020b430[index].bs005.frames++;
        if (DAT_1020b430[index].bs005.frames == 0x1e)
            FUN_100b9bb0(index, 0x43, 0, 0);
        if (DAT_1020b430[index].bs005.frames == 1)
        {
            motion = 0x15;
            restart = 1;
            FUN_100b9bb0(index, 0x40, 0, 0);
            goto finish;
        }
        if (DAT_1020b430[index].bs005.frames < 100)
        {
            motion = 0x15;
            if (DAT_10db6ee8[index].motionFrame == 0x421)
                DAT_1020b430[index].bs005.frames = 100;
            goto finish;
        }
        if (DAT_1020b430[index].bs005.frames < BS005_FRAMES_PART_TWO)
        {
            motion = 0x15;
            float lift = 95.0f - (float)(DAT_1020b430[index].bs005.frames - 100);
            if (lift > 0.0f)
                DAT_10db6ee8[index].matrix.m[14] += lift;
            if (DAT_1020b430[index].bs005.frames % (period / 2) == 0)
            {
                Matrix4 pose;
                Vec4 at;
                EffectOptions options;
                options.m_0004 = DAT_10daaae8[index].stats[STAT_EFFECT_PARAM];
                options.m_0008 = 0.65f;
                options.m_000e = 0;
                options.m_0000 = 0;
                pose.SetIdentity();
                pose.SetTranslation(playerPos);
                FUN_1001d8b0(index, 0x7b9, at, -1, -1, &DAT_10db6ee8[index].root->worldMatrix, 0, FUN_1013f880() % period, &pose, &options);
            }
            if (DAT_10db6ee8[index].motionFrame == 0x455)
            {
                motion = 0x16;
                DAT_1020b430[index].bs005.frames = BS005_FRAMES_PART_TWO;
            }
            DAT_10db6ee8[index].targetHeading = FUN_10001f80(playerPos.x - ownPos.x, playerPos.y - ownPos.y) + BS005_PI;
            goto finish;
        }
        if (DAT_1020b430[index].bs005.frames < BS005_FRAMES_PART_FOUR)
        {
            motion = 0x16;
            if (ownPos.z >= 600.0f)
                DAT_10db6ee8[index].targetHeading = FUN_10001f80(playerPos.x - ownPos.x, playerPos.y - ownPos.y) + BS005_PI;
            else
            {
                DAT_1020b430[index].bs005.frames = BS005_FRAMES_PART_FOUR;
                motion = 0x17;
                DAT_10db6ee8[index].targetHeading = DAT_10db6ee8[index].heading;
            }
            if (DAT_1020b430[index].bs005.frames % (period / 2) == 0)
            {
                Matrix4 pose;
                Vec4 at;
                EffectOptions options;
                options.m_0004 = DAT_10daaae8[index].stats[STAT_EFFECT_PARAM];
                options.m_0008 = 0.65f;
                options.m_000e = 0;
                options.m_0000 = 0;
                pose.SetIdentity();
                pose.SetTranslation(playerPos);
                FUN_1001d8b0(index, 0x7b9, at, -1, -1, &DAT_10db6ee8[index].root->worldMatrix, 0, FUN_1013f880() % period, &pose, &options);
            }
            goto finish;
        }
        if (DAT_1020b430[index].bs005.frames < 4000)
        {
            motion = 0x17;
            if (DAT_10db6ee8[index].motionFrame == 0x458)
            {
                FUN_1016b230("191919191919283746");
                FUN_10055ee0();
                Vec4 at;
                Matrix4 pose;
                EffectOptions options;
                options.m_0004 = DAT_10daaae8[index].stats[STAT_EFFECT_PARAM];
                options.m_0008 = 1.0f;
                options.m_000e = 0;
                pose.SetIdentity();
                options.m_0008 *= 0.8f;
                pose.m[12] = ownPos.x;
                pose.m[13] = ownPos.y;
                FUN_1001d8b0(index, 0x6ec, at, -1, -1, 0, 0, 0, &pose, &options);
            }
            if (DAT_10db6ee8[index].motionFrame == 0x472)
            {
                DAT_1020b430[index].bs005.state = BS005_STATE_PICK;
                DAT_1020b430[index].bs005.attacking = 0;
            }
        }
        goto finish;
    }
    if (DAT_1020b430[index].bs005.state == BS005_STATE_TURN)
    {
        if (DAT_1020b430[index].bs005.frames < 100)
        {
            motion = 4;
            if (DAT_1020b430[index].bs005.motionLayer == 5)
                DAT_1020b430[index].bs005.frames = 100;
            if (DAT_10daaae8[index].stats[STAT_MAX_HEALTH] / 4 < DAT_1020b430[index].bs005.healthMark - DAT_10daaae8[index].stats[STAT_HEALTH])
                DAT_1020b430[index].bs005.frames = BS005_FRAMES_PART_TWO;
        }
        else if (DAT_1020b430[index].bs005.frames < BS005_FRAMES_PART_TWO)
        {
            float heading = DAT_10db6ee8[index].heading;
            float wanted = FUN_10001f80(playerPos.x - ownPos.x, playerPos.y - ownPos.y) + BS005_PI;
            float error = wanted - heading;
            while (error > BS005_PI)
                error -= BS005_TWO_PI;
            while (error < -BS005_PI)
                error += BS005_TWO_PI;
            if (error > 0.0f)
                motion = 6;
            else if (error < 0.0f)
                motion = 7;
            DAT_10db6ee8[index].targetHeading = wanted;
            if (floorf(error) < 0.17453f)
                DAT_1020b430[index].bs005.frames = BS005_FRAMES_PART_TWO;
            if (DAT_10daaae8[index].stats[STAT_MAX_HEALTH] / 4 < DAT_1020b430[index].bs005.healthMark - DAT_10daaae8[index].stats[STAT_HEALTH])
                DAT_1020b430[index].bs005.frames = BS005_FRAMES_PART_TWO;
        }
        else
        {
            motion = 8;
            if (DAT_1020b430[index].bs005.motionLayer == 2)
                DAT_1020b430[index].bs005.state = BS005_STATE_PICK;
        }
        goto finish;
    }
    if (DAT_1020b430[index].bs005.state == BS005_STATE_CLOSE_ATTACK_A)
    {
        DAT_1020b430[index].bs005.frames++;
        motion = 0x1d;
        if (DAT_1020b430[index].bs005.frames == 1 && DAT_1020b430[index].bs005.motionLayer == 2)
        {
            restart = 1;
            FUN_100b9bb0(index, 0x45, 0, 1);
        }
        if (DAT_1020b430[index].bs005.frames > 0x1e && DAT_1020b430[index].bs005.motionLayer == 2)
        {
            DAT_1020b430[index].bs005.state = BS005_STATE_PICK;
            motion = BS005_MOTION_NONE;
        }
        // The hit effect of the swing is set up here but never started.
        if (DAT_10db6ee8[index].motionFrame > 0x4ab && DAT_10db6ee8[index].motionFrame < 0x4b4)
        {
            Matrix4 pose;
            Vec4 at;
            EffectOptions options;
            pose = DAT_1021bdf8[index][0]->matrix;
            pose.SetTranslation(DAT_1021bdf8[index][0]->worldMatrix.GetTranslation());
            rightHit = 1;
            options.followOwner = 1;
            power = DAT_10daaae8[index].stats[STAT_EFFECT_PARAM] - 3;
        }
        else if (DAT_10db6ee8[index].motionFrame > 0x4bc && DAT_10db6ee8[index].motionFrame < 0x4c3)
        {
            Matrix4 pose;
            Vec4 at;
            EffectOptions options;
            pose = DAT_1021bdf8[index][1]->matrix;
            pose.SetTranslation(DAT_1021bdf8[index][1]->worldMatrix.GetTranslation());
            leftHit = 1;
            options.followOwner = 1;
            power = DAT_10daaae8[index].stats[STAT_EFFECT_PARAM] - 3;
        }
        goto finish;
    }
    if (DAT_1020b430[index].bs005.state == BS005_STATE_CLOSE_ATTACK_B)
    {
        DAT_1020b430[index].bs005.frames++;
        if (DAT_1020b430[index].bs005.frames == 1)
        {
            DAT_1020b430[index].bs005.variant = FUN_1013f880() % 2;
            restart = 1;
            FUN_100b9bb0(index, 0x43, 0, 1);
        }
        if (DAT_1020b430[index].bs005.variant)
        {
            motion = 0x1f;
            if (DAT_10db6ee8[index].motionFrame > 0x4df && DAT_10db6ee8[index].motionFrame < 0x4f5)
            {
                rightHit = 1;
                power = DAT_10daaae8[index].stats[STAT_EFFECT_PARAM] - 2;
            }
        }
        else
        {
            motion = 0x20;
            if (DAT_10db6ee8[index].motionFrame > 0x519 && DAT_10db6ee8[index].motionFrame < 0x52d)
            {
                leftHit = 1;
                power = DAT_10daaae8[index].stats[STAT_EFFECT_PARAM] - 2;
            }
        }
        if (DAT_1020b430[index].bs005.frames > 0x1e && DAT_1020b430[index].bs005.motionLayer == 2)
        {
            DAT_1020b430[index].bs005.state = BS005_STATE_PICK;
            motion = BS005_MOTION_NONE;
        }
        goto finish;
    }
    if (DAT_1020b430[index].bs005.state == BS005_STATE_CLOSE_STOMP)
    {
        DAT_1020b430[index].bs005.frames++;
        motion = 0x21;
        if (DAT_1020b430[index].bs005.frames == 1 && DAT_1020b430[index].bs005.motionLayer == 2)
        {
            restart = 1;
            FUN_100b9bb0(index, 0x41, 0, 1);
        }
        if (DAT_1020b430[index].bs005.frames == 0x1e)
            FUN_100b9bb0(index, 0x43, 0, 0);
        if (DAT_10db6ee8[index].motionFrame == 0x570 || DAT_10db6ee8[index].motionFrame == 0x598 || DAT_10db6ee8[index].motionFrame == 0x5c0)
            StompBurst(index, playerPos, 5, 3, flameB, effectScale);
        else if (DAT_10db6ee8[index].motionFrame == 0x584 || DAT_10db6ee8[index].motionFrame == 0x5ac || DAT_10db6ee8[index].motionFrame == 0x5d4)
            StompBurst(index, playerPos, 3, 2, flameA, effectScale);
        if ((DAT_10db6ee8[index].motionFrame > 0x57c && DAT_10db6ee8[index].motionFrame < 0x585) || (DAT_10db6ee8[index].motionFrame > 0x5a3 && DAT_10db6ee8[index].motionFrame < 0x5ad) ||
            (DAT_10db6ee8[index].motionFrame > 0x5cb && DAT_10db6ee8[index].motionFrame < 0x5d5))
        {
            rightHit = 1;
            power = DAT_10daaae8[index].stats[STAT_EFFECT_PARAM];
        }
        if ((DAT_10db6ee8[index].motionFrame > 0x569 && DAT_10db6ee8[index].motionFrame < 0x571) || (DAT_10db6ee8[index].motionFrame > 0x58f && DAT_10db6ee8[index].motionFrame < 0x599) ||
            (DAT_10db6ee8[index].motionFrame > 0x5b6 && DAT_10db6ee8[index].motionFrame < 0x5c1))
        {
            leftHit = 1;
            power = DAT_10daaae8[index].stats[STAT_EFFECT_PARAM];
        }
        if (DAT_1020b430[index].bs005.frames > 0x1e && DAT_1020b430[index].bs005.motionLayer == 2)
        {
            DAT_1020b430[index].bs005.state = BS005_STATE_PICK;
            motion = BS005_MOTION_NONE;
        }
        goto finish;
    }
    if (DAT_1020b430[index].bs005.state != BS005_STATE_PICK)
        goto finish;
    DAT_1020b430[index].bs005.frames = 0;
    DAT_1020b430[index].bs005.variant = 0;
    DAT_1020b430[index].bs005.attacking = 0;
    {
        float turnLimit = 0.0f;
        int pick;
        if (DAT_10daaae8[index].held)
        {
            pick = FUN_1013f880() % 9;
            int gone = 0;
            for (int piece = BS005_FIRST_ROCK; piece < BS005_FIRST_ROCK + BS005_ROCK_COUNT; piece++)
                if (DAT_1021f3c0[DAT_1020b430[piece].words[BS005_PIECE_TARGET_WORD]] < 0)
                    gone++;
            if (pick == 4 || FUN_1013f880() % 100 < gone * 8)
            {
                if (FUN_1013f880() % 100 > gone * 8)
                {
                    if (pick == 4)
                        do
                            pick = FUN_1013f880() % 9;
                        while (pick == 4);
                }
                else
                    pick = 4;
            }
            switch (pick)
            {
            case 0:
                turnLimit = 0.17453f;
                DAT_1020b430[index].bs005.state = BS005_STATE_REST;
                break;
            case 1:
            case 7:
                turnLimit = 0.8f;
                DAT_1020b430[index].bs005.state = BS005_STATE_SLAM;
                break;
            case 2:
            case 6:
            case 8:
                turnLimit = 1.5f;
                DAT_1020b430[index].bs005.state = BS005_STATE_BACKHAND;
                break;
            case 3:
                DAT_1020b430[index].bs005.state = BS005_STATE_STOMP;
                turnLimit = BS005_PI;
                break;
            case 4:
                DAT_1020b430[index].bs005.state = BS005_STATE_ROCK_THROW;
                turnLimit = BS005_PI;
                break;
            case 5:
                turnLimit = 1.4f;
                DAT_1020b430[index].bs005.state = BS005_STATE_BEAM;
                break;
            }
        }
        else
        {
            pick = FUN_1013f880() % 10;
            if (pick == 4 || FUN_1013f880() % 10000 < DAT_1020b430[index].bs005.calmFrames ||
                (DAT_1020b430[index].bs005.healthMark - DAT_10daaae8[index].stats[STAT_HEALTH] > DAT_10daaae8[index].stats[STAT_MAX_HEALTH] / 4 &&
                 DAT_10874848.TestScriptFlag(BS005_SCRIPT_FLAG_DIFFICULTY) != 1) ||
                (DAT_1020b430[index].bs005.healthMark - DAT_10daaae8[index].stats[STAT_HEALTH] > DAT_10daaae8[index].stats[STAT_MAX_HEALTH] / 2 &&
                 DAT_10874848.TestScriptFlag(BS005_SCRIPT_FLAG_DIFFICULTY) == 1))
            {
                if (FUN_1013f880() % 10000 > DAT_1020b430[index].bs005.calmFrames &&
                    ((DAT_1020b430[index].bs005.healthMark - DAT_10daaae8[index].stats[STAT_HEALTH] < DAT_10daaae8[index].stats[STAT_MAX_HEALTH] / 4 &&
                      DAT_10874848.TestScriptFlag(BS005_SCRIPT_FLAG_DIFFICULTY) != 1) ||
                     (DAT_1020b430[index].bs005.healthMark - DAT_10daaae8[index].stats[STAT_HEALTH] < DAT_10daaae8[index].stats[STAT_MAX_HEALTH] / 2 &&
                      DAT_10874848.TestScriptFlag(BS005_SCRIPT_FLAG_DIFFICULTY) == 1)))
                    pick = FUN_1013f880() % 10;
                else
                    pick = 4;
            }
            switch (pick)
            {
            case 0:
            case 5:
                turnLimit = 1.4f;
                DAT_1020b430[index].bs005.state = BS005_STATE_BEAM;
                break;
            case 1:
            case 7:
                turnLimit = 0.8f;
                DAT_1020b430[index].bs005.state = BS005_STATE_SLAM;
                break;
            case 2:
            case 6:
            case 8:
                turnLimit = 2.4f;
                DAT_1020b430[index].bs005.state = BS005_STATE_SWEEP;
                break;
            case 3:
                turnLimit = 1.5f;
                DAT_1020b430[index].bs005.state = BS005_STATE_ROAR_WAVES;
                break;
            case 4:
                DAT_1020b430[index].bs005.state = BS005_STATE_SHATTER;
                turnLimit = BS005_PI;
                break;
            case 9:
                DAT_1020b430[index].bs005.state = BS005_STATE_LIFT;
                turnLimit = BS005_PI;
                break;
            }
        }
        if ((playerPos - ownPos).Length2D() < 700.0f)
        {
            switch (DAT_1020b430[index].bs005.state)
            {
            case BS005_STATE_SLAM:
                DAT_1020b430[index].bs005.state = BS005_STATE_CLOSE_ATTACK_A;
                break;
            case BS005_STATE_BACKHAND:
            case BS005_STATE_SWEEP:
                turnLimit = 1.4f;
                DAT_1020b430[index].bs005.state = BS005_STATE_CLOSE_ATTACK_B;
                break;
            case BS005_STATE_STOMP:
            case BS005_STATE_ROCK_THROW:
                if (DAT_1020b430[index].bs005.state == BS005_STATE_ROCK_THROW && FUN_1013f880() % 2 == 0)
                    break;
                turnLimit = 1.6f;
                DAT_1020b430[index].bs005.state = BS005_STATE_CLOSE_STOMP;
                break;
            }
        }
        float error = FUN_10001f80(playerPos.x - ownPos.x, playerPos.y - ownPos.y) + BS005_PI - DAT_10db6ee8[index].targetHeading;
        while (error > BS005_PI)
            error -= BS005_TWO_PI;
        while (error < -BS005_PI)
            error += BS005_TWO_PI;
        if (floorf(error) > turnLimit)
            DAT_1020b430[index].bs005.state = BS005_STATE_TURN;
    }
finish:
    if (refreshMotion != 0)
    {
        Playback *playing = DAT_10db6ee8[index].motion;
        if (playing->blending == 0)
        {
            DAT_1020b430[index].bs005.motionFrame = (int)playing->m_0004;
            DAT_1020b430[index].bs005.motionLayer = playing->layer;
        }
        else
        {
            DAT_1020b430[index].bs005.motionFrame = -1;
            DAT_1020b430[index].bs005.motionLayer = playing->nextLayer;
        }
    }
    if (motion >= 0)
        DAT_10db6ee8[index].PlayMotion(motion, restart, 5, 1.0f);
    DAT_1020b430[index].bs005.hitLevel = DAT_102550e0[index];
    int pieceNo = 2;
    for (int piece = BS005_FIRST_PIECE + 2; piece < BS005_FIRST_PIECE + BS005_PIECE_COUNT; piece++, pieceNo++)
    {
        if (DAT_1021f3c0[DAT_1020b430[piece].words[BS005_PIECE_TARGET_WORD]] > 0)
        {
            DAT_10daaae8[index].held = 1;
            DAT_1020b430[index].bs005.healthMark = DAT_10daaae8[index].stats[STAT_HEALTH];
            DAT_1020b430[index].bs005.calmFrames = 0;
            break;
        }
    }
    if (pieceNo == 0x10)
    {
        char wasHeld = DAT_10daaae8[index].held;
        DAT_10daaae8[index].held = 0;
        if (wasHeld != 0)
            DAT_10daaa80.RemoveOwnedBy(index + BS005_EFFECT_OWNER_BASE);
    }
    float heading = DAT_10db6ee8[index].heading;
    float wanted = DAT_10db6ee8[index].targetHeading;
    while (heading > BS005_PI)
        heading -= BS005_TWO_PI;
    while (wanted > BS005_PI)
        wanted -= BS005_TWO_PI;
    while (heading < -BS005_PI)
        heading += BS005_TWO_PI;
    while (wanted < -BS005_PI)
        wanted += BS005_TWO_PI;
    float turn = heading - wanted;
    while (turn > BS005_PI)
        turn -= BS005_TWO_PI;
    while (turn < -BS005_PI)
        turn += BS005_TWO_PI;
    if (DAT_10c635f8 == 0)
    {
        if ((float)floor(turn) > 0.225f)
            turn = turn > 0.0f ? 0.225f : -0.225f;
    }
    else if (DAT_10c635f8 == 1)
    {
        if ((float)floor(turn) > 0.15f)
            turn = turn > 0.0f ? 0.15f : -0.15f;
    }
    else
    {
        if ((float)floor(turn) > 0.3f)
            turn = turn > 0.0f ? 0.3f : -0.3f;
    }
    turn = turn * turnScale;
    DAT_1020b430[index].bs005.lastHealth = DAT_10daaae8[index].stats[STAT_HEALTH];
    DAT_10db6ee8[index].targetHeading = DAT_10db6ee8[index].heading - turn;
    if (rightHit != 0)
    {
        Vec4 swing;
        swing.Copy(DAT_1021bdf8[index][0]->worldMatrix.GetTranslation() - DAT_10802bf8[index].position);
        float yaw = (float)atan2(swing.x, swing.y) + BS005_PI;
        float pitch = (float)acos(swing.Length2D() / swing.Length());
        swing.Normalized3();
        swing.Copy(swing * 100.0f);
        if (swing.z < 0.0f)
            pitch = pitch * -1.0f;
        Matrix4 pose;
        EffectOptions options;
        pose = RotationX(pitch) * RotationZ(yaw);
        pose.SetTranslation(DAT_1021bdf8[index][0]->worldMatrix.GetTranslation() + swing);
        options.followOwner = 1;
        swing.Fill(0.0f);
        if (DAT_1021f3c0[DAT_1020b430[BS005_FIST_A_PIECE].words[BS005_PIECE_TARGET_WORD]] > 0)
        {
            FUN_1001d8b0(index, 0x7a6, swing, -1, -1, 0, 0, 0, &pose, &options);
            pose = RotationX(BS005_QUARTER_TURN) * pose;
            pose.SetTranslation(DAT_1021bdf8[index][0]->worldMatrix.GetTranslation() - swing * 0.5f);
            FUN_1001d8b0(index, 0x7a5, swing, -1, -1, 0, 0, 0, &pose, &options);
            pose.SetTranslation(DAT_1021bdf8[index][0]->worldMatrix.GetTranslation() - swing);
            FUN_1001d8b0(index, 0x7a5, swing, -1, -1, 0, 0, 0, &pose, &options);
        }
        else
        {
            FUN_1001d8b0(index, 0x7a8, swing, -1, -1, 0, 0, 0, &pose, &options);
            pose = RotationX(BS005_QUARTER_TURN) * pose;
            pose.SetTranslation(DAT_1021bdf8[index][0]->worldMatrix.GetTranslation() - swing * 0.5f);
            FUN_1001d8b0(index, 0x7a7, swing, -1, -1, 0, 0, 0, &pose, &options);
            pose.SetTranslation(DAT_1021bdf8[index][0]->worldMatrix.GetTranslation() - swing);
            FUN_1001d8b0(index, 0x7a7, swing, -1, -1, 0, 0, 0, &pose, &options);
        }
        if (power > 0)
        {
            options.m_0000 = 0;
            options.m_0004 = power;
            options.m_000e = 5;
            options.m_0008 = 1.0f;
            pose.SetIdentity();
            pose.SetTranslation(DAT_1021bdf8[index][0]->worldMatrix.GetTranslation());
            if (DAT_1021f3c0[DAT_1020b430[BS005_FIST_A_PIECE].words[BS005_PIECE_TARGET_WORD]] > 0)
                FUN_1001d8b0(index, 0x7a9, swing, -1, -1, 0, 0, 0, &pose, &options);
            else
            {
                options.m_0008 = 0.75f;
                FUN_1001d8b0(index, 0x7aa, swing, -1, -1, 0, 0, 0, &pose, &options);
            }
        }
    }
    if (leftHit != 0)
    {
        Vec4 swing;
        swing.Copy(DAT_1021bdf8[index][1]->worldMatrix.GetTranslation() - DAT_10802bf8[index].step);
        float yaw = (float)atan2(swing.x, swing.y) + BS005_PI;
        float pitch = (float)acos(swing.Length2D() / swing.Length());
        swing.Normalized3();
        swing.Copy(swing * 100.0f);
        if (swing.z < 0.0f)
            pitch = pitch * -1.0f;
        Matrix4 pose;
        EffectOptions options;
        pose = RotationX(pitch) * RotationZ(yaw);
        pose.SetTranslation(DAT_1021bdf8[index][1]->worldMatrix.GetTranslation() + swing);
        options.followOwner = 1;
        swing.Fill(0.0f);
        if (DAT_1021f3c0[DAT_1020b430[BS005_FIST_B_PIECE].words[BS005_PIECE_TARGET_WORD]] > 0)
        {
            FUN_1001d8b0(index, 0x7a6, swing, -1, -1, 0, 0, 0, &pose, &options);
            pose = RotationX(BS005_QUARTER_TURN) * pose;
            pose.SetTranslation(DAT_1021bdf8[index][1]->worldMatrix.GetTranslation() - swing * 0.5f);
            FUN_1001d8b0(index, 0x7a5, swing, -1, -1, 0, 0, 0, &pose, &options);
            pose.SetTranslation(DAT_1021bdf8[index][1]->worldMatrix.GetTranslation() - swing);
            FUN_1001d8b0(index, 0x7a5, swing, -1, -1, 0, 0, 0, &pose, &options);
        }
        else
        {
            FUN_1001d8b0(index, 0x7a8, swing, -1, -1, 0, 0, 0, &pose, &options);
            pose = RotationX(BS005_QUARTER_TURN) * pose;
            pose.SetTranslation(DAT_1021bdf8[index][1]->worldMatrix.GetTranslation() - swing * 0.5f);
            FUN_1001d8b0(index, 0x7a7, swing, -1, -1, 0, 0, 0, &pose, &options);
            pose.SetTranslation(DAT_1021bdf8[index][1]->worldMatrix.GetTranslation() - swing);
            FUN_1001d8b0(index, 0x7a7, swing, -1, -1, 0, 0, 0, &pose, &options);
        }
        if (power > 0)
        {
            options.m_0000 = 0;
            options.m_0004 = power;
            options.m_000e = 5;
            options.m_0008 = 1.0f;
            pose.SetIdentity();
            pose.SetTranslation(DAT_1021bdf8[index][1]->worldMatrix.GetTranslation());
            if (DAT_1021f3c0[DAT_1020b430[BS005_FIST_B_PIECE].words[BS005_PIECE_TARGET_WORD]] > 0)
                FUN_1001d8b0(index, 0x7a9, swing, -1, -1, 0, 0, 0, &pose, &options);
            else
            {
                options.m_0008 = 0.75f;
                FUN_1001d8b0(index, 0x7aa, swing, -1, -1, 0, 0, 0, &pose, &options);
            }
        }
    }
    if (flameA != 0)
    {
        Vec4 at;
        Matrix4 pose;
        EffectOptions options;
        options.m_0004 = DAT_10daaae8[index].stats[STAT_EFFECT_PARAM];
        options.m_0008 = effectScale;
        options.m_000e = 0;
        pose.SetIdentity();
        pose.m[12] = DAT_1021bdf8[index][0]->worldMatrix.m[12];
        pose.m[13] = DAT_1021bdf8[index][0]->worldMatrix.m[13];
        if (DAT_1021f3c0[DAT_1020b430[BS005_FIST_A_PIECE].words[BS005_PIECE_TARGET_WORD]] < 0)
        {
            options.m_0008 = options.m_0008 * 0.8f;
            FUN_1001d8b0(index, 0x7b2, at, -1, -1, 0, 0, 0, &pose, &options);
        }
        else
            FUN_1001d8b0(index, 0x7ad, at, -1, -1, 0, 0, 0, &pose, &options);
    }
    if (flameB != 0)
    {
        Vec4 at;
        Matrix4 pose;
        EffectOptions options;
        options.m_0004 = DAT_10daaae8[index].stats[STAT_EFFECT_PARAM];
        options.m_0008 = effectScale;
        options.m_000e = 0;
        pose.SetIdentity();
        pose.m[12] = DAT_1021bdf8[index][1]->worldMatrix.m[12];
        pose.m[13] = DAT_1021bdf8[index][1]->worldMatrix.m[13];
        if (DAT_1021f3c0[DAT_1020b430[BS005_FIST_B_PIECE].words[BS005_PIECE_TARGET_WORD]] < 0)
        {
            options.m_0008 = options.m_0008 * 0.8f;
            FUN_1001d8b0(index, 0x7b2, at, -1, -1, 0, 0, 0, &pose, &options);
        }
        else
            FUN_1001d8b0(index, 0x7ad, at, -1, -1, 0, 0, 0, &pose, &options);
    }
    if ((DAT_1021bdf8[index][0]->worldMatrix.GetTranslation() - DAT_10802bf8[index].position).LengthSquared3() > 5.0f)
        DAT_10802bf8[index].position.Copy(DAT_1021bdf8[index][0]->worldMatrix.GetTranslation());
    if ((DAT_1021bdf8[index][1]->worldMatrix.GetTranslation() - DAT_10802bf8[index].step).LengthSquared3() > 5.0f)
        DAT_10802bf8[index].step.Copy(DAT_1021bdf8[index][1]->worldMatrix.GetTranslation());
    if (DAT_104c0380 % 5 == 0)
    {
        Vec4 aim;
        Vec4 from;
        Vec4 hit;
        aim.Copy(playerPos - ownPos);
        aim.z = 0.0f;
        aim.Normalized3();
        aim.Copy(aim * 1000.0f);
        aim.z = 300.0f;
        from.Copy(DAT_118e6cb8);
        if (DAT_10255f08 != 0)
        {
            Node *first = DAT_10255f08->Find("CAboss", 0);
            Node *second = DAT_10255f08->Find("CAboss2", 0);
            if (first->Collide(0, 4, &aim, &from, &hit) != 0 || second->Collide(0, 4, &aim, &from, &hit) != 0)
            {
                hit.Copy(playerPos);
                hit.y -= 900.0f;
                hit.z = 0.0f;
                hit.Normalized3();
                hit.Copy(hit * 700.0f);
                DAT_10db9240 = hit.x;
                hit.y += 900.0f;
                DAT_10db9244 = hit.y;
            }
        }
    }
    return 0;
}
