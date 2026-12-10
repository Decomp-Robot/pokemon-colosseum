#include <sysdolphin/baselib/mtx.h>

#include <sysdolphin/baselib/debug.h>
#include <sysdolphin/baselib/math.h>
#include <sysdolphin/baselib/objalloc.h>
#include <sysdolphin/baselib/util.h>

static HSD_ObjAllocData mtx_alloc_data;
static HSD_ObjAllocData vec_alloc_data;

Mtx HSD_identityMtx = {
    {1.0f, 0.0f, 0.0f, 0.0f},
    {0.0f, 1.0f, 0.0f, 0.0f},
    {0.0f, 0.0f, 1.0f, 0.0f},
};

void HSD_MtxInitAllocData(void)
{
    HSD_ObjAllocInit(&mtx_alloc_data, sizeof(Mtx), 4);
}

HSD_ObjAllocData* HSD_MtxGetAllocData(void)
{
    return &mtx_alloc_data;
}

void HSD_VecInitAllocData(void)
{
    HSD_ObjAllocInit(&vec_alloc_data, sizeof(Vec), 4);
}

HSD_ObjAllocData* HSD_VecGetAllocData(void)
{
    return &vec_alloc_data;
}

void HSD_MtxFree(MtxPtr mtx)
{
    if (mtx != NULL) {
        HSD_ObjFree(&mtx_alloc_data, mtx);
    }
}

MtxPtr HSD_MtxAlloc(void)
{
    MtxPtr mtx = HSD_ObjAlloc(&mtx_alloc_data);
    HSD_ASSERT(918, mtx);
    return mtx;
}

void HSD_VecFree(Vec* vec)
{
    if (vec != NULL) {
        HSD_ObjFree(&vec_alloc_data, vec);
    }
}

Vec* HSD_VecAlloc(void)
{
    Vec* vec = HSD_ObjAlloc(&vec_alloc_data);
    HSD_ASSERT(887, vec);
    return vec;
}

void HSD_MtxBlend(MtxPtr src, MtxPtr base, f32 scale, MtxPtr dst)
{
    dst[0][0] = base[0][0] + scale * src[0][0];
    dst[0][1] = base[0][1] + scale * src[0][1];
    dst[0][2] = base[0][2] + scale * src[0][2];
    dst[0][3] = base[0][3] + scale * src[0][3];
    dst[1][0] = base[1][0] + scale * src[1][0];
    dst[1][1] = base[1][1] + scale * src[1][1];
    dst[1][2] = base[1][2] + scale * src[1][2];
    dst[1][3] = base[1][3] + scale * src[1][3];
    dst[2][0] = base[2][0] + scale * src[2][0];
    dst[2][1] = base[2][1] + scale * src[2][1];
    dst[2][2] = base[2][2] + scale * src[2][2];
    dst[2][3] = base[2][3] + scale * src[2][3];
}

static inline f32 ScaleFactorReciprocal(f32 v)
{
    if (v >= 0.0f) {
        return 1.0f / (v + HSD_EPSILON);
    }
    return 1.0f / (v - HSD_EPSILON);
}

void HSD_MtxSRT(MtxPtr dst, Vec* scale, Quaternion* quat, Vec* translate, Vec* scale_factor)
{
    Mtx temp;

    MTXScale(dst, scale->x, scale->y, scale->z);
    MTXQuat(temp, quat);

    if (scale_factor != NULL) {
        f32 invX = ScaleFactorReciprocal(scale_factor->x);
        f32 invY = ScaleFactorReciprocal(scale_factor->y);
        f32 invZ = ScaleFactorReciprocal(scale_factor->z);

        temp[0][1] *= scale_factor->y * invX;
        temp[0][2] *= scale_factor->y * invX;
        temp[1][0] *= scale_factor->x * invY;
        temp[1][2] *= scale_factor->z * invY;
        temp[2][0] *= scale_factor->x * invZ;
        temp[2][1] *= scale_factor->y * invZ;
    }

    PSMTXConcat(temp, dst, dst);
    dst[0][3] = translate->x;
    dst[1][3] = translate->y;
    dst[2][3] = translate->z;
}

