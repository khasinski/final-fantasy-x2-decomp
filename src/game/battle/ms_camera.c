/* tu_177 0x1a56f8-0x1ac0b8: low; ~Ms (config/tu_map.tsv) */
/* The camera module of field and battle: three cameras with four priority slots each, and three screen windows. Every
 * frame the main loop in sg_main.c calls it to move the position and look-at point of each camera (fixed points,
 * actors, battle targets, splines, limits, shakes), then to build the camera and screen matrices of each window.
 * Scripts reach it through ms_cam_cmd.c, ms_cam_cmd_target.c, ms_cam_cmd_screen.c and ms_cam_cmd_spline.c. */
#include "common.h"
#include "vu0.h"
#include "ffx/yi_scene_ext.h"
#include "ffx/yi_map.h"
#include "ffx/field_particle.h"
#include "ffx/yi_snd_req.h"
#include "ffx/battle_party_stats.h"
#include "ffx/battle_excel.h"
#include "ffx/yi_image.h"
#include "ffx/battle_fx_ext.h"
#include "ms_move.h"

/* Each endpoint resolves its active slot independently before interpolation. */
enum CameraMode {
    CAMERA_RECT = 1,
    CAMERA_POLAR = 2,
    CAMERA_ACTOR_FOCUS = 3,
    CAMERA_AIM_XZ = 4,
    CAMERA_AIM_XYZ = 5,
    CAMERA_AIM_FROM_TARGET = 6,
    CAMERA_ADD_POLAR = 7,
    CAMERA_FOCUS_LIST = 8,
    CAMERA_TARGET_POLAR = 9,
    CAMERA_ACTOR_YAW = 10,
    CAMERA_BATTLE_CENTER = 11,
    CAMERA_BATTLE_SCALE = 12,
    CAMERA_BATTLE_OFFSET = 13,
    CAMERA_SPLINE_MOVE = 14,
    CAMERA_BATTLE_POLAR_SCALE = 15,
    CAMERA_BATTLE_POLAR_OFFSET = 16,
    CAMERA_SPLINE_NEAREST = 17
};

enum CameraLimit {
    LIMIT_LINE_SOFT = 0, LIMIT_Y_SOFT = 1,
    LIMIT_LINE_LINEAR = 2, LIMIT_Y_LINEAR = 3,
    LIMIT_SPLINE = 4, LIMIT_SPLINE3 = 5
};

enum { FADE_LINEAR = 1, FADE_ACCEL = 2, FADE_COSINE = 3 };

void MsScreenInit(int width, int height);


extern float g_MsCameraOverrideDepth;
extern s32 g_MsCameraMatrixOverride;
void func_2037E98(void);
void MsEffectCameraInit(void);
void MsSplineInit(void);
void MsSetScreen(int, float, float, float, float, float, float, float, float, float);
void MsAtelCameraInit(void);

void MsCameraInit(void);


int MsCamSetBtl(u32 cameraId, int mode, MsCameraTrack *rec, MsCameraArea *area, MsCameraTrack *other_rec, MsCameraArea *other_area);
void MsScaleAboutPoint(float *a, float *b, float *c);
s8 MsBattleSpecialCameraKind(void);
void MsSpCameraProcess(float *at, float *eye, V2Vec4 *up);
extern u_long128 g_MsCameraOverridePoints[2];
void MsCameraAtelYaw(MsCameraTrack *rec, MsCameraArea *area, MsCameraArea *other);
void MsCameraSplineMove(int id, int which, MsCameraState *state, MsCameraTrack *rec, MsCameraArea *area);
void MsCameraSplinePos(int id, int which, MsCameraTrack *rec, MsCameraArea *area, MsCameraArea *area2);
void MsCameraAtelFocus(MsCameraTrack *rec, MsCameraArea *area);
void MsCameraAimPolar(MsCameraTrack *rec, MsCameraArea *area);
void MsCameraAimPolar2(MsCameraTrack *rec, MsCameraArea *area);
void MsCameraAimPolar3(MsCameraTrack *rec, MsCameraArea *area);
void MsCameraTargetPolar(MsCameraTrack *rec, MsCameraArea *area);
struct MsCameraTrack;
struct MsCameraArea;
int MsCameraNearPoints(MsCameraState *cam, MsCameraTrack *rec, MsCameraArea *area);
int MsCameraMoveStep(MsCameraTrack *rec, MsCameraTrack *other, MsCameraArea *area, int flag);
void MsCameraProcessDirVector(MsCameraTrack *o);
int MsCameraMoveCalc(int is_ang, float *cur, R2Fade *fade, float start);

void MsCameraProcess(void);


