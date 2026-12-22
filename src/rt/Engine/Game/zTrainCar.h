#ifndef ZTRAINCAR_H
#define ZTRAINCAR_H

#include "xEnt.h"
#include "zTrainCarAsset.h"

namespace zNPC {
class navigation_mesh_driven;
}

struct zDestructible;
class zFollowPath;
class zPathWalker;

void IntersectLineWithCircle(const xVec3& line_origin, const xVec3& line_dir, const xVec3& circle_center,
                             F32 circle_radius_squ, xVec3& intersection, F32& line_dist); // UNUSED

class zTrainCar : public xEnt
{
    class front_car_data;

    front_car_data* front_car;
    zTrainCarAsset* train_asset;
    zTrainCar* parent_car;
    zTrainCar* child_car;
    xVec3 front_axle_pos;
    xVec3 rear_axle_pos;
    bool have_positions;
    zTrainCar* global_car_list_next;
    zDestructible* destructible;
    F32 cur_pos_curviness;
    F32 leftover_sparks[4];
    zNPC::navigation_mesh_driven* driven_nav_mesh;

public:
    static zPathWalker* walker;
    static zTrainCar* first_train_car;
    static S32 spark_particle_batch_id;

    static void Init(xBase& data, xDynAsset& asset, size_t asset_size); // UNUSED
    void Init(zTrainCarAsset* asset); // UNUSED
    void Setup(); // UNUSED
    static void Event(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget,
                      U32 toParamWidgetID); // UNUSED
    void Event(xBase* from, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID); // UNUSED
    static void MapCarPointers(); // UNUSED
    static void Update(xEnt* ent, xScene* scene, F32 dt); // UNUSED
    void Update(xScene* scene, F32 dt); // UNUSED
    void Save(xSerial* s); // UNUSED
    static void Move(xEnt* _this, xScene* scene, F32 dt, xEntFrame* frame); // UNUSED
    void Move(xScene* scene, F32 dt, xEntFrame* frame); // UNUSED
    void MoveAsFront(xScene*, F32 dt, xEntFrame* frame); // UNUSED
    void MoveFollowParent(xScene*, F32 dt, xEntFrame* frame); // UNUSED
    void PositionCar(const xVec3& front_axle, const xVec3& rear_axle); // UNUSED
    void FrontCarUpdateFrontAxle(F32 dt, xVec3& front_axle_pos); // UNUSED
    bool FrontCarJumpCurve(xVec3& front_axle_pos, bool going_increasing_u_old); // UNUSED
    void ChangeSpeed(F32 new_speed, F32 speedup_time); // UNUSED
    zTrainCar* GetLeadCar(); // UNUSED
    void Detach(); // UNUSED
    void Explode(); // UNUSED
    static void InitParticles(); // UNUSED
    void UpdateSparks(F32, const xVec3&, const xVec3&, const xVec3&, F32, F32&, F32); // UNUSED
    void ComputeCurviness(const xVec3& center_point_on_track); // UNUSED
    static void Reset(); // UNUSED
};

#endif
