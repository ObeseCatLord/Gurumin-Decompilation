// Matrix builders of the engine's math library (APP.dll 0x101b0ba0-0x101b1c20): the identity, zero, translation,
// scale, rotation and projection matrices, the transpose and product of matrices, and the unit normal of a triangle.
// Matrices are row-major with row vectors multiplied on the left (see matrix4.h); every builder returns its matrix by
// value through a hidden result pointer. In the original this unit saw Matrix4's destructor as an empty inline function
// (matrix4_empty_dtor.h), so none of these functions calls it.
#include <math.h>
#include <string.h>

#include "vec3.h"
#include "vec4.h"
#include "matrix4.h"
#include "matrix4_empty_dtor.h"
#include "matrix_build.h"
#include "matrix_transform.h"
#include "quat_axis.h"
#include "vec_cross.h"
#include "ground_mesh.h"
#include "anim_move.h"

// Half of a field of view: the angle the projection scale is taken from.
#define HALF 0.5f

// 0x101b0ba0: the identity matrix. The original writes the zeros first in an order of its own, then the ones.
Matrix4 IdentityMatrix()
{
    Matrix4 identity;
    identity._34 = 0.0f;
    identity._43 = 0.0f;
    identity._32 = 0.0f;
    identity._31 = 0.0f;
    identity._24 = 0.0f;
    identity._23 = 0.0f;
    identity._42 = 0.0f;
    identity._21 = 0.0f;
    identity._14 = 0.0f;
    identity._13 = 0.0f;
    identity._12 = 0.0f;
    identity._41 = 0.0f;
    identity._44 = 1.0f;
    identity._33 = 1.0f;
    identity._22 = 1.0f;
    identity._11 = 1.0f;
    return identity;
}

// 0x101b0c10: a perspective projection for the vertical and horizontal field of view `fieldOfView` (radians) with
// the clip planes at nearPlane and farPlane: _11 = _22 = 1 / tan(fov / 2), _33 = far / (far - near), _34 = 1 and
// _43 = -_33 * near (the Direct3D layout). The original builds it in 16 plain floats (no Matrix4 constructor call) and
// copies them out as a Matrix4; callers: map view and camera setup.
Matrix4 Perspective(float nearPlane, float farPlane, float fieldOfView)
{
    float cells[MATRIX_ELEMENT_COUNT];
    float width = 1.0f / (float)tan(fieldOfView * HALF);
    float height = 1.0f / (float)tan(fieldOfView * HALF);
    memset(cells, 0, sizeof cells);
    cells[0] = width;
    cells[11] = 1.0f;
    cells[5] = height;
    float depthScale = farPlane / (farPlane - nearPlane);
    cells[10] = depthScale;
    cells[14] = -depthScale * nearPlane;
    return *(Matrix4 *)cells;
}

// 0x101b0cd0: the zero matrix. The original stores the sixteen zeros from the last element to the first.
Matrix4 ZeroMatrix()
{
    Matrix4 zero;
    zero._44 = 0.0f;
    zero._43 = 0.0f;
    zero._42 = 0.0f;
    zero._41 = 0.0f;
    zero._34 = 0.0f;
    zero._33 = 0.0f;
    zero._32 = 0.0f;
    zero._31 = 0.0f;
    zero._24 = 0.0f;
    zero._23 = 0.0f;
    zero._22 = 0.0f;
    zero._21 = 0.0f;
    zero._14 = 0.0f;
    zero._13 = 0.0f;
    zero._12 = 0.0f;
    zero._11 = 0.0f;
    return zero;
}

// 0x101b1090: the transpose of `matrix` (rows and columns swapped). Callers: mesh release and debug box.
Matrix4 Transpose(const Matrix4 &matrix)
{
    Matrix4 result;
    for (int row = 0; row < 4; row++)
        for (int column = 0; column < 4; column++)
            result.m[row * 4 + column] = matrix.m[column * 4 + row];
    return result;
}