/* Wrap an angle into 0..2pi */
static inline float ms_wrap_angle(float angle)
{
    angle -= (int)(angle / 6.2831855f) * 6.2831855f;
    if (angle < 0.0f) {
        angle += 6.2831855f;
    }
    return angle;
}

/* The angle delta (0..2pi) away from base, taken the shorter way round */
static inline float ms_add_angle_delta(float base, float delta)
{
    if (delta < 3.1415927f) {
        return base + delta;
    }
    return (base - 6.2831855f) + delta;
}

/* The angle equal to b that lies nearest to a */
float MsNearRag(float reference, float angle)
{
    return ms_add_angle_delta(reference, ms_wrap_angle(angle - reference));
}int MsCameraMoveCalc(int is_ang, float *cur, R2Fade *fade, float start);
s32 MsCameraFindTopSlot(s32 id);
INCLUDE_ASM("build/ee_asm/game/battle/ms_camera", func_001B53E0);
INCLUDE_ASM("build/ee_asm/game/battle/ms_camera", func_001B5728);



u32 MsCameraIDClearPriorityHi(u32 id) {
    u32 hi = (id >> 16) & 0xF;
    id &= 0xFF00FFFF;
    return id | (hi << 16);
}int MsCameraIDcheck(u32 id);
int MsCameraGetID(int camera);
int MsCameraGetNum(int camera);
INCLUDE_ASM("build/ee_asm/game/battle/ms_camera", func_001B57C8);
INCLUDE_ASM("build/ee_asm/game/battle/ms_camera", func_001B5880);



int MsCameraIsCurrentID(int id) {
    return MsCameraGetID(id) == id ? -1 : 0;
}int MsCameraGet(int owner, int camera, int kind);
int MsCameraFree(int id);
void MsCameraFreeAll(int id);
void MsCameraSleep(int id, int on);
void MsCameraPriority(int id, int offset);
void MsCameraPriorityMask(int on);
int MsSetCheckChange(int id, int which, int flag, int kind);
void MsCameraSetFadeSkipMask(int id, int which, int mask);
void Cam_SetPolar(int id, int which, float x, float y, float z);
void MsCameraSetAtelYaw(int id, int which, float x, float y, float z, float unused);
void MsCameraAtelYaw(MsCameraTrack *rec, MsCameraArea *area, MsCameraArea *other);
void MsCameraSetSpline(s32 id, s32 which, ScriptSpline *path, float start, float step, s32 flags);


void MsCameraSetRoll(s32 id, float roll);

INCLUDE_ASM("build/ee_asm/game/battle/ms_camera", func_001B59A0);
INCLUDE_ASM("build/ee_asm/game/battle/ms_camera", func_001B5C38);
INCLUDE_ASM("build/ee_asm/game/battle/ms_camera", func_001B5D20);
INCLUDE_ASM("build/ee_asm/game/battle/ms_camera", func_001B5D68);
INCLUDE_ASM("build/ee_asm/game/battle/ms_camera", func_001B5DC8);
INCLUDE_ASM("build/ee_asm/game/battle/ms_camera", func_001B5E18);
INCLUDE_ASM("build/ee_asm/game/battle/ms_camera", func_001B5FD8);
INCLUDE_ASM("build/ee_asm/game/battle/ms_camera", func_001B6168);
INCLUDE_ASM("build/ee_asm/game/battle/ms_camera", func_001B62C8);
INCLUDE_ASM("build/ee_asm/game/battle/ms_camera", func_001B6390);

void MsCameraSplineMove(int id, int which, MsCameraState *state, MsCameraTrack *rec, MsCameraArea *area)
{
    float pos[4];
    float dir[4];
    int done = 0;
    s8 c;

    if (area->splineT < 0.0) {
        area->splineT = 0.0f;
        done = 1;
    }
    if (area->splineT > 1.0) {
        area->splineT = 1.0f;
        done = 1;
    }
    c = area->splineFlags;
    if ((c & 3) == 3) {
        /* the four spline functions are called without a prototype: the float goes as a double */
        EE_PROTO(int (*)(float *, Vec4 *, int, double), TkMtCalcSpline3)(pos, area->obj->points, area->obj->count, area->splineT);
        if (c & 4) {
            EE_PROTO(int (*)(float *, Vec4 *, int, double), TkMtCalcSpline3Tangent)(dir, area->obj->points, area->obj->count, area->splineT);
            if (area->splineStep >= 0.0f) {
                MsAddPoint(pos, pos, dir);
            } else {
                MsSubPoint(pos, pos, dir);
            }
        }
    } else {
        EE_PROTO(int (*)(float *, Vec4 *, int, double), TkMtCalcSpline)(pos, area->obj->points, area->obj->count, area->splineT);
        if (c & 4) {
            EE_PROTO(int (*)(float *, Vec4 *, int, double), TkMtCalcSplineTangent)(dir, area->obj->points, area->obj->count, area->splineT);
            if (area->splineStep >= 0.0f) {
                MsAddPoint(pos, pos, dir);
            } else {
                MsSubPoint(pos, pos, dir);
            }
        }
    }
    MMI_COPY_VEC_T0(rec->goal, pos);
    MsCameraSetRoll(id, pos[3]);
    rec->otherHeightOffset = 0.0f;
    area->splineT += area->splineStep;
    if (done != 0 || area->splineStep == 0.0) {
        MsCameraSetRect(id, which, rec->goal);
    }
}void MsCameraSetSpline2(int id, int which, ScriptSpline *path, int flags);
INCLUDE_ASM("build/ee_asm/game/battle/ms_camera", func_001B6708);



