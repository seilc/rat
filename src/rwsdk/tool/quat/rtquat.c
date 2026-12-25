#include "rtquat.h"
#include "rpdbgerr.h"

#ifdef RWDEBUG
// GUESSED NAME
#define RWMATRIXVALIDATE_L(_line, _matrix)                                                                          \
    MACRO_START                                                                                                     \
    {                                                                                                               \
        RwMatrixTolerance tolerance;                                                                                \
                                                                                                                    \
        RwEngineGetMatrixTolerances(&tolerance);                                                                    \
        RWASSERT_L(_line, (_matrix) && (tolerance.Normal >= _rwMatrixNormalError((_matrix))));                      \
        RWASSERT_L(_line, (_matrix) && (tolerance.Orthogonal >= _rwMatrixOrthogonalError((_matrix))));              \
        RWASSERT_L(_line, (_matrix) && ((((RwReal)1) - tolerance.Identity) <= _rwMatrixDeterminant((_matrix))));    \
    }                                                                                                               \
    MACRO_STOP
#else
#define RWMATRIXVALIDATE_L(_line, _matrix) // GUESSED NAME
#endif

#define RWMATRIXVALIDATE(_matrix) RWMATRIXVALIDATE_L(__LINE__, _matrix) // GUESSED NAME

typedef RtQuat* (*rwQuatFromMatrixFunc)(RtQuat* qpQuat, const RwMatrix* mpMatrix); // GUESSED NAME

static RtQuat* QuatFromPositiveDiagMatrix(RtQuat* qpQuat, const RwMatrix* mpMatrix, RwReal nTrace)
{
    RwReal root;

    RWFUNCTION("QuatFromPositiveDiagMatrix");

    root = nTrace + ((RwReal)1);
    rwSqrt(&root, root);
    qpQuat->real = root * ((RwReal)0.5);
    root = ((RwReal)0.5) / root;
    qpQuat->imag.x = (mpMatrix->up.z - mpMatrix->at.y) * root;
    qpQuat->imag.y = (mpMatrix->at.x - mpMatrix->right.z) * root;
    qpQuat->imag.z = (mpMatrix->right.y - mpMatrix->up.x) * root;

    RWRETURN(qpQuat);
}

static RtQuat* QuatFromXDiagDomMatrix(RtQuat* qpQuat, const RwMatrix* mpMatrix)
{
    RwReal root;

    RWFUNCTION("QuatFromXDiagDomMatrix");

    root = (mpMatrix->right.x - (mpMatrix->up.y + mpMatrix->at.z)) + ((RwReal)1);
    rwSqrt(&root, root);
    qpQuat->imag.x = root * ((RwReal)0.5);
    root = ((RwReal)0.5) / root;
    qpQuat->real = (mpMatrix->up.z - mpMatrix->at.y) * root;
    qpQuat->imag.y = (mpMatrix->up.x + mpMatrix->right.y) * root;
    qpQuat->imag.z = (mpMatrix->at.x + mpMatrix->right.z) * root;

    RWRETURN(qpQuat);
}

static RtQuat* QuatFromYDiagDomMatrix(RtQuat* qpQuat, const RwMatrix* mpMatrix)
{
    RwReal root;

    RWFUNCTION("QuatFromYDiagDomMatrix");

    root = (mpMatrix->up.y - (mpMatrix->at.z + mpMatrix->right.x)) + ((RwReal)1);
    rwSqrt(&root, root);
    qpQuat->imag.y = root * ((RwReal)0.5);
    root = ((RwReal)0.5) / root;
    qpQuat->real = (mpMatrix->at.x - mpMatrix->right.z) * root;
    qpQuat->imag.z = (mpMatrix->at.y + mpMatrix->up.z) * root;
    qpQuat->imag.x = (mpMatrix->up.x + mpMatrix->right.y) * root;

    RWRETURN(qpQuat);
}

static RtQuat* QuatFromZDiagDomMatrix(RtQuat* qpQuat, const RwMatrix* mpMatrix)
{
    RwReal root;

    RWFUNCTION("QuatFromZDiagDomMatrix");

    root = (mpMatrix->at.z - (mpMatrix->right.x + mpMatrix->up.y)) + ((RwReal)1);
    rwSqrt(&root, root);
    qpQuat->imag.z = root * ((RwReal)0.5);
    root = ((RwReal)0.5) / root;
    qpQuat->real = (mpMatrix->right.y - mpMatrix->up.x) * root;
    qpQuat->imag.x = (mpMatrix->at.x + mpMatrix->right.z) * root;
    qpQuat->imag.y = (mpMatrix->at.y + mpMatrix->up.z) * root;

    RWRETURN(qpQuat);
}