static inline f32 HSD_Sinf(f32 x)
{
    return (f32) sin(x);
}

static inline f32 HSD_Cosf(f32 x)
{
    return (f32) cos(x);
}

void HSD_MtxEulerSRT(MtxPtr dst, Vec* scale, Vec* euler, Vec* translate, Vec* scale_factor)
{
    f32 sinX = HSD_Sinf(euler->x);
    f32 cosX = HSD_Cosf(euler->x);
    f32 sinY = HSD_Sinf(euler->y);
    f32 cosY = HSD_Cosf(euler->y);
    f32 sinZ = HSD_Sinf(euler->z);
    f32 cosZ = HSD_Cosf(euler->z);
    f32 scaleX0;
    f32 scaleY0;
    f32 scaleZ0;
    f32 scaleX1;
    f32 scaleY1;
    f32 scaleZ1;
    f32 scaleX2;
    f32 scaleY2;
    f32 scaleZ2;

    scaleX0 = scaleX1 = scaleX2 = scale->x;
    scaleY0 = scaleY1 = scaleY2 = scale->y;
    scaleZ0 = scaleZ1 = scaleZ2 = scale->z;

    if (scale_factor != NULL) {
        f32 invX = ScaleFactorReciprocal(scale_factor->x);
        f32 invY = ScaleFactorReciprocal(scale_factor->y);
        f32 invZ = ScaleFactorReciprocal(scale_factor->z);

        scaleY0 *= scale_factor->y * invX;
        scaleZ0 *= scale_factor->z * invX;
        scaleX1 *= scale_factor->x * invY;
        scaleZ1 *= scale_factor->z * invY;
        scaleX2 *= scale_factor->x * invZ;
        scaleY2 *= scale_factor->y * invZ;
    }

    dst[0][0] = scaleX0 * cosY * cosZ;
    dst[1][0] = scaleX1 * cosY * sinZ;
    dst[2][0] = -scaleX2 * sinY;
    dst[0][1] = scaleY0 * (sinX * sinY * cosZ - cosX * sinZ);
    dst[1][1] = scaleY1 * (sinX * sinY * sinZ + cosX * cosZ);
    dst[2][1] = scaleY2 * sinX * cosY;
    dst[0][2] = scaleZ0 * (cosX * sinY * cosZ + sinX * sinZ);
    dst[1][2] = scaleZ1 * (cosX * sinY * sinZ - sinX * cosZ);
    dst[2][2] = scaleZ2 * cosX * cosY;

    dst[0][3] = translate->x;
    dst[1][3] = translate->y;
    dst[2][3] = translate->z;
}

void HSD_MtxEuler(MtxPtr dst, Vec* euler)
{
    f32 sinX, sinY, sinZ, cosX, cosY, cosZ;

    sinX = HSD_Sinf(euler->x);
    cosX = HSD_Cosf(euler->x);
    sinY = HSD_Sinf(euler->y);
    cosY = HSD_Cosf(euler->y);
    sinZ = HSD_Sinf(euler->z);
    cosZ = HSD_Cosf(euler->z);

    dst[0][0] = cosY * cosZ;
    dst[1][0] = cosY * sinZ;
    dst[2][0] = -sinY;
    dst[0][1] = sinX * sinY * cosZ - cosX * sinZ;
    dst[1][1] = sinX * sinY * sinZ + cosX * cosZ;
    dst[2][1] = sinX * cosY;
    dst[0][2] = cosX * sinY * cosZ + sinX * sinZ;
    dst[1][2] = cosX * sinY * sinZ - sinX * cosZ;
    dst[2][2] = cosX * cosY;
    dst[0][3] = 0.0f;
    dst[1][3] = 0.0f;
    dst[2][3] = 0.0f;
}