void MsCameraSplinePos(int id, int which, MsCameraTrack *rec, MsCameraArea *area, MsCameraArea *area2) {
    float pos[4];
    s8 c = area->splineFlags;

    if ((c & 3) == 3) {
        /* called without a prototype: the float goes as a double */
        EE_PROTO(int (*)(float *, Vec4 *, int, double), TkMtCalcSpline3)(pos, area->obj->points, area->obj->count, area2->nearestT);
    } else {
        EE_PROTO(int (*)(float *, Vec4 *, int, double), TkMtCalcSpline)(pos, area->obj->points, area->obj->count, area2->nearestT);
    }
    MMI_COPY_VEC_T0(rec->goal, pos);
    rec->otherHeightOffset = 0.0f;
}void Cam_AddPolar(int id, int which, float x, float y, float z);
void MsCameraSetRect(int id, int which, void *point);
void MsCameraSetAct(int id, int which, int firstActor, int secondActor, void *offset);
void MsCameraAtelFocus(MsCameraTrack *rec, MsCameraArea *area);
void MsCameraSetAimPolar(int id, int which, float x, float z, float pitch, float pitchDivisor, float radius, float radiusDivisor);
INCLUDE_ASM("build/ee_asm/game/battle/ms_camera", func_001B68B8);
INCLUDE_ASM("build/ee_asm/game/battle/ms_camera", func_001B6A18);
INCLUDE_ASM("build/ee_asm/game/battle/ms_camera", func_001B6B08);
INCLUDE_ASM("build/ee_asm/game/battle/ms_camera", func_001B6C40);
INCLUDE_ASM("build/ee_asm/game/battle/ms_camera", func_001B6DC0);



void MsCameraAimPolar(MsCameraTrack *rec, MsCameraArea *area) {
    float dummy;
    float r;

    MsVectorRect2Polar(area->point, rec->origin, &rec->goalPolar[0], &dummy, &r);
    rec->goalPolar[1] = area->polarPoint[1];
    if (area->aim.pitchDivisor != 0.0) {
        rec->goalPolar[1] += r / area->aim.pitchDivisor;
    }
    rec->goalPolar[2] = area->polarPoint[2];
    if (area->aim.radiusDivisor != 0.0) {
        rec->goalPolar[2] += r / area->aim.radiusDivisor;
    }
    rec->otherHeightOffset = 0.0f;
}void MsCameraSetAimPolar2(int id, int which, int mode, float x, float y, float z, float pitchDivisor, float radius, float radiusDivisor);
INCLUDE_ASM("build/ee_asm/game/battle/ms_camera", func_001B7000);



void MsCameraAimPolar2(MsCameraTrack *rec, MsCameraArea *area) {
    float r;

    MsVectorRect2Polar(area->point, rec->origin, &rec->goalPolar[0], &rec->goalPolar[1], &r);
    if (area->aim.pitchDivisor != 0.0) {
        rec->goalPolar[1] += r / area->aim.pitchDivisor;
    }
    rec->goalPolar[2] = area->polarPoint[2];
    if (area->aim.radiusDivisor != 0.0) {
        rec->goalPolar[2] += r / area->aim.radiusDivisor;
    }
    rec->otherHeightOffset = 0.0f;
}

void MsCameraAimPolar3(MsCameraTrack *rec, MsCameraArea *area) {
    float r;
    float z;

    MsVectorRect2Polar(area->point, rec->origin, &rec->goalPolar[0], &rec->goalPolar[1], &r);
    if (area->aim.pitchDivisor != 0.0) {
        rec->goalPolar[1] += r / area->aim.pitchDivisor;
    }
    z = area->polarPoint[2];
    if (area->aim.radiusDivisor != 0.0) {
        z += r / area->aim.radiusDivisor;
    }
    rec->goalPolar[2] = r - z;
    rec->otherHeightOffset = 0.0f;
}void MsCameraSetRoll(s32 id, float roll);
void MsCameraSetScrDpt(s32 id, float depth);
void MsCameraSetFocusEnable(int id, int on);
void MsCameraSetFocus(int id, int which, int range);
void MsCameraSetFocusList(int id, int which, int flags, ScriptSpline *obj, float r);


