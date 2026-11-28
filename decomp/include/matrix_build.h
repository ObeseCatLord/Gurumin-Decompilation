// Matrix constructors of the engine's math library (the end of vec4.cpp): the identity and zero matrices that the other
// builders start from. Both return the matrix by value (hidden result pointer). The Matrix4 type is in matrix4.h.
#ifndef GURUMIN_MATRIX_BUILD_H
#define GURUMIN_MATRIX_BUILD_H

#include "matrix4.h"

Matrix4 IdentityMatrix();   // 0x101b0ba0: 1 on the diagonal, 0 elsewhere
Matrix4 ZeroMatrix();       // 0x101b0cd0: every element 0

// 0x101b1420: fills out[0 .. frameCount - 1] with the poses that blend the pose `from` into the pose `to`: the rotation
// is a spherical interpolation of the two quaternions; the translation is interpolated linearly when blendTranslation
// is non-zero and is `to`'s translation in every frame otherwise. Always returns 1. Caller: Node::BlendFrames.
int MatrixBlend(Matrix4 *out, Matrix4 from, Matrix4 to, int frameCount, int blendTranslation);

// 0x101b1c20: the view matrix of a camera at `eye` looking at `target` (`up` is the up direction, `roll` a turn about the
// view axis in radians, 0 = none); the identity when eye == target. Callers: the camera refresh, the map view, camera setup.
Matrix4 LookAt(Vec4 eye, Vec4 target, const Vec4 *up, float roll);

// 0x101b0b10: heading of the matrix's transformed y axis, atan2(x, y). A Matrix4 member in the original; declared here as
// a __fastcall function (the matrix in ecx) so that matrix4.h stays as the other units saw it. Sibling of
// Matrix4::M_101b0a80 (x axis).
float __fastcall HeadingOfYAxis(Matrix4 *matrix);

#endif