void HSD_MtxToScale(MtxPtr mtx, Vec* scale)
{
    static const f32 minAxisLengthSquared = 1e-10f;
    Vec xAxis;
    Vec yAxis;
    Vec zAxis;
    Vec tmp;
    f32 sqMag;
    f64 dot;
    f64 sign;
    f64 det;

    xAxis.x = mtx[0][0];
    xAxis.y = mtx[1][0];
    xAxis.z = mtx[2][0];
    sqMag = PSVECSquareMag(&xAxis);
    dot = 0.0;
    sign = -1.0;

    if (sqMag > minAxisLengthSquared) {
        sqMag = HSD_SqrtfBits(1.0f / sqMag);
        scale->x = 1.0f / sqMag;
        PSVECScale(&xAxis, &xAxis, sqMag);

        yAxis.x = mtx[0][1];
        yAxis.y = mtx[1][1];
        yAxis.z = mtx[2][1];
        PSVECScale(&xAxis, &tmp, PSVECDotProduct(&xAxis, &yAxis));
        PSVECSubtract(&yAxis, &tmp, &yAxis);
        sqMag = PSVECSquareMag(&yAxis);

        if (sqMag > minAxisLengthSquared) {
            sqMag = HSD_SqrtfBits(1.0f / sqMag);
            scale->y = 1.0f / sqMag;
            PSVECScale(&yAxis, &yAxis, sqMag);

            zAxis.x = mtx[0][2];
            zAxis.y = mtx[1][2];
            zAxis.z = mtx[2][2];
            PSVECScale(&yAxis, &tmp, PSVECDotProduct(&yAxis, &zAxis));
            PSVECSubtract(&zAxis, &tmp, &zAxis);
            PSVECScale(&xAxis, &tmp, PSVECDotProduct(&xAxis, &zAxis));
            PSVECSubtract(&zAxis, &tmp, &zAxis);
            sqMag = PSVECSquareMag(&zAxis);

            if (sqMag > minAxisLengthSquared) {
                scale->z = HSD_SqrtfBits(sqMag);
                PSVECCrossProduct(&yAxis, &zAxis, &tmp);
                dot = PSVECDotProduct(&xAxis, &tmp);
                det = sign * dot;
                if (dot < 0.0) {
                    scale->x *= -1.0;
                    scale->y *= -1.0;
                    scale->z *= -1.0;
                }
            } else {
                scale->z = 0.0f;
            }
        } else {
            scale->y = 0.0f;
            zAxis.x = mtx[0][2];
            zAxis.y = mtx[1][2];
            zAxis.z = mtx[2][2];
            PSVECScale(&xAxis, &tmp, PSVECDotProduct(&xAxis, &zAxis));
            PSVECSubtract(&zAxis, &tmp, &zAxis);
            sqMag = PSVECSquareMag(&zAxis);
            if (sqMag > minAxisLengthSquared)
                scale->z = HSD_SqrtfBits(sqMag);
            else
                scale->z = 0.0f;
        }
    } else {
        scale->x = 0.0f;
        yAxis.x = mtx[0][1];
        yAxis.y = mtx[1][1];
        yAxis.z = mtx[2][1];
        sqMag = PSVECSquareMag(&yAxis);

        if (sqMag > minAxisLengthSquared) {
            sqMag = HSD_SqrtfBits(1.0f / sqMag);
            scale->y = 1.0f / sqMag;
            PSVECScale(&yAxis, &yAxis, sqMag);
            zAxis.x = mtx[0][2];
            zAxis.y = mtx[1][2];
            zAxis.z = mtx[2][2];
            PSVECScale(&yAxis, &tmp, PSVECDotProduct(&yAxis, &zAxis));
            PSVECSubtract(&zAxis, &tmp, &zAxis);
            scale->z = VECMag(&zAxis);
        } else {
            scale->y = 0.0f;
            zAxis.x = mtx[0][2];
            zAxis.y = mtx[1][2];
            zAxis.z = mtx[2][2];
            scale->z = VECMag(&zAxis);
        }
    }
}