typedef struct {
    float x, y, z, w;
    float yaw, pitch, radius, cost;
    float heightOffset;
    u8 pad[0xC];
} CameraFocusPoint;

typedef struct {
    int count;
    u8 pad4[0xC];
    CameraFocusPoint pts[1];
} CameraFocusList;

INCLUDE_ASM("build/ee_asm/game/battle/ms_camera", func_001B7328);
INCLUDE_ASM("build/ee_asm/game/battle/ms_camera", func_001B73E8);
INCLUDE_ASM("build/ee_asm/game/battle/ms_camera", func_001B74A8);
INCLUDE_ASM("build/ee_asm/game/battle/ms_camera", func_001B7540);
INCLUDE_ASM("build/ee_asm/game/battle/ms_camera", func_001B75F0);

/* A focus list shares the script spline header. Each point occupies
 * three vectors and contributes inversely to its distance cost. */
void MsCameraFocusWeights(MsCameraTrack *rec, MsCameraArea *area)
{
    CameraFocusList *list = (CameraFocusList *)area->obj;
    CameraFocusPoint *p = list->pts;
    int count = list->count;
    u8 flags = area->focusFlags;
    float total = 0.0f;
    float height, yaw, pitch, radius, wsum;
    int i;

    if (flags & 1) {
        for (i = 0; i < count; i++, p++) {
            float dx = (flags & 2) ? 0.0f : (rec->otherPoint[0] - p->x);
            float dy = (flags & 4) ? 0.0f : (rec->otherPoint[1] - p->y);
            float dz = (flags & 8) ? 0.0f : (rec->otherPoint[2] - p->z);
            float dist = sqrtf(dx * dx + dy * dy + dz * dz) + 1.0;

            p->cost = (dist * dist) / p->w;
            total += p->cost;
        }
    } else {
        for (i = 0; i < count; i++, p++) {
            float dx = (flags & 2) ? 0.0f : (rec->otherPoint[0] - p->x);
            float dy = (flags & 4) ? 0.0f : (rec->otherPoint[1] - p->y);
            float dz = (flags & 8) ? 0.0f : (rec->otherPoint[2] - p->z);
            float dist = sqrtf(dx * dx + dy * dy + dz * dz) + 1.0;

            p->cost = dist / p->w;
            total += p->cost;
        }
    }
    p = ((CameraFocusList *)area->obj)->pts;
    wsum = 0.0f;
    yaw = 0.0f;
    pitch = 0.0f;
    radius = 0.0f;
    height = 0.0f;
    for (i = 0; i < count; i++, p++) {
        float w = total / p->cost;

        yaw += w * p->yaw;
        pitch += w * p->pitch;
        radius += w * p->radius;
        height += w * p->heightOffset;
        wsum += w;
    }
    rec->goalPolar[0] = yaw / wsum + area->polarPoint[0];
    rec->goalPolar[1] = pitch / wsum;
    rec->goalPolar[2] = radius / wsum;
    rec->otherHeightOffset = height / wsum;
}void MsCameraSetTargetPolar(int id, int which, int flags, ScriptSpline *obj, float y, float x, float z);
INCLUDE_ASM("build/ee_asm/game/battle/ms_camera", func_001B7A50);



void MsCameraTargetPolar(MsCameraTrack *rec, MsCameraArea *area) {
    MsVectorRect2Polar(area->point, rec->origin, area->polarPoint, 0, 0);
    area->polarPoint[0] += area->aim.yawOffset;
}void MsCameraAddLineFilter(int id, int which, int hard, float x1, float z1, float x2, float z2, float strength);
void MsCameraAddYFilter(int id, int which, int ceil, float lo, float hi, float strength);
void MsCameraSetSplineFilter(int id, int which, ScriptSpline *obj, float distanceScale, int type);
void MsCameraResetFilter(int id, int which);
void MsCameraSleepFilter(int id, int which, int disabled);


int MsCameraLimits(MsCameraTrack *rec, MsCameraArea *area);

INCLUDE_ASM("build/ee_asm/game/battle/ms_camera", func_001B7BF8);
INCLUDE_ASM("build/ee_asm/game/battle/ms_camera", func_001B7D38);
INCLUDE_ASM("build/ee_asm/game/battle/ms_camera", func_001B7E28);
INCLUDE_ASM("build/ee_asm/game/battle/ms_camera", func_001B7F28);
INCLUDE_ASM("build/ee_asm/game/battle/ms_camera", func_001B7FA0);

