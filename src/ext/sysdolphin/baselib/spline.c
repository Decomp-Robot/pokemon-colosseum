#include <sysdolphin/baselib/math.h>
#include <sysdolphin/baselib/spline.h>

typedef enum _HSD_SplineType {
    HSD_SPLINE_LINEAR,
    HSD_SPLINE_BEZIER,
    HSD_SPLINE_BSPLINE,
    HSD_SPLINE_CARDINAL
} HSD_SplineType;

static const s32 HSD_SPLINE_POLY_COEFFICIENTS = 5;

struct _HSD_Spline {
    u8 type;
    s16 numKnots;
    f32 tension;
    Vec* cv;
    f32 totalLength;
    f32* arcLengthFractions;
    f32 (*segPoly)[HSD_SPLINE_POLY_COEFFICIENTS];
};

static f32 splArcLengthGetParameter(HSD_Spline* spline, f32 arcFraction);
static f32 splArcLength(const f32 coeffs[HSD_SPLINE_POLY_COEFFICIENTS], f32 start, f32 end);
static void splGetSplinePoint(Vec* pos, HSD_Spline* spline, f32 u);

void HSD_SplineEvaluate(Vec* pos, HSD_Spline* spline, f32 arcFraction)
{
    splGetSplinePoint(pos, spline, splArcLengthGetParameter(spline, arcFraction));
}

#define ABS(x) ((x) < 0.0f ? -(x) : (x))

static f32 splArcLengthGetParameter(HSD_Spline* spline, f32 arcFraction)
{
    const f32 tolerance = 0.00001f;
    s32 segment = 0;
    f32 start = 0.0f;
    f32 end = 1.0f;
    f32 u;

    if (arcFraction <= 0.0f) {
        return 0.0f;
    }
    if (arcFraction >= 1.0f) {
        return 1.0f;
    }
    while (spline->arcLengthFractions[segment + 1] < arcFraction) {
        ++segment;
    }

    switch (spline->type) {
    case HSD_SPLINE_LINEAR:
        u = (arcFraction - spline->arcLengthFractions[segment]) /
            (spline->arcLengthFractions[segment + 1] - spline->arcLengthFractions[segment]);
        break;
    case HSD_SPLINE_BEZIER:
    case HSD_SPLINE_BSPLINE:
    case HSD_SPLINE_CARDINAL: {
        f32 remainingLength = spline->totalLength *
                              (arcFraction - spline->arcLengthFractions[segment]);

        while (ABS(start - end) >= tolerance) {
            f32 partialLength;

            u = (start + end) / 2.0f;
            partialLength = splArcLength(spline->segPoly[segment], start, u);
            if (remainingLength < tolerance + partialLength) {
                end = u;
            } else {
                start = u;
                remainingLength -= partialLength;
            }
        }
        break;
    }
    }
    return (u + segment) / (spline->numKnots - 1.0f);
}

static inline f32 splArcIntegrand(const f32 coeffs[HSD_SPLINE_POLY_COEFFICIENTS], f32 t)
{
    const f32 roundoffFloor = -0.001f;
    f32 t2 = t * t;
    f32 t3 = t2 * t;
    f32 t4 = t3 * t;
    f32 speedSquared = coeffs[0] * t4 + coeffs[1] * t3 + coeffs[2] * t2 +
                       coeffs[3] * t + coeffs[4];

    if (speedSquared < 0.0f && speedSquared > roundoffFloor) {
        speedSquared = 0.0f;
    }
    return HSD_SqrtfBits(speedSquared);
}

static f32 splArcLength(const f32 coeffs[HSD_SPLINE_POLY_COEFFICIENTS], f32 start, f32 end)
{
    const s32 subintervals = 8;
    const s32 firstInteriorSample = 2;
    f32 step = (end - start) / subintervals;
    f32 t = start + step;
    f32 sum = 0.0f;
    s32 sampleNumber;

    for (sampleNumber = firstInteriorSample; sampleNumber <= subintervals; ++sampleNumber) {
        if (!(sampleNumber & 1)) {
            sum += 4.0f * splArcIntegrand(coeffs, t);
        } else {
            sum += 2.0f * splArcIntegrand(coeffs, t);
        }
        t += step;
    }
    return (sum + splArcIntegrand(coeffs, start) +
            splArcIntegrand(coeffs, end)) * step / 3.0f;
}

static inline f32 splGetTension(const HSD_Spline* spline)
{
    return spline->tension;
}

static inline void splGetCardinalPoint(Vec* pos, const Vec* cp, f32 tension, f32 u)
{
    f32 u2 = u * u;
    f32 u3 = u2 * u;
    f32 w0 = tension * (-u3 + 2.0f * u2 - u);
    f32 w1 = (2.0f - tension) * u3 + (tension - 3.0f) * u2 + 1.0f;
    f32 w2 = (tension - 2.0f) * u3 + (3.0f - 2.0f * tension) * u2 + tension * u;
    f32 w3 = tension * (u3 - u2);

    pos->x = cp[0].x * w0 + cp[1].x * w1 + cp[2].x * w2 + cp[3].x * w3;
    pos->y = cp[0].y * w0 + cp[1].y * w1 + cp[2].y * w2 + cp[3].y * w3;
    pos->z = cp[0].z * w0 + cp[1].z * w1 + cp[2].z * w2 + cp[3].z * w3;
}