void HSD_MtxGetTranslation(MtxPtr mtx, Vec* translation)
{
    translation->x = mtx[0][3];
    translation->y = mtx[1][3];
    translation->z = mtx[2][3];
}

void HSD_MtxNormalize(MtxPtr src, MtxPtr dst, char axis1, char axis2)
{
    Vec xAxis;
    Vec yAxis;
    Vec zAxis;

    switch (axis1) {
    case 'x':
    case 'X':
        xAxis.x = src[0][0];
        xAxis.y = src[1][0];
        xAxis.z = src[2][0];
        PSVECNormalize(&xAxis, &xAxis);

        switch (axis2) {
        case 'z':
        case 'Z':
            zAxis.x = src[0][2];
            zAxis.y = src[1][2];
            zAxis.z = src[2][2];
            PSVECNormalize(&zAxis, &zAxis);
            PSVECCrossProduct(&zAxis, &xAxis, &yAxis);
            PSVECCrossProduct(&xAxis, &yAxis, &zAxis);
            break;
        default:
            yAxis.x = src[0][1];
            yAxis.y = src[1][1];
            yAxis.z = src[2][1];
            PSVECNormalize(&yAxis, &yAxis);
            PSVECCrossProduct(&xAxis, &yAxis, &zAxis);
            PSVECCrossProduct(&zAxis, &xAxis, &yAxis);
            break;
        }
        break;
    case 'y':
    case 'Y':
        yAxis.x = src[0][1];
        yAxis.y = src[1][1];
        yAxis.z = src[2][1];
        PSVECNormalize(&yAxis, &yAxis);

        switch (axis2) {
        case 'x':
        case 'X':
            xAxis.x = src[0][0];
            xAxis.y = src[1][0];
            xAxis.z = src[2][0];
            PSVECNormalize(&xAxis, &xAxis);
            PSVECCrossProduct(&xAxis, &yAxis, &zAxis);
            PSVECCrossProduct(&yAxis, &zAxis, &xAxis);
            break;
        default:
            zAxis.x = src[0][2];
            zAxis.y = src[1][2];
            zAxis.z = src[2][2];
            PSVECNormalize(&zAxis, &zAxis);
            PSVECCrossProduct(&yAxis, &zAxis, &xAxis);
            PSVECCrossProduct(&xAxis, &yAxis, &zAxis);
            break;
        }
        break;
    default:
        zAxis.x = src[0][2];
        zAxis.y = src[1][2];
        zAxis.z = src[2][2];
        PSVECNormalize(&zAxis, &zAxis);

        switch (axis2) {
        case 'y':
        case 'Y':
            yAxis.x = src[0][1];
            yAxis.y = src[1][1];
            yAxis.z = src[2][1];
            PSVECNormalize(&yAxis, &yAxis);
            PSVECCrossProduct(&yAxis, &zAxis, &xAxis);
            PSVECCrossProduct(&zAxis, &xAxis, &yAxis);
            break;
        default:
            xAxis.x = src[0][0];
            xAxis.y = src[1][0];
            xAxis.z = src[2][0];
            PSVECNormalize(&xAxis, &xAxis);
            PSVECCrossProduct(&zAxis, &xAxis, &yAxis);
            PSVECCrossProduct(&yAxis, &zAxis, &xAxis);
            break;
        }
        break;
    }

    dst[0][0] = xAxis.x;
    dst[1][0] = xAxis.y;
    dst[2][0] = xAxis.z;
    dst[0][1] = yAxis.x;
    dst[1][1] = yAxis.y;
    dst[2][1] = yAxis.z;
    dst[0][2] = zAxis.x;
    dst[1][2] = zAxis.y;
    dst[2][2] = zAxis.z;
    dst[0][3] = 0.0f;
    dst[1][3] = 0.0f;
    dst[2][3] = 0.0f;
}

