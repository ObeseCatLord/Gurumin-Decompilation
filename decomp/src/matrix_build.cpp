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
#include "key_track.h"
#include "vec_cross.h"
#include "ground_mesh.h"
#include "anim_move.h"

// Half of a field of view: the angle the projection scale is taken from.
#define HALF 0.5f

// 0x101b08c0: the rotation matrix of the quaternion `q` (x, y, z = vector part, w = scalar part): the standard
// conversion, scaled by 2 / |q|^2 so that a quaternion that is not exactly unit length still gives a rotation (a zero
// quaternion gives the scale 0). The translation row is 0 and _44 is 1. The original copies w first and squares z, y
// and x in that order. Callers: the axis rotation, the move probes, the camera and the key-frame blends. Not
// byte-identical yet: the zero stores of the matrix are interleaved with the products in the original in a way no
// statement order reproduces (about 6 lines).
Matrix4 RotationMatrix(const Vec4 &q)
{
    Matrix4 rotation;
    float w = q.w;
    float norm = w * w + q.x * q.x + q.y * q.y + q.z * q.z;
    float scale;
    if (norm > 0.0f)
        scale = 2.0f / norm;
    else
        scale = 0.0f;
    rotation._34 = 0.0f;
    rotation._24 = 0.0f;
    rotation._14 = 0.0f;
    rotation._43 = 0.0f;
    rotation._42 = 0.0f;
    rotation._41 = 0.0f;
    rotation._44 = 1.0f;
    float xs = q.x * q.x * scale;
    float ys = q.y * q.y * scale;
    float zs = q.z * q.z * scale;
    float xy = q.y * q.x * scale;
    float xz = (q.x * scale) * q.z;
    float yz = (q.y * scale) * q.z;
    float xw = scale * q.x * q.w;
    float yw = scale * q.y * q.w;
    float wz = (q.w * scale) * q.z;
    rotation._11 = 1.0f - (zs + ys);
    rotation._21 = wz + xy;
    rotation._31 = xz - yw;
    rotation._12 = xy - wz;
    rotation._22 = 1.0f - (zs + xs);
    rotation._32 = xw + yz;
    rotation._13 = yw + xz;
    rotation._23 = yz - xw;
    rotation._33 = 1.0f - (ys + xs);
    return rotation;
}

// 0x101b0a80: the heading of the matrix: the x axis (1, 0, 0) turned by the rotation block (translation dropped) and
// read as the angle atan2(x, y) on the ground plane. Callers: the swan, the script heading query and the move probes.
float Matrix4::M_101b0a80()
{
    Vec4 axis;
    Matrix4 rotation = *this;
    axis.y = 0.0f;
    axis.z = 0.0f;
    rotation._41 = 0.0f;
    rotation._42 = 0.0f;
    rotation._43 = 0.0f;
    axis.x = 1.0f;
    axis.Copy(Project(axis, rotation));
    return (float)atan2(axis.x, axis.y);
}

// 0x101b0b10: the same for the y axis (0, 1, 0): the heading of the matrix's transformed y axis. The original is a Matrix4
// member; it is declared as a __fastcall function (matrix in ecx, the same call) because a further member in matrix4.h
// shifts the stack slots of char_equip_models.cpp. Caller: the broken kskon props of the effect hit hook.
float __fastcall HeadingOfYAxis(Matrix4 *matrix)
{
    Vec4 axis;
    Matrix4 rotation = *matrix;
    axis.x = 0.0f;
    axis.z = 0.0f;
    rotation._41 = 0.0f;
    rotation._42 = 0.0f;
    rotation._43 = 0.0f;
    axis.y = 1.0f;
    axis.Copy(Project(axis, rotation));
    return (float)atan2(axis.x, axis.y);
}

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

// Determinants whose ratio to the spread of their products is below this are treated as zero (no inverse).
#define DETERMINANT_RATIO_LIMIT 1.0e-15

// Adds a product of the determinant to the sum of the positive products or to the sum of the negative ones. Keeping
// the two apart gives the spread (positive - negative) that the rounding-noise test of InverseMatrix needs.
#define ACCUMULATE_PRODUCT(term)     if ((term) >= 0.0)                   positive += (term);          else                                 negative += (term)

