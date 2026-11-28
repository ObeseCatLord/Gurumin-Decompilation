// The math library's own view of Matrix4: its destructor is an empty inline function there, so the builders in
// matrix_build.cpp never call 0x1013eda0 (the out-of-line empty destructor the other units call). Include this
// header only in units whose original object code has no destructor call for Matrix4 locals.
#ifndef GURUMIN_MATRIX4_EMPTY_DTOR_H
#define GURUMIN_MATRIX4_EMPTY_DTOR_H

#include "matrix4.h"

inline Matrix4::~Matrix4()
{
}

#endif