int MsCameraNearPoints(MsCameraState *cam, MsCameraTrack *rec, MsCameraArea *area) {
    float x, y, z;
    int count = 0;
    int i;

    for (i = 0; i < area->nlim; i++) {
        u32 type = area->lim[i].type;

        if (type == LIMIT_SPLINE || type == LIMIT_SPLINE3) {
            int mode;

            if (area->polar == 1) {
                MsVectorPolar2Rect(rec->goal, rec->origin, rec->goalPolar[0], rec->goalPolar[1], rec->goalPolar[2]);
            }
            area->initNearest = 0;
            count++;
            spline_get_near_point_init(area->obj, rec->goal[0], rec->goal[1], rec->goal[2], area->nearestMode);
            mode = 0;
            if (type != LIMIT_SPLINE) {
                mode = 1;
            }
            area->nearestT = spline_get_near_point(area->obj, rec->goal[0], rec->goal[1], rec->goal[2], &x, &y, &z, mode);
        }
    }
    return count;
}

int MsCameraMoveStep(MsCameraTrack *rec, MsCameraTrack *other, MsCameraArea *area, int flag) {
    if (flag == 1) {
        MsVectorPolar2Rect(rec->goal, rec->origin, rec->goalPolar[0], rec->goalPolar[1], rec->goalPolar[2]);
    }
    other->otherPoint[0] = rec->goal[0];
    other->otherPoint[1] = rec->goal[1];
    other->otherPoint[2] = rec->goal[2];
    if (area->initNearest != 0) {
        area->initNearest = 0;
        spline_get_near_point_init(area->obj, rec->goal[0], rec->goal[1], rec->goal[2], area->nearestMode);
    }
    if (area->nlim != 0 && area->limitsDisabled == 0) {
        if (MsCameraLimits(rec, area) != 0) {
            flag = 0;
        }
    }
    if (other->otherHeightOffset != 0.0) {
        flag = 0;
        rec->goal[1] += other->otherHeightOffset;
    }
    return flag;
}

int MsCameraLimits(MsCameraTrack *rec, MsCameraArea *area) {
    float pt[4];
    float diff[4];
    float scale;
    float dist;
    int hit = 0;
    int i;

    for (i = 0; i < area->nlim; i++) {
        R2Limit *lim = &area->lim[i];
        switch (lim->type) {
        case LIMIT_LINE_SOFT:
        case LIMIT_LINE_LINEAR: {
            float t = (rec->goal[0] * lim->nx + rec->goal[2] * lim->nz + lim->d) / lim->len;
            float px = t * lim->nx + lim->x;
            float pz = t * lim->nz + lim->z;
            float dx = rec->goal[0] - px;
            float dz = rec->goal[2] - pz;
            pt[0] = px;
            pt[2] = pz;
            if (lim->type == LIMIT_LINE_SOFT) {
                dist = sqrtf(dx * dx + dz * dz);
                scale = atanf(dist * lim->k) / lim->k;
                if (dist != 0.0) {
                    pt[0] = (scale * dx) / dist + pt[0];
                    pt[2] = (scale * dz) / dist + pt[2];
                }
            } else {
                pt[0] = dx * lim->k + px;
                pt[2] = dz * lim->k + pz;
            }
            if (MsVectorGetSide(lim->nx, lim->nz, dx, dz) != 0) {
                rec->goal[0] = pt[0];
                rec->goal[2] = pt[2];
                hit++;
            }
            break;
        }
        case LIMIT_Y_SOFT:
            dist = lim->x - rec->goal[1];
            if (dist > 0.0) {
                hit++;
                scale = atanf(dist * lim->k) / lim->k;
                rec->goal[1] = lim->x - scale;
            }
            dist = rec->goal[1] - lim->z;
            if (dist > 0.0) {
                hit++;
                scale = atanf(dist * lim->k) / lim->k;
                rec->goal[1] = lim->z + scale;
            }
            break;
        case LIMIT_Y_LINEAR:
            dist = rec->goal[1] - lim->x;
            if (dist > 0.0) {
                hit++;
                rec->goal[1] = dist * lim->k + lim->x;
            }
            dist = rec->goal[1] - lim->z;
            if (dist < 0.0) {
                hit++;
                rec->goal[1] = dist * lim->k + lim->z;
            }
            break;
        case LIMIT_SPLINE:
            area->nearestT = spline_get_near_point(area->obj, rec->goal[0], rec->goal[1], rec->goal[2], &pt[0], &pt[1], &pt[2], 0);
            MsSubPoint(diff, rec->goal, pt);
            MsMulVector(diff, area->splineDistanceScale);
            MsAddPoint(rec->goal, pt, diff);
            hit++;
            break;
        case LIMIT_SPLINE3:
            area->nearestT = spline_get_near_point(area->obj, rec->goal[0], rec->goal[1], rec->goal[2], &pt[0], &pt[1], &pt[2], 1);
            MsSubPoint(diff, rec->goal, pt);
            MsMulVector(diff, area->splineDistanceScale);
            MsAddPoint(rec->goal, pt, diff);
            hit++;
            break;
        }
    }
    return hit;
}void MsCameraSetStartPos(MsCameraState *cam, MsCameraTrack *rec, MsCameraArea *area);
void MsCameraSetMoveFrame(int id, int which, int polar, int total, int mode);
void MsCameraSetMoveAcc(int id, int which, int polar, int t0, int t1, int t2, int startDivisor);
void MsCameraSetMoveDivide(int id, int which, float divisorX, float divisorY, float divisorZ, float divisorRoll);
void MsCameraSetShakeOffsetNow(int which, float x, float y, float z);
INCLUDE_ASM("build/ee_asm/game/battle/ms_camera", func_001B8610);
INCLUDE_ASM("build/ee_asm/game/battle/ms_camera", func_001B8750);
INCLUDE_ASM("build/ee_asm/game/battle/ms_camera", func_001B88A8);
INCLUDE_ASM("build/ee_asm/game/battle/ms_camera", func_001B8A60);
INCLUDE_ASM("build/ee_asm/game/battle/ms_camera", func_001B8B18);