static inline void splGetBSplinePoint(Vec* pos, const Vec* cp, f32 u)
{
    f32 u2 = u * u;
    f32 u3 = u2 * u;
    f32 v = 1.0f - u;
    f32 sixth = 1.0f / 6.0f;
    f32 w0 = sixth * v * v * v;
    f32 w1 = sixth * (3.0f * u3 - 6.0f * u2 + 4.0f);
    f32 w2 = sixth * (3.0f * (-u3 + u2 + u) + 1.0f);
    f32 w3 = sixth * u3;

    pos->x = cp[0].x * w0 + cp[1].x * w1 + cp[2].x * w2 + cp[3].x * w3;
    pos->y = cp[0].y * w0 + cp[1].y * w1 + cp[2].y * w2 + cp[3].y * w3;
    pos->z = cp[0].z * w0 + cp[1].z * w1 + cp[2].z * w2 + cp[3].z * w3;
}

static inline void splGetBezierPoint(Vec* pos, const Vec* cp, f32 u)
{
    f32 v = 1.0f - u;
    f32 u2 = u * u;
    f32 v2 = v * v;
    f32 w0 = v2 * v;
    f32 w1 = 3.0f * u * v2;
    f32 w2 = 3.0f * u2 * v;
    f32 w3 = u2 * u;

    pos->x = cp[0].x * w0 + cp[1].x * w1 + cp[2].x * w2 + cp[3].x * w3;
    pos->y = cp[0].y * w0 + cp[1].y * w1 + cp[2].y * w2 + cp[3].y * w3;
    pos->z = cp[0].z * w0 + cp[1].z * w1 + cp[2].z * w2 + cp[3].z * w3;
}

static void splGetSplinePoint(Vec* pos, HSD_Spline* spline, f32 u)
{
    const s32 bezierStride = 3;
    const Vec* cp;
    s16 segment;

    if (u < 0.0f || u > 1.0f) {
        return;
    }
    if (u < 1.0f) {
        u *= spline->numKnots - 1;
        segment = u;
        u -= segment;
        switch (spline->type) {
        case HSD_SPLINE_LINEAR:
            cp = &spline->cv[segment];
            pos->x = u * (cp[1].x - cp[0].x) + cp[0].x;
            pos->y = u * (cp[1].y - cp[0].y) + cp[0].y;
            pos->z = u * (cp[1].z - cp[0].z) + cp[0].z;
            break;
        case HSD_SPLINE_BEZIER:
            splGetBezierPoint(pos, &spline->cv[segment * bezierStride], u);
            break;
        case HSD_SPLINE_BSPLINE:
            splGetBSplinePoint(pos, &spline->cv[segment], u);
            break;
        case HSD_SPLINE_CARDINAL:
            splGetCardinalPoint(pos, &spline->cv[segment], splGetTension(spline), u);
            break;
        }
    } else {
        segment = spline->numKnots - 1;
        switch (spline->type) {
        case HSD_SPLINE_LINEAR:
            cp = spline->cv + segment;
            *pos = *cp;
            break;
        case HSD_SPLINE_BEZIER:
            cp = spline->cv + segment * bezierStride;
            *pos = *cp;
            break;
        case HSD_SPLINE_BSPLINE:
            splGetBSplinePoint(pos, spline->cv + segment - 1, 1.0f);
            break;
        case HSD_SPLINE_CARDINAL:
            cp = spline->cv + segment + 1;
            *pos = *cp;
            break;
        }
    }
}

f32 HSD_SplineEval(f32 invDuration, f32 time, f32 p0, f32 p1, f32 d0, f32 d1)
{
    f32 threeNormalizedSquare;
    f32 twiceNormalizedCube;
    f32 timeCubeOverDurationSq;
    f32 timeSqOverDuration;
    f32 invDurationSquared;
    f32 timeSquared;

    timeSquared = time * time;
    invDurationSquared = invDuration * invDuration;
    timeSqOverDuration = timeSquared * invDuration;
    timeCubeOverDurationSq = invDurationSquared * (timeSquared * time);
    twiceNormalizedCube = 2.0f * timeCubeOverDurationSq * invDuration;
    threeNormalizedSquare = 3.0f * timeSquared * invDurationSquared;

    return p0 * (twiceNormalizedCube - threeNormalizedSquare + 1.0f) +
           p1 * (-twiceNormalizedCube + threeNormalizedSquare) +
           d0 * (timeCubeOverDurationSq - timeSqOverDuration - timeSqOverDuration + time) +
           d1 * (timeCubeOverDurationSq - timeSqOverDuration);
}