// 0x101b10f0: the product of two matrices, result[row][column] = sum over k of right[row][k] * left[k][column]
// (the same product as Matrix4::operator*, with the operands the other way round). Callers: map view and camera.
Matrix4 Multiply(const Matrix4 &left, const Matrix4 &right)
{
    Matrix4 result = ZeroMatrix();
    for (int row = 0; row < 4; row++)
        for (int column = 0; column < 4; column++)
            for (int k = 0; k < 4; k++)
                result.m[row * 4 + column] += right.m[row * 4 + k] * left.m[k * 4 + column];
    return result;
}

// 0x101b1200: the unit normal of the triangle (a, b, c): the cross product of (a - b) and (c - b), normalised.
// Caller: the ground mesh builder (vertex normals).
Vec4 Triangle_Normal(const Vec4 &a, const Vec4 &b, const Vec4 &c)
{
    Vec4 edgeB;
    Vec4 edgeA;
    Vec4 normal;
    edgeA.Copy(a - b);
    edgeB.Copy(c - b);
    normal.Copy(Cross(edgeA, edgeB));
    return normal.Normalized3();
}

// 0x101b1290: turns this vector about `axis` by `angle` radians: the axis is copied (the quaternion builder scales its
// argument), the quaternion is normalised and turned into a rotation matrix, and the vector is projected through it.
// Caller: the debug shape and pendulum code.
void Vec4::RotateAxis(const Vec4 &axis, float angle)
{
    Vec4 quaternion;
    Vec4 work;
    work.Copy(axis);
    quaternion.Copy(QuatFromAxisAngle(work, angle));
    quaternion.Normalize();
    Matrix4 rotation = Matrix4(RotationMatrix(quaternion));
    work.x = x;
    work.y = y;
    work.z = z;
    work.Copy(Project(work, rotation));
    x = work.x;
    y = work.y;
    z = work.z;
}

// 0x101b1360: the identity moved by (x, y, z): the translation row of the matrix.
Matrix4 TranslationMatrix(float x, float y, float z)
{
    Matrix4 matrix = Matrix4(IdentityMatrix());
    matrix.m[MATRIX_TRANSLATION_X] = x;
    matrix.m[MATRIX_TRANSLATION_Y] = y;
    matrix.m[MATRIX_TRANSLATION_Z] = z;
    return matrix;
}

// 0x101b13c0: the identity scaled by (x, y, z): the diagonal of the rotation block.
Matrix4 Scaling(float x, float y, float z)
{
    Matrix4 matrix = Matrix4(IdentityMatrix());
    matrix._11 = x;
    matrix._22 = y;
    matrix._33 = z;
    return matrix;
}

// 0x101b16f0: `point` turned by `angle` radians about `axis` (the point's w is 0 in the result). The original passes
// the caller's `axis` straight to QuatFromAxisAngle, which scales it by sin(angle / 2). Caller: the move probes of
// AnimModel::MoveWithCollisions.
Vec4 RotateAboutAxis(Vec4 *axis, float angle, const Vec4 *point)
{
    Vec4 quaternion;
    Vec4 result;
    quaternion.Copy(QuatFromAxisAngle(*axis, angle));
    Matrix4 rotation = Matrix4(RotationMatrix(quaternion));
    result.Copy(Project(*point, rotation));
    return result;
}

// 0x101b17a0: `matrix` with its scale divided out (translation dropped): the lengths of the three transformed unit
// axes are the scale, and the inverse scale times the rotation block leaves the pure rotation. Caller: the scene
// node animation (FUN_10175f20).
Matrix4 UnscaledMatrix(const Matrix4 *matrix)
{
    Matrix4 rotation = *matrix;
    rotation._41 = 0.0f;
    rotation._42 = 0.0f;
    rotation._43 = 0.0f;
    Vec4 axis;
    Vec3 scale;
    axis.Set(1.0f, 0.0f, 0.0f, 0.0f);
    axis.Copy(Project(axis, rotation));
    scale.x = axis.Length();
    axis.Set(0.0f, 1.0f, 0.0f, 0.0f);
    axis.Copy(Project(axis, rotation));
    scale.y = axis.Length();
    axis.Set(0.0f, 0.0f, 1.0f, 0.0f);
    axis.Copy(Project(axis, rotation));
    scale.z = axis.Length();
    Matrix4 inverseScale = Scaling(scale.x, scale.y, scale.z);
    inverseScale = InverseMatrix(inverseScale);
    return Matrix4(inverseScale * rotation);
}