// 0x101b0d40: the inverse of `matrix` (the rotation block and the translation row; the last column is taken as
// 0, 0, 0, 1). The determinant of the 3x3 block is summed from its six products, the positive and the negative ones
// apart, so that the ratio of the determinant to the spread (positive - negative) can reject a determinant that is
// only rounding noise. A singular or nearly singular matrix gives the identity. The inverse of the block is the
// cofactors over the determinant; its translation is the old translation carried through the inverted block.
// Callers: the scene node animation and the camera. Not byte-identical yet: the original keeps the hidden result
// pointer in edx across the call to IdentityMatrix (cl knows that call leaves edx alone), ours keeps it in esi, which
// pushes every later stack offset by 4; the original also stores the ratio in the slot of the negative sum.
Matrix4 InverseMatrix(const Matrix4 &matrix)
{
    Matrix4 inverse;
    float negative;
    float positive;
    positive = negative = 0.0f;
    float term;
    term = matrix._22 * matrix._33 * matrix._11;
    ACCUMULATE_PRODUCT(term);
    term = matrix._23 * matrix._31 * matrix._12;
    ACCUMULATE_PRODUCT(term);
    term = matrix._21 * matrix._32 * matrix._13;
    ACCUMULATE_PRODUCT(term);
    term = -(matrix._31 * matrix._22 * matrix._13);
    ACCUMULATE_PRODUCT(term);
    term = -(matrix._21 * matrix._33 * matrix._12);
    ACCUMULATE_PRODUCT(term);
    term = -(matrix._23 * matrix._32 * matrix._11);
    ACCUMULATE_PRODUCT(term);
    float determinant = negative + positive;
    if (determinant != 0.0f)
    {
        float ratio = determinant / (positive - negative);
        ratio = ratio < 0.0f ? -ratio : ratio;
        if (ratio > DETERMINANT_RATIO_LIMIT)
        {
            determinant = 1.0f / determinant;
            inverse._11 = (matrix._22 * matrix._33 - matrix._23 * matrix._32) * determinant;
            inverse._21 = -((matrix._21 * matrix._33 - matrix._23 * matrix._31) * determinant);
            inverse._31 = (matrix._21 * matrix._32 - matrix._31 * matrix._22) * determinant;
            inverse._12 = -((matrix._12 * matrix._33 - matrix._32 * matrix._13) * determinant);
            inverse._22 = (matrix._11 * matrix._33 - matrix._31 * matrix._13) * determinant;
            inverse._32 = -((matrix._32 * matrix._11 - matrix._31 * matrix._12) * determinant);
            inverse._13 = (matrix._23 * matrix._12 - matrix._22 * matrix._13) * determinant;
            inverse._23 = -((matrix._23 * matrix._11 - matrix._21 * matrix._13) * determinant);
            inverse._33 = (matrix._22 * matrix._11 - matrix._21 * matrix._12) * determinant;
            inverse._41 = -(inverse._21 * matrix._42 + inverse._31 * matrix._43 + inverse._11 * matrix._41);
            inverse._34 = 0.0f;
            inverse._24 = 0.0f;
            inverse._14 = 0.0f;
            inverse._44 = 1.0f;
            inverse._42 = -(inverse._22 * matrix._42 + inverse._32 * matrix._43 + inverse._12 * matrix._41);
            inverse._43 = -(inverse._23 * matrix._42 + inverse._33 * matrix._43 + inverse._13 * matrix._41);
            return inverse;
        }
    }
    return IdentityMatrix();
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

// 0x101b1180: normalises the x/y/z of `v` in place (a zero-length v becomes all zero, w included) and returns a copy of
// it. Both branches return their own copy (the early return in the zero branch is what gives the original's frame). Callers: every movement and aiming routine.
Vec4 Vec3_Normalized(Vec4 *v)
{
    float length = Vec3_Length(v);
    if (length == 0.0f)
    {
        float zero = 0;
        v->Fill(zero);
        return *v;
    }
    v->x /= length;
    v->y /= length;
    v->z /= length;
    return *v;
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

// 0x101b1420: fills out[0 .. frameCount - 1] with the poses that blend the pose `from` into the pose `to`. The rotation of
// each end is a quaternion (the translation of `from` is cleared first) and the frames in between come from a spherical
// interpolation between two keys, at frame 0 and frame frameCount - 1. The translation is interpolated the same way
// when blendTranslation is non-zero, else every frame takes the translation of `to`. Always returns 1. Caller:
// Node::BlendFrames (skeleton roots blend their translation too). Not byte-identical yet: the original's frame is 0x20
// bytes larger (two more Vec4 temporaries for the call results) and the loop counter and out pointer swap registers.
int MatrixBlend(Matrix4 *out, Matrix4 from, Matrix4 to, int frameCount, int blendTranslation)
{
    Vec4 fromTranslation;
    Vec4 toTranslation;
    Vec4 noTranslation;
    Vec4 fromRotation;
    Vec4 toRotation;
    KeyBank translationKeys;
    KeyBank rotationKeys;
    noTranslation.Set(0.0f, 0.0f, 0.0f, 0.0f);
    fromTranslation.Copy(from.GetTranslation());
    from.SetTranslation(noTranslation);
    fromRotation.Copy(QuatFromMatrix(from));
    toTranslation.Copy(to.GetTranslation());
    toRotation.Copy(QuatFromMatrix(to));
    rotationKeys.Clear();
    rotationKeys.Insert(0, fromRotation.x, fromRotation.y, fromRotation.z, fromRotation.w);
    rotationKeys.Insert(frameCount - 1, toRotation.x, toRotation.y, toRotation.z, toRotation.w);
    if (blendTranslation)
    {
        translationKeys.Clear();
        translationKeys.Insert(0, fromTranslation.x, fromTranslation.y, fromTranslation.z, fromTranslation.w);
        translationKeys.Insert(frameCount - 1, toTranslation.x, toTranslation.y, toTranslation.z, toTranslation.w);
    }
    for (int i = 0; i < frameCount; i++)
    {
        rotationKeys.Sample(i, &fromRotation.x, &fromRotation.y, &fromRotation.z, &fromRotation.w, KEY_SAMPLE_ROTATION);
        out[i] = RotationMatrix(fromRotation);
        if (blendTranslation)
        {
            translationKeys.Sample(i, &fromTranslation.x, &fromTranslation.y, &fromTranslation.z, &fromTranslation.w, 0);
            out[i].SetTranslation(fromTranslation);
        }
        else
            out[i].SetTranslation(toTranslation);
    }
    return 1;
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
