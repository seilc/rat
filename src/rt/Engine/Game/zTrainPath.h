#ifndef ZTRAINPATH_H
#define ZTRAINPATH_H

#include "xBase.h"
#include "xDynAsset.h"
#include "zTrainPathJunctionAsset.h"
#include "xSplineAsset.h"

class zTrainPathJunction : public xBase
{
    zTrainPathJunctionAsset* junct_asset;
    xNurbs* in_spline;
    xNurbs* out1_spline;
    xNurbs* out2_spline;
    bool use_out1;
    zTrainPathJunction* next;

    static zTrainPathJunction* all_junctions;

public:
    static void InitDone();
    static zTrainPathJunction* GetPathEnd(xNurbs* curve, bool along_increasing_u);
    void GetCurrentOut(xNurbs*& out_curve, bool& travel_increasing_u);
};

#endif