// 0x101b1910: splits `matrix` into its scale (lengths of the three transformed unit axes), rotation (a normalised
// quaternion) and translation (the last row, w = 0). Always returns 0. Caller: Node::ApplyCommandText.
int DecomposeMatrix(const Matrix4 *matrix, Vec4 *scale, Vec4 *rotation, Vec4 *translation)
{
    translation->x = matrix->_41;
    translation->y = matrix->_42;
    translation->z = matrix->_43;
    translation->w = 0.0f;
    Matrix4 rotationBlock = *matrix;
    rotationBlock._41 = 0.0f;
    rotationBlock._42 = 0.0f;
    rotationBlock._43 = 0.0f;
    float scaleZ;
    {
        Vec4 axis;
        axis.Set(1.0f, 0.0f, 0.0f, 0.0f);
        axis.Copy(Project(axis, rotationBlock));
        scale->x = axis.Length();
        axis.Set(0.0f, 1.0f, 0.0f, 0.0f);
        axis.Copy(Project(axis, rotationBlock));
        scale->y = axis.Length();
        axis.Set(0.0f, 0.0f, 1.0f, 0.0f);
        axis.Copy(Project(axis, rotationBlock));
        scaleZ = axis.Length();
    }
    scale->z = scaleZ;
    Matrix4 inverseScale = Scaling(scale->x, scale->y, scaleZ);
    inverseScale = InverseMatrix(inverseScale);
    rotationBlock = inverseScale * rotationBlock;
    {
        Vec4 quaternion = QuatFromMatrix(rotationBlock);
        quaternion.Normalize();
        rotation->x = quaternion.x;
        rotation->y = quaternion.y;
        rotation->z = quaternion.z;
        rotation->w = quaternion.w;
    }
    return 0;
}

// 0x101b1ad0: a turn of `angle` radians about the x axis (_22 = _33 = cos, _23 = -sin, _32 = sin).
Matrix4 RotationX(float angle)
{
    float cosine = (float)cos(angle);
    float sine = (float)sin(angle);
    Matrix4 matrix = IdentityMatrix();
    matrix._22 = cosine;
    matrix._23 = -sine;
    matrix._32 = sine;
    matrix._33 = cosine;
    return matrix;
}

// 0x101b1b40: a turn of `angle` radians about the z axis (_11 = _22 = cos, _12 = -sin, _21 = sin).
Matrix4 RotationZ(float angle)
{
    float cosine = (float)cos(angle);
    float sine = (float)sin(angle);
    Matrix4 matrix = IdentityMatrix();
    matrix._11 = cosine;
    matrix._12 = -sine;
    matrix._21 = sine;
    matrix._22 = cosine;
    return matrix;
}

// 0x101b1bb0: a turn of `angle` radians about the y axis (_11 = _33 = cos, _13 = sin, _31 = -sin).
Matrix4 RotationY(float angle)
{
    float cosine = (float)cos(angle);
    float sine = (float)sin(angle);
    Matrix4 matrix = IdentityMatrix();
    matrix._11 = cosine;
    matrix._13 = sine;
    matrix._31 = -sine;
    matrix._33 = cosine;
    return matrix;
}

// 0x101b1f30: the matrix that turns the z axis into `direction`: the heading of the direction about z, then the pitch
// of what is left, as RotationX(pitch) * RotationZ(heading). The original also builds RotationX(-pitch) and drops it.
// Callers: the move probes and the drill claws.
Matrix4 DirectionMatrix(Vec4 direction)
{
    Vec4 turned;
    turned.Copy(direction);
    float heading = (float)atan2(direction.x, direction.y);
    {
        Matrix4 undoHeading = Matrix4(RotationZ(-heading));
        turned.Copy(Project(turned, undoHeading));
    }
    float pitch = (float)atan2(turned.y, turned.z);
    RotationX(-pitch);
    return Matrix4(RotationX(pitch) * RotationZ(heading));
}
