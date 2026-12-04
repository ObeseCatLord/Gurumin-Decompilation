// Looking for a ledge or wall beside a character (0x10050df0, called by 0x1006be40): the ground below it, a wall to
// its side and the ground beyond that wall.

#include "node.h"
#include "map_vars.h"
#include <math.h>

#include "vec4.h"

#include "anim_model.h"
#include "app_calls_1005.h"
#include "spit_charge_enemy.h"

typedef char check_charrecord[sizeof(AnimModel) == 0x249c ? 1 : -1];

#include "enemy_chase_hop.h"

// 0x10050df0 (Char_ProbeSideLedge). Casts down from character `index` for the ground (*ground; *drop = its depth
// below the character, -1 without ground), then from 10 units above that ground, pulled 10 units back, a ray
// `reach` units to the character's left. With a wall hit (*wall, *wallDistance) it looks for ground 1000 units below
// a point 100 units further left: returns 2 with *height = the height difference (absolute) of that ground above the wall hit,
// or 1 without ground there. Returns 0 without ground or wall (*wallDistance = -1 when the ground was found).
extern "C" int FUN_10050df0(int index, Vec4 *wall, Vec4 *ground, float *wallDistance, float *height, float *drop,
                            float reach)
{
    Vec4 from;
    Vec4 side;
    Vec4 forward;
    Vec4 wallHit;
    from.x = DAT_10db6ee8[index].matrix.translation.x;
    from.y = DAT_10db6ee8[index].matrix.translation.y;
    from.z = DAT_10db6ee8[index].matrix.translation.z + 10.0f;
    from.w = DAT_10db6ee8[index].matrix._44;
    side.Fill(0.0f);
    side.x = reach;
    side.RotateZ(-DAT_10db6ee8[index].heading - 1.5708f);
    forward.Copy(side);
    forward.Normalized3();
    *drop = -1.0f;
    {
        Vec4 top;
        Vec4 bottom;
        Vec4 unused;
        Vec4 floor;
        floor.Fill(0.0f);
        top.x = DAT_10db6ee8[index].matrix._41;
        top.y = DAT_10db6ee8[index].matrix._42;
        top.z = DAT_10db6ee8[index].matrix._43;
        floor.x = -200000.0f;
        top.w = DAT_10db6ee8[index].matrix._44;
        bottom.Copy(top);
        bottom.z -= 100000.0f;
        if (DAT_10255f08 != 0)
            DAT_10255f08->CastSegment(0, 0x4000000, &bottom, &top, &floor, 0);
        from.Copy(floor);
        if (floor.x == -200000.0f)
            return 0;
    }
    ground->Copy(from);
    *drop = fabsf(DAT_10db6ee8[index].matrix.translation.z - from.z);
    from.z += 10.0f;
    from.Copy(from - forward * 10.0f);
    side.Copy(side + from);
    float distance = -1.0f;
    if (DAT_10255f08 != 0 && DAT_10255f08->RayCast(0, 4, 0x4000000, &side, &from, &wallHit, 0) != 0)
        distance = (wallHit - from).Length();
    if (distance == -1.0f)
    {
        if (wallDistance != 0)
            *wallDistance = -1.0f;
        return 0;
    }
    if (wall != 0)
        wall->Copy(wallHit);
    if (wallDistance != 0)
        *wallDistance = distance;
    side.Fill(0.0f);
    side.x = 100.0f;
    side.RotateZ(-DAT_10db6ee8[index].heading - 1.5708f);
    from.Copy(wallHit + side);
    if (FUN_100248e0(from, &forward, 1000.0f) == 0)
        return 1;
    if (height != 0)
        *height = fabsf(forward.z - wallHit.z);
    return 2;
}

// 0x100509e0 (Char_ProbeSideStep). Like Char_ProbeSideLedge, but starting 40 units above the character and probing
// for ground both 100 units to the left of the wall hit (near) and 100 units to the right (far). Casts down from
// character `index` for the ground (*ground; *drop = its depth below the character, -1 without ground), then a ray
// `reach` units to the character's left. With a wall hit (*wall, *wallDistance) returns 1 when there is no near
// ground or the far ground is not higher than the near ground; otherwise 2 with *height = the absolute height of the
// near ground above the wall hit. Returns 0 without ground or wall (*wallDistance = -1 when the ground was found).
extern "C" int FUN_100509e0(int index, Vec4 *wall, Vec4 *ground, float *wallDistance, float *height, float *drop,
                            float reach)
{
    Vec4 from;
    Vec4 side;
    Vec4 forward;
    Vec4 wallHit;
    from.x = DAT_10db6ee8[index].matrix.translation.x;
    from.y = DAT_10db6ee8[index].matrix.translation.y;
    from.z = DAT_10db6ee8[index].matrix.translation.z + 40.0f;
    from.w = DAT_10db6ee8[index].matrix._44;
    side.Fill(0.0f);
    side.x = reach;
    side.RotateZ(-DAT_10db6ee8[index].heading - 1.5708f);
    forward.Copy(side);
    forward.Normalized3();
    *drop = -1.0f;
    {
        Vec4 top;
        Vec4 bottom;
        Vec4 unused;
        Vec4 floor;
        floor.Fill(0.0f);
        top.x = DAT_10db6ee8[index].matrix._41;
        top.y = DAT_10db6ee8[index].matrix._42;
        top.z = DAT_10db6ee8[index].matrix._43;
        floor.x = -200000.0f;
        top.w = DAT_10db6ee8[index].matrix._44;
        bottom.Copy(top);
        bottom.z -= 100000.0f;
        if (DAT_10255f08 != 0)
            DAT_10255f08->CastSegment(0, 0x4000000, &bottom, &top, &floor, 0);
        from.Copy(floor);
        if (floor.x == -200000.0f)
            return 0;
    }
    ground->Copy(from);
    *drop = fabsf(DAT_10db6ee8[index].matrix.translation.z - from.z);
    from.z += 10.0f;
    from.Copy(from - forward * 10.0f);
    side.Copy(side + from);
    float distance = -1.0f;
    if (DAT_10255f08 != 0 && DAT_10255f08->RayCast(0, 4, 0x4000000, &side, &from, &wallHit, 0) != 0)
        distance = (wallHit - from).Length();
    if (distance == -1.0f)
    {
        if (wallDistance != 0)
            *wallDistance = -1.0f;
        return 0;
    }
    if (wall != 0)
        wall->Copy(wallHit);
    if (wallDistance != 0)
        *wallDistance = distance;
    side.Fill(0.0f);
    side.x = 100.0f;
    side.RotateZ(-DAT_10db6ee8[index].heading - 1.5708f);
    from.Copy(wallHit + side);
    int nearFound = FUN_100248e0(from, &forward, 1000.0f);
    from.Copy(wallHit - side);
    int farFound = FUN_100248e0(from, &side, 1000.0f);
    if (nearFound == 0 || (farFound == 1 && forward.z - wallHit.z >= side.z - wallHit.z))
        return 1;
    if (height != 0)
        *height = fabsf(forward.z - wallHit.z);
    return 2;
}