void HSD_MtxToEuler(MtxPtr mtx, Quaternion* euler)
{
    f32 lenCol0;
    f32 lenCol1;
    f32 lenCol2;
    f32 sineY;
    f32 eulerY;

    lenCol0 = HSD_SqrtfBits(mtx[0][0] * mtx[0][0] + mtx[1][0] * mtx[1][0] + mtx[2][0] * mtx[2][0]);
    if (!(lenCol0 < MinNormalFloat[0]) &&
        !((lenCol1 = HSD_SqrtfBits(mtx[0][1] * mtx[0][1] +
                                  mtx[1][1] * mtx[1][1] +
                                  mtx[2][1] * mtx[2][1])) < MinNormalFloat[0]) &&
        !((lenCol2 = HSD_SqrtfBits(mtx[0][2] * mtx[0][2] +
                                  mtx[1][2] * mtx[1][2] +
                                  mtx[2][2] * mtx[2][2])) < MinNormalFloat[0])) {

        sineY = -mtx[2][0] / lenCol0;
        if (sineY >= 1.0f)
            eulerY = HSD_PI_F / 2.0f;
        else if (sineY <= -1.0f)
            eulerY = -HSD_PI_F / 2.0f;
        else
            eulerY = asin(sineY);
        euler->y = eulerY;

        if (HSD_Cosf(euler->y) >= MinNormalFloat[0]) {
            euler->x = HSD_Atan2(mtx[2][1] / lenCol1, mtx[2][2] / lenCol2);
            euler->z = HSD_Atan2(mtx[1][0], mtx[0][0]);
        } else {
            euler->x = HSD_Atan2(mtx[0][1], mtx[1][1]);
            euler->z = 0.0f;
        }
    } else {
        euler->x = 0.0f;
        euler->y = 0.0f;
        euler->z = 0.0f;
    }
}

