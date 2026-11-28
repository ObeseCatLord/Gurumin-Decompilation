// Matrix constructors of the engine's math library (matrix_build.cpp): the identity and zero matrices that the other
// builders start from. Both return the matrix by value (hidden result pointer). The Matrix4 type is in matrix4.h.
#ifndef GURUMIN_MATRIX_BUILD_H
#define GURUMIN_MATRIX_BUILD_H

#include "matrix4.h"

Matrix4 IdentityMatrix();   // 0x101b0ba0: 1 on the diagonal, 0 elsewhere
Matrix4 ZeroMatrix();       // 0x101b0cd0: every element 0

#endif