RwBool RtQuatConvertFromMatrix(RtQuat* const qpQuat, const RwMatrix* const mpMatrix)
{
    RwBool result;

    RWFUNCTION("RtQuatConvertFromMatrix");
    RWASSERT(qpQuat);
    RWASSERT(mpMatrix);

    RWASSERT(mpMatrix);
    RWMATRIXVALIDATE(mpMatrix);

    result = (qpQuat && mpMatrix);
    if (result)
    {
        const RwReal nTrace = mpMatrix->right.x + mpMatrix->up.y + mpMatrix->at.z;

        if (nTrace > ((RwReal)0))
        {
            QuatFromPositiveDiagMatrix(qpQuat, mpMatrix, nTrace);
        }
        else
        {
            rwQuatFromMatrixFunc fromMatrix;

            fromMatrix = (mpMatrix->right.x > mpMatrix->up.y)
                ? ((mpMatrix->right.x > mpMatrix->at.z) ? QuatFromXDiagDomMatrix : QuatFromZDiagDomMatrix)
                : ((mpMatrix->up.y > mpMatrix->at.z) ? QuatFromYDiagDomMatrix : QuatFromZDiagDomMatrix);
            fromMatrix(qpQuat, mpMatrix);
        }
    }

    RWRETURN(result);
}

static void QuatRotate(RtQuat* quat, const RwV3d* axis, RwReal angle)
{
    const RwReal halfAngle = angle * ((RwReal)0.5);
    const RwReal theta = halfAngle * (rwPI / ((RwReal)180));
    const RwReal sinTheta = (RwReal)RwSin(theta);
    const RwReal cosTheta = (RwReal)RwCos(theta);

    RWFUNCTION("QuatRotate");

    quat->real = cosTheta;
    RwV3dNormalize(&quat->imag, axis);
    RwV3dScale(&quat->imag, &quat->imag, sinTheta);

    RWRETURNVOID();
}

RtQuat* RtQuatRotate(RtQuat* quat, const RwV3d* axis, RwReal angle, RwOpCombineType combineOp)
{
    RWFUNCTION("RtQuatRotate");
    RWASSERT(quat);
    RWASSERT(axis);

    if (quat && axis)
    {
        switch (combineOp)
        {
            case rwCOMBINEREPLACE:
            {
                QuatRotate(quat, axis, angle);
                break;
            }

            case rwCOMBINEPRECONCAT:
            {
                RtQuat qLocal, qRotate;

                RtQuatAssign(&qLocal, quat);
                QuatRotate(&qRotate, axis, angle);
                RtQuatMultiply(quat, &qLocal, &qRotate);
                break;
            }

            case rwCOMBINEPOSTCONCAT:
            {
                RtQuat qLocal, qRotate;

                RtQuatAssign(&qLocal, quat);
                QuatRotate(&qRotate, axis, angle);
                RtQuatMultiply(quat, &qRotate, &qLocal);
                break;
            }

            default:
            {
                RWERROR((E_RW_BADPARAM, "Invalid combination type"));
                RWRETURN((RtQuat*)NULL);
            }
        }

        RWRETURN(quat);
    }

    RWERROR((E_RW_NULLP));
    RWRETURN((RtQuat*)NULL);
}

const RtQuat* RtQuatQueryRotate(const RtQuat* quat, RwV3d* unitAxis, RwReal* angle)
{
    RWFUNCTION("RtQuatQueryRotate");

    if (quat && unitAxis && angle)
    {
        RwReal len2, len, recip, theta;

        len2 = RwV3dDotProduct(&quat->imag, &quat->imag);
        rwSqrt(&len, len2);

        if (len > ((RwReal)0))
        {
            recip = ((RwReal)1) / len;
        }
        else
        {
            recip = (RwReal)0;
        }

        theta = (RwReal)RwATan2(len, quat->real);

        if (theta > rwPIOVER2)
        {
            RwReal negRecip;

            negRecip = -recip;
            RwV3dScale(unitAxis, &quat->imag, negRecip);
            *angle = (rwPI - theta) * (((RwReal)360) / rwPI);
            RWRETURN(quat);
        }

        RwV3dScale(unitAxis, &quat->imag, recip);
        *angle = theta * (((RwReal)360) / rwPI);
        RWRETURN(quat);
    }

    RWERROR((E_RW_NULLP));
    RWRETURN((const RtQuat*)NULL);
}

