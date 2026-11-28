// PathSettings: declared here once (first used by src/camera_path_select.cpp).
#ifndef GURUMIN_CAMERA_PATH_SELECT_H
#define GURUMIN_CAMERA_PATH_SELECT_H

#include "matrix4.h"

struct Node;

// Per camera path: two values from the path node, a flag and the target's flag 0x10.
struct PathSettings
{
    int m_0000;
    int m_0004;
    int m_0008;
    int m_000c;
};

#endif