void MsCameraSetShakeOffset(int id, int which, float x, float y, float z) {
    if (MsCameraGetID(id) == id) {
        MsCameraSetShakeOffsetNow(which, x, y, z);
    }
}void MsCameraSetDirVector(int id, int which, float speed, float maxSpeed, float acceleration);
INCLUDE_ASM("build/ee_asm/game/battle/ms_camera", func_001B8BD0);



void MsCameraProcessDirVector(MsCameraTrack *o) {
    float tmp[4];

    MsVectorNormal2(tmp, o->goal, o->point, o->acceleration);
    MsAddPoint(o->velocity, o->velocity, tmp);
    if (o->maxSpeed < MsVectorLen(o->velocity)) {
        MsVectorNormal(o->velocity, o->velocity);
        MsMulVector(o->velocity, o->maxSpeed);
    }
    MsAddPoint(o->goal, o->point, o->velocity);
}void MsCameraResetDirVector(int id, int which);
void MsCameraSetScale(s32 handle, float x, float y, float z, float scaleX, float scaleY, float scaleZ);
void MsCameraResetScale(int id);
int Cam_IsMoving(int id, int which);
int MsCameraResetMove(int id, int which);
void *MsGetCameraMatrix(void);
void MsCopyCameraMatrix(void *dst);
void Cam_GetPos(u32 id, int which, float *x, float *y, float *z);
void Cam_GetRefPos(u32 id, int which, float *x, float *y, float *z);
float MsCameraGetYaw(void);
void MsCameraGetPosNow(int which, float *out);
float MsCameraGetRollNow(void);
float MsCameraGetScrDpt(void);
ScriptSpline *MsCameraGetSplineAddress(int side);
void MsSetCameraMatrix(float depth, s32 flags, void *screen, void *camera, void *lookAt, void *eye);
INCLUDE_ASM("build/ee_asm/game/battle/ms_camera", func_001B8D38);
INCLUDE_ASM("build/ee_asm/game/battle/ms_camera", func_001B8DA8);
INCLUDE_ASM("build/ee_asm/game/battle/ms_camera", func_001B8E10);
INCLUDE_ASM("build/ee_asm/game/battle/ms_camera", func_001B8EB8);
INCLUDE_ASM("build/ee_asm/game/battle/ms_camera", func_001B8F00);
INCLUDE_ASM("build/ee_asm/game/battle/ms_camera", func_001B9020);
INCLUDE_ASM("build/ee_asm/game/battle/ms_camera", func_001B9138);
INCLUDE_ASM("build/ee_asm/game/battle/ms_camera", func_001B9148);
INCLUDE_ASM("build/ee_asm/game/battle/ms_camera", func_001B9158);
INCLUDE_ASM("build/ee_asm/game/battle/ms_camera", func_001B91B8);
INCLUDE_ASM("build/ee_asm/game/battle/ms_camera", func_001B9218);
INCLUDE_ASM("build/ee_asm/game/battle/ms_camera", func_001B9250);
INCLUDE_ASM("build/ee_asm/game/battle/ms_camera", func_001B9290);
INCLUDE_ASM("build/ee_asm/game/battle/ms_camera", func_001B92A0);
INCLUDE_ASM("build/ee_asm/game/battle/ms_camera", func_001B92B0);
INCLUDE_ASM("build/ee_asm/game/battle/ms_camera", func_001B9320);