RwV3d* RtQuatTransformVectors(RwV3d* vectorsOut, const RwV3d* vectorsIn, const RwInt32 numPoints, const RtQuat* quat)
{
    RwReal scale;
    RwV3d imag2, wimag2;
    RwInt32 i;
    RwV3d* out = vectorsOut;
    const RwV3d* in = vectorsIn;

    RWFUNCTION("RtQuatTransformVectors");
    RWASSERT(vectorsOut);
    RWASSERT(vectorsIn);
    RWASSERT(quat);

    scale = (quat->real * quat->real) - RwV3dDotProduct(&quat->imag, &quat->imag);
    RwV3dAdd(&imag2, &quat->imag, &quat->imag);
    RwV3dScale(&wimag2, &imag2, quat->real);

    for (i = 0; i < numPoints; i++)
    {
        RwReal dot;
        RwV3d cross;

        dot = RwV3dDotProduct(&imag2, in);
        RwV3dCrossProduct(&cross, &wimag2, in);
        RwV3dAssign(out, &cross);
        RwV3dIncrementScaled(out, &quat->imag, dot);
        RwV3dIncrementScaled(out, in, scale);
        out++;
        in++;
    }

    RWRETURN(vectorsOut);
}

RwReal RtQuatModulus(RtQuat* q)
{
    RwReal result;

    RWFUNCTION("RtQuatModulus");
    RWASSERT(NULL != q);

    RtQuatModulusMacro(result, q);

    RWRETURN(result);
}

#if (defined(RWDEBUG) || defined(RWSUPPRESSINLINE))
void RtQuatInit(RtQuat* result, RwReal x, RwReal y, RwReal z, RwReal w)
{
    RWFUNCTION("RtQuatInit");
    RWASSERT(NULL != result);

    RtQuatInitMacro(result, x, y, z, w);

    RWRETURNVOID();
}

void RtQuatAssign(RtQuat* to, RtQuat* from)
{
    RWFUNCTION("RtQuatAssign");
    RWASSERT_L(581, NULL != to);
    RWASSERT_L(582, NULL != from);

    RtQuatAssignMacro(to, from);

    RWRETURNVOID();
}

void RtQuatAdd(RtQuat* result, RtQuat* q1, RtQuat* q2)
{
    RWFUNCTION("RtQuatAdd");
    RWASSERT(NULL != result);
    RWASSERT(NULL != q1);
    RWASSERT(NULL != q2);

    RtQuatAddMacro(result, q1, q2);

    RWRETURNVOID();
}

void RtQuatIncrementRealPart(RtQuat* result, RwReal s, RtQuat* q)
{
    RWFUNCTION("RtQuatIncrementRealPart");
    RWASSERT(NULL != result);
    RWASSERT(NULL != q);

    RtQuatIncrementRealPartMacro(result, s, q);

    RWRETURNVOID();
}

void RtQuatDecrementRealPart(RtQuat* result, RwReal s, RtQuat* q)
{
    RWFUNCTION("RtQuatDecrementRealPart");
    RWASSERT(NULL != result);
    RWASSERT(NULL != q);

    RtQuatDecrementRealPartMacro(result, s, q);

    RWRETURNVOID();
}

void RtQuatIncrement(RtQuat* result, RtQuat* dq)
{
    RWFUNCTION("RtQuatIncrement");
    RWASSERT(NULL != result);
    RWASSERT(NULL != dq);

    RtQuatIncrementMacro(result, dq);

    RWRETURNVOID();
}

void RtQuatSub(RtQuat* result, RtQuat* q1, RtQuat* q2)
{
    RWFUNCTION("RtQuatSub");
    RWASSERT(NULL != result);
    RWASSERT(NULL != q1);
    RWASSERT(NULL != q2);

    RtQuatSubMacro(result, q1, q2);

    RWRETURNVOID();
}

void RtQuatNegate(RtQuat* result, RtQuat* q)
{
    RWFUNCTION("RtQuatNegate");
    RWASSERT_L(716, NULL != result);
    RWASSERT_L(717, NULL != q);

    RtQuatNegateMacro(result, q);

    RWRETURNVOID();
}

void RtQuatConjugate(RtQuat* result, RtQuat* q)
{
    RWFUNCTION("RtQuatConjugate");
    RWASSERT(NULL != result);
    RWASSERT(NULL != q);

    RtQuatConjugateMacro(result, q);

    RWRETURNVOID();
}

void RtQuatScale(RtQuat* result, RtQuat* q, RwReal scale)
{
    RWFUNCTION("RtQuatScale");
    RWASSERT_L(759, NULL != result);
    RWASSERT_L(760, NULL != q);

    RtQuatScaleMacro(result, q, scale);

    RWRETURNVOID();
}

RwReal RtQuatModulusSquared(RtQuat* q)
{
    RwReal result;

    RWFUNCTION("RtQuatModulusSquared");
    RWASSERT(NULL != q);

    result = RtQuatModulusSquaredMacro(q);

    RWRETURN(result);
}