u32 HSD_MtxInverseConcat(Mtx inverse, Mtx src, Mtx dst)
{
    Mtx inv;
    Mtx tmp;
    f32 det;

    det = inverse[2][2] * (inverse[0][0] * inverse[1][1]) + inverse[2][0] * (inverse[0][1] * inverse[1][2])
        + inverse[2][1] * (inverse[0][2] * inverse[1][0])
        - inverse[0][2] * (inverse[2][0] * inverse[1][1])
        - inverse[2][2] * (inverse[1][0] * inverse[0][1])
        - inverse[1][2] * (inverse[0][0] * inverse[2][1]);
    if (0.0f == det) {
        return 0;
    }
    det = 1.0f / det;

    inv[0][0] = (inverse[1][1] * inverse[2][2] - inverse[2][1] * inverse[1][2]) * det;
    inv[0][1] = -(inverse[0][1] * inverse[2][2] - inverse[2][1] * inverse[0][2]) * det;
    inv[0][2] = det * (inverse[0][1] * inverse[1][2] - inverse[1][1] * inverse[0][2]);
    inv[1][0] = -(inverse[1][0] * inverse[2][2] - inverse[2][0] * inverse[1][2]) * det;
    inv[1][1] = (inverse[0][0] * inverse[2][2] - inverse[2][0] * inverse[0][2]) * det;
    inv[1][2] = -(inverse[0][0] * inverse[1][2] - inverse[1][0] * inverse[0][2]) * det;
    inv[2][0] = (inverse[1][0] * inverse[2][1] - inverse[2][0] * inverse[1][1]) * det;
    inv[2][1] = -(inverse[0][0] * inverse[2][1] - inverse[2][0] * inverse[0][1]) * det;
    inv[2][2] = (inverse[0][0] * inverse[1][1] - inverse[1][0] * inverse[0][1]) * det;

    inv[0][3] = -inv[0][0] * inverse[0][3] - inv[0][1] * inverse[1][3] - inv[0][2] * inverse[2][3];
    inv[1][3] = -inv[1][0] * inverse[0][3] - inv[1][1] * inverse[1][3] - inv[1][2] * inverse[2][3];
    inv[2][3] = -inv[2][0] * inverse[0][3] - inv[2][1] * inverse[1][3] - inv[2][2] * inverse[2][3];

    if (inverse == dst || src == dst) {
        tmp[0][0] = inv[0][0] * src[0][0] + inv[0][1] * src[1][0] + inv[0][2] * src[2][0];
        tmp[0][1] = inv[0][0] * src[0][1] + inv[0][1] * src[1][1] + inv[0][2] * src[2][1];
        tmp[0][2] = inv[0][0] * src[0][2] + inv[0][1] * src[1][2] + inv[0][2] * src[2][2];
        tmp[0][3] = inv[0][0] * src[0][3] + inv[0][1] * src[1][3] + inv[0][2] * src[2][3] + inv[0][3];
        tmp[1][0] = inv[1][0] * src[0][0] + inv[1][1] * src[1][0] + inv[1][2] * src[2][0];
        tmp[1][1] = inv[1][0] * src[0][1] + inv[1][1] * src[1][1] + inv[1][2] * src[2][1];
        tmp[1][2] = inv[1][0] * src[0][2] + inv[1][1] * src[1][2] + inv[1][2] * src[2][2];
        tmp[1][3] = inv[1][0] * src[0][3] + inv[1][1] * src[1][3] + inv[1][2] * src[2][3] + inv[1][3];
        tmp[2][0] = inv[2][0] * src[0][0] + inv[2][1] * src[1][0] + inv[2][2] * src[2][0];
        tmp[2][1] = inv[2][0] * src[0][1] + inv[2][1] * src[1][1] + inv[2][2] * src[2][1];
        tmp[2][2] = inv[2][0] * src[0][2] + inv[2][1] * src[1][2] + inv[2][2] * src[2][2];
        tmp[2][3] = inv[2][0] * src[0][3] + inv[2][1] * src[1][3] + inv[2][2] * src[2][3] + inv[2][3];
        PSMTXCopy(tmp, dst);
    } else {
        dst[0][0] = inv[0][0] * src[0][0] + inv[0][1] * src[1][0] + inv[0][2] * src[2][0];
        dst[0][1] = inv[0][0] * src[0][1] + inv[0][1] * src[1][1] + inv[0][2] * src[2][1];
        dst[0][2] = inv[0][0] * src[0][2] + inv[0][1] * src[1][2] + inv[0][2] * src[2][2];
        dst[0][3] = inv[0][0] * src[0][3] + inv[0][1] * src[1][3] + inv[0][2] * src[2][3] + inv[0][3];
        dst[1][0] = inv[1][0] * src[0][0] + inv[1][1] * src[1][0] + inv[1][2] * src[2][0];
        dst[1][1] = inv[1][0] * src[0][1] + inv[1][1] * src[1][1] + inv[1][2] * src[2][1];
        dst[1][2] = inv[1][0] * src[0][2] + inv[1][1] * src[1][2] + inv[1][2] * src[2][2];
        dst[1][3] = inv[1][0] * src[0][3] + inv[1][1] * src[1][3] + inv[1][2] * src[2][3] + inv[1][3];
        dst[2][0] = inv[2][0] * src[0][0] + inv[2][1] * src[1][0] + inv[2][2] * src[2][0];
        dst[2][1] = inv[2][0] * src[0][1] + inv[2][1] * src[1][1] + inv[2][2] * src[2][1];
        dst[2][2] = inv[2][0] * src[0][2] + inv[2][1] * src[1][2] + inv[2][2] * src[2][2];
        dst[2][3] = inv[2][0] * src[0][3] + inv[2][1] * src[1][3] + inv[2][2] * src[2][3] + inv[2][3];
    }
    return 1;
}
