// The axis-angle quaternion builder of the engine's math library (vec4.cpp). The Vec4 type is in vec4.h.
#ifndef GURUMIN_QUAT_AXIS_H
#define GURUMIN_QUAT_AXIS_H

#include "vec4.h"

// 0x101ae950: the normalised rotation quaternion (x, y, z = vector part, w = scalar part) for `angle` radians about
// `axis`. `axis` itself is scaled by sin(angle / 2) on the way.
Vec4 QuatFromAxisAngle(Vec4 &axis, float angle);

#endif