void RtQuatMultiply(RtQuat* result, RtQuat* q1, RtQuat* q2)
{
    RWFUNCTION("RtQuatMultiply");
    RWASSERT_L(806, NULL != result);
    RWASSERT_L(807, NULL != q1);
    RWASSERT_L(808, NULL != q2);

    RtQuatMultiplyMacro(result, q1, q2);

    RWRETURNVOID();
}

void RtQuatReciprocal(RtQuat* result, RtQuat* q)
{
    RWFUNCTION("RtQuatReciprocal");
    RWASSERT_L(828, NULL != result);
    RWASSERT_L(829, NULL != q);

    RtQuatReciprocalMacro(result, q);

    RWRETURNVOID();
}

void RtQuatSquare(RtQuat* result, RtQuat* q)
{
    RWFUNCTION("RtQuatSquare");
    RWASSERT(NULL != result);
    RWASSERT(NULL != q);

    RtQuatSquareMacro(result, q);

    RWRETURNVOID();
}

void RtQuatSquareRoot(RtQuat* result, RtQuat* q)
{
    RWFUNCTION("RtQuatSquareRoot");
    RWASSERT(NULL != result);
    RWASSERT(NULL != q);

    RtQuatSquareRootMacro(result, q);

    RWRETURNVOID();
}

void RtQuatLog(RtQuat* result, RtQuat* q)
{
    RWFUNCTION("RtQuatLog");
    RWASSERT(NULL != result);
    RWASSERT(NULL != q);

    if (result && q)
    {
        RtQuatLogMacro(result, q);
    }
    else
    {
        result = (RtQuat*)NULL;
        RWERROR((E_RW_NULLP));
    }

    RWRETURNVOID();
}

void RtQuatExp(RtQuat* result, RtQuat* q)
{
    RWFUNCTION("RtQuatExp");
    RWASSERT(NULL != result);
    RWASSERT(NULL != q);

    if (result && q)
    {
        RtQuatExpMacro(result, q);
    }
    else
    {
        result = (RtQuat*)NULL;
        RWERROR((E_RW_NULLP));
    }

    RWRETURNVOID();
}

void RtQuatPow(RtQuat* result, RtQuat* q, RwReal e)
{
    RWFUNCTION("RtQuatPow");
    RWASSERT(NULL != result);
    RWASSERT(NULL != q);

    if (result && q)
    {
        RtQuatPowMacro(result, q, e);
    }
    else
    {
        result = (RtQuat*)NULL;
        RWERROR((E_RW_NULLP));
    }

    RWRETURNVOID();
}

void RtQuatUnitLog(RtQuat* result, RtQuat* q)
{
    RWFUNCTION("RtQuatUnitLog");
    RWASSERT(NULL != result);
    RWASSERT(NULL != q);

    if (result && q)
    {
        RtQuatUnitLogMacro(result, q);
    }
    else
    {
        result = (RtQuat*)NULL;
        RWERROR((E_RW_NULLP));
    }

    RWRETURNVOID();
}

void RtQuatUnitExp(RtQuat* result, RtQuat* q)
{
    RWFUNCTION("RtQuatUnitExp");
    RWASSERT(NULL != result);
    RWASSERT(NULL != q);

    if (result && q)
    {
        RtQuatUnitExpMacro(result, q);
    }
    else
    {
        result = (RtQuat*)NULL;
        RWERROR((E_RW_NULLP));
    }

    RWRETURNVOID();
}

void RtQuatUnitPow(RtQuat* result, RtQuat* q, RwReal e)
{
    RWFUNCTION("RtQuatUnitPow");
    RWASSERT(NULL != result);
    RWASSERT(NULL != q);

    if (result && q)
    {
        RtQuatUnitPowMacro(result, q, e);
    }
    else
    {
        result = (RtQuat*)NULL;
        RWERROR((E_RW_NULLP));
    }

    RWRETURNVOID();
}

void RtQuatConvertToMatrix(const RtQuat* const qpQuat, RwMatrix* const mpMatrix)
{
    RWFUNCTION("RtQuatConvertToMatrix");

    RWASSERT(qpQuat);
    RWASSERT(mpMatrix);

    RtQuatConvertToMatrixMacro(qpQuat, mpMatrix);

    RWRETURNVOID();
}

void RtQuatUnitConvertToMatrix(const RtQuat* const qpQuat, RwMatrix* const mpMatrix)
{
    RWFUNCTION("RtQuatUnitConvertToMatrix");

    RWASSERT_L(1113, qpQuat);
    RWASSERT_L(1114, mpMatrix);

    RtQuatUnitConvertToMatrixMacro(qpQuat, mpMatrix);

    RWMATRIXVALIDATE_L(1118, mpMatrix);

    RWRETURNVOID();
}
#endif