void MsCameraBlurIfCurrent(int id, int amount) {
    if (MsCameraGetID(id) == id) {
        Sg_Blur(amount);
    }
}void MsCameraGetAngle(float *yaw, float *pitch, float *dist);
INCLUDE_ASM("build/ee_asm/game/battle/ms_camera", func_001B9418);



void MsSetNormalUpVector(Vec4 *p) {
    if (p != 0) {
        p->x = 0;
        p->y = -1.0f;
        p->z = 0;
        p->w = 1.0f;
    }
}

extern char g_MsCameraResetDebugFmt[];
int Cam_IsMoving(int id, int which);

int MsCameraReset(int id, int which);
void MsEffectCameraInit(void);
void MsEffectCameraSet(float *lookAt, float *eye, float depth, float roll);
void MsEffectCameraReset(void);


int MsCameraMoveCalc(int is_ang, float *cur, R2Fade *fade, float start);

int MsScreenProcess(int idx);
void MsSetScreenInfo(u32 idx, int active, int camera);
void Cam_SetScreenCameraOn(u32 idx, int on);
void Cam_SetScreenCameraNo(u32 idx, int cameraNo);
void MsSetScreenData(u32 idx, int x, int y, int width, int height, int drawTarget, int unused);
void MsSetDrawData(u32 idx, int x, int y, int width, int height);
int MsGetScreenData(int *x, int *y, int *w, int *h, s32 *unused);
void MsGetDrawData(int *x, int *y, int *w, int *h);
void MsScreenMoveReset(u32 idx, int rect);
int MsScreenMoveCheck(u32 idx, int rect);
void MsScreenMove(u32 idx, int rect, int frames, int mode);
void MsScreenMoveAcc(u32 idx, int rect, int t0, int t1, int t2);
void MsScreenOffset(float x, float y);
INCLUDE_ASM("build/ee_asm/game/battle/ms_camera", func_001B9468);
INCLUDE_ASM("build/ee_asm/game/battle/ms_camera", func_001B9588);
INCLUDE_ASM("build/ee_asm/game/battle/ms_camera", func_001B95E8);
INCLUDE_ASM("build/ee_asm/game/battle/ms_camera", func_001B9630);
INCLUDE_ASM("build/ee_asm/game/battle/ms_camera", func_001B9640);
INCLUDE_ASM("build/ee_asm/game/battle/ms_camera", func_001B9BA8);
INCLUDE_ASM("build/ee_asm/game/battle/ms_camera", func_001B9BB8);
INCLUDE_ASM("build/ee_asm/game/battle/ms_camera", func_001B9C00);
INCLUDE_ASM("build/ee_asm/game/battle/ms_camera", func_001B9C30);
INCLUDE_ASM("build/ee_asm/game/battle/ms_camera", func_001B9C58);
INCLUDE_ASM("build/ee_asm/game/battle/ms_camera", func_001B9C80);
INCLUDE_ASM("build/ee_asm/game/battle/ms_camera", func_001B9CE8);
INCLUDE_ASM("build/ee_asm/game/battle/ms_camera", func_001B9D50);
INCLUDE_ASM("build/ee_asm/game/battle/ms_camera", func_001B9DB0);
INCLUDE_ASM("build/ee_asm/game/battle/ms_camera", func_001B9E18);
INCLUDE_ASM("build/ee_asm/game/battle/ms_camera", func_001B9E90);
INCLUDE_ASM("build/ee_asm/game/battle/ms_camera", func_001B9EF0);
INCLUDE_ASM("build/ee_asm/game/battle/ms_camera", func_001B9F68);
INCLUDE_ASM("build/ee_asm/game/battle/ms_camera", func_001B9FF8);



void MsScreenOffsetID(int id, float x, float y) {
    if (MsCameraGetID(id) == id) {
        MsScreenOffset(x, y);
    }
}void *MsGetScreenMatrix(void);
void MsCopyScreenMatrix(void *dst);
void MsSetScreen(s32 index, float depth, float scaleX, float scaleY, float originX, float originY,                  float minZ, float maxZ, float nearPlane, float farPlane);
void MsScreenLinkSet(u32 idx, int rect, int mode);


#if !defined(FFX_BTL_LEGACY) || defined(FFX_TARGET_USA)
void MsScreenFocusReset(void);

#endif

void MsScreenFocusResetAll(void);


int MsGetChrBit(int id, int kind, int dead, int all);
void MsCameraSetBtl(u32 id, int which, int actor, int mode, int firstTarget, int secondTarget,                     float heightScale, float yawOffset, float pitch, float distanceFactor);


int MsGetChrInfo(int type, int bit, int id, float *out);

int MsCamSetBtl(u32 cameraId, int mode, MsCameraTrack *rec, MsCameraArea *area, MsCameraTrack *other_rec, MsCameraArea *other_area);
void MsCameraShake(int id, int which, int mask, int mode, float step, int frames, int amplitude, int random);
void MsScreenShake(u32 idx, int mask, int mode, float step, int frames, int amplitude, int random);


#ifndef FFX_BTL_LEGACY
void MsScreenShake2(u32 idx, int mask, int mode, int steps, int frames, float velocity, int variation, float acceleration, int decay);

#endif

void MsCameraShakeProcess(MsShakeParam *s, float *out, float phase);
void MsCameraResetShake(int id, int which);
void MsScreenResetShake(u32 idx);


#ifndef FFX_PARTIAL_EE
/* Initial dimensions of the PAL viewport before MsScreenInit. */
int g_MsScreenWidth PAL_DATA("ms_screen_width") = 512;
int g_MsScreenHeight PAL_DATA("ms_screen_height") = 416;

/* MsScreenProcess writes one matrix of four vectors to each destination.
 * The public matrix accessors also expose these as byte buffers. */
u8 g_ScreenMatrix[sizeof(float[4][4])] PAL_DATA("ms_screen_matrix") = { 0 };
u8 ms_camera_matrix[sizeof(float[4][4])] PAL_DATA("ms_camera_matrix") = { 0 };
s32 g_MsCameraMatrixOverride PAL_DATA("ms_matrix_override") = 0;

/* MsCameraInit clears each screen and camera separately. The movie depth
 * belongs to screen zero. g_MsCameraTracks addresses the rec pair of the
 * first camera and advances by the full MsCameraState stride. */
MsScreen ms_screen[3] PAL_DATA("ms_screens") = { 0 };
MsScreen *ms_screen_now PAL_DATA("ms_current_screen") = 0;
MsCameraState g_MsCameras[3] PAL_DATA("ms_cameras") = { 0 };
MsCameraState *ms_camera_now PAL_DATA("ms_current_camera") = 0;
s32 ms_effect_camera_flag PAL_DATA("ms_effect_camera_flag") = 0;
float g_MsEffectCameraDepth PAL_DATA("ms_effect_camera_depth") = 0.0f;
int g_MsCameraPriorityMask PAL_DATA("ms_camera_priority") = 0;
#endif

INCLUDE_ASM("build/ee_asm/game/battle/ms_camera", func_001BA070);
INCLUDE_ASM("build/ee_asm/game/battle/ms_camera", func_001BA080);
INCLUDE_ASM("build/ee_asm/game/battle/ms_camera", func_001BA090);
INCLUDE_ASM("build/ee_asm/game/battle/ms_camera", func_001BA0A0);
INCLUDE_ASM("build/ee_asm/game/battle/ms_camera", func_001BA0B0);
INCLUDE_ASM("build/ee_asm/game/battle/ms_camera", func_001BA148);
INCLUDE_ASM("build/ee_asm/game/battle/ms_camera", func_001BA178);
INCLUDE_ASM("build/ee_asm/game/battle/ms_camera", func_001BA1A8);
INCLUDE_ASM("build/ee_asm/game/battle/ms_camera", func_001BA1E8);
INCLUDE_ASM("build/ee_asm/game/battle/ms_camera", func_001BA228);
INCLUDE_RODATA("build/ee_asm/game/battle/ms_camera/rodata", jtbl_0048B060);
INCLUDE_ASM("build/ee_asm/game/battle/ms_camera", func_001BA4A0);
INCLUDE_ASM("build/ee_asm/game/battle/ms_camera", func_001BA9A0);
INCLUDE_ASM("build/ee_asm/game/battle/ms_camera", func_001BAAA0);
INCLUDE_ASM("build/ee_asm/game/battle/ms_camera", func_001BAB10);
INCLUDE_ASM("build/ee_asm/game/battle/ms_camera", func_001BAC70);
INCLUDE_RODATA("build/ee_asm/game/battle/ms_camera/rodata", jtbl_0048B080);
INCLUDE_ASM("build/ee_asm/game/battle/ms_camera", func_001BB478);
INCLUDE_ASM("build/ee_asm/game/battle/ms_camera", func_001BB4E8);
INCLUDE_ASM("build/ee_asm/game/battle/ms_camera", func_001BB538);
INCLUDE_ASM("build/ee_asm/game/battle/ms_camera", func_001BB5A0);
