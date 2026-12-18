// The BS_003 boss: a winged lizard fought on the Tokatyu maps. Its slot (kind 0x37) runs the cut-scene states 0..10
// (introduction, three speeches, the texture variants of its three forms) and, in every frame, the scripted fight:
// the map model, the boss's body and its look point follow animation nodes of tokatyu.it3 at the boss's frame, and
// key frames on those nodes start the claw swipes, the breath, the flame, the roar and the thrown rocks.

#include <math.h>
#include <string.h>
#include <windows.h>
#include "vec4.h"
#include "matrix4.h"
#include "node.h"
#include "node_data.h"
#include "anim_model.h"
#include "char_slot.h"
#include "char_state.h"
#include "effect_manager.h"
#include "texture_manager.h"
#include "bs003.h"
#include "bs003_variant.h"
#include "football_state.h"
#include "hop_spit_enemy.h"
#include "partner_follow.h"
#include "doppler_loops.h"
#include "target_race.h"
#include "route_flier.h"
#include "npc_lookout.h"
#include "text_window.h"
#include "map_placement.h"
#include "camera_vars.h"
#include "char_tables.h"
#include "char_vars.h"
#include "game_vars.h"
#include "map_vars.h"
#include "script_system.h"
#include "sound_vars.h"
#include "ui_vars.h"
#include "world.h"

// Cut-scene states of the boss (CharState::state).
#define BS003_STATE_SETUP 0
#define BS003_STATE_WAIT_FOR_LOOKOUT 1
#define BS003_STATE_INTRODUCTION 2
#define BS003_STATE_SPEECH_ONE 3
#define BS003_STATE_FIRST_FORM 6
#define BS003_STATE_SPEECH_TWO 7
#define BS003_STATE_SECOND_FORM 8
#define BS003_STATE_SPEECH_THREE 9
#define BS003_STATE_THIRD_FORM 10
#define BS003_STATE_LAST_SCENE_STATE 9

#define BS003_MAP_LIFT 6555.0f              // the model that follows the map node sits this far above it
#define BS003_MAP_MODEL_SLOT 18             // the model placed at the map node
#define BS003_PI 3.1415f
#define BS003_TWO_PI 6.283f
#define BS003_HALF_PI 1.57075f
#define BS003_FLAME_PITCH 1.5708f           // the flame leaves the mouth rotated a quarter turn about x
#define BS003_LEVEL_ANGLE 0.01745f          // a turn below this (one degree) counts as no turn
#define BS003_TURN_PERIOD 30                // frames of a turning motion
#define BS003_SHARD_COUNT 6
#define BS003_THROWN_SHARDS 3
#define BS003_ARENA_X 2075.0f               // x of the arena's centre line (the effects mirror around it)
#define BS003_SOUND_VOLUME 1.0f
#define BS003_GROUND_Z 5450.0f              // height of the ground the beam marker is projected onto
#define BS003_MARKER_Z 6535.0f              // height of the beam marker (the eye height of the laser)
#define BS003_BEAM_Z 6538.0f                // height the laser aims at

// The sound/effect ids of the boss.
#define BS003_SOUND_STEP 0x2ec
#define BS003_SOUND_ROAR 0x2ed
#define BS003_SOUND_BEAM 0x2ee
#define BS003_SOUND_BREATH_HEAD 0x2ef
#define BS003_SOUND_FLAME_ON 0x2f0
#define BS003_SOUND_FLAME_ON_B 0x2f1
#define BS003_SOUND_SHAKE 0x2f2
#define BS003_SOUND_BLAST 0x2f3
#define BS003_SOUND_THUNDER 0x2f4
#define BS003_SOUND_SHARD 0x2f5
#define BS003_SOUND_SHARD_LANDING 0x2f6

static inline Node *Bs003Bone(int which)
{
    return (Node *)DAT_1042d918[which];
}

static __forceinline float FoldHeading(float angle)
{
    while (angle > BS003_PI)
        angle -= BS003_TWO_PI;
    while (angle < -BS003_PI)
        angle += BS003_TWO_PI;
    return angle;
}

// Loads the model's and the lizard's nodes the fight reads: the bones from the boss's own tree and the animation
// nodes from the model tree of tokatyu.it3 (DAT_104c0390).
static __forceinline void FindBossNodes(int index)
{
    Node *root = DAT_10db6ee8[index].root;
    DAT_1042d918[BS003_BONE_HEAD] = (int)root->Find("Bip01 Head", 0);
    DAT_1042d918[BS003_BONE_JAW] = (int)root->Find("Bone_ago", 0);
    DAT_1042d918[BS003_BONE_SPINE] = (int)root->Find("Bip01 Spine", 0);
    DAT_1042d918[BS003_BONE_LEFT_TOE] = (int)root->Find("Bip01 L Toe0", 0);
    DAT_1042d918[BS003_BONE_RIGHT_TOE] = (int)root->Find("Bip01 R Toe0", 0);
    DAT_1042d918[BS003_BONE_RIGHT_WING] = (int)root->Find("Bone_r_wing2", 0);
    DAT_1042d918[BS003_BONE_LEFT_WING] = (int)root->Find("Bone_l_wing2", 0);
    DAT_1042d918[BS003_BONE_EYE_ROOT] = (int)root->Find("eyeroot", 0);
    DAT_1021bdf8[index][BS003_NODE_MAP_MOVE] = DAT_104c0390->Find("mapmove", 0);
    DAT_1021bdf8[index][BS003_NODE_BODY_MOVE] = DAT_104c0390->Find("tokamove", 0);
    DAT_1021bdf8[index][BS003_NODE_SIGHT] = DAT_104c0390->Find("tokasiten", 0);
    DAT_1021bdf8[index][BS003_NODE_BREATH_A] = DAT_104c0390->Find("bress1", 0);
    DAT_1021bdf8[index][BS003_NODE_LASER] = DAT_104c0390->Find("laser1", 0);
    DAT_1021bdf8[index][BS003_NODE_CHARGE] = DAT_104c0390->Find("totugeki", 0);
    DAT_1021bdf8[index][BS003_NODE_SHAKE] = DAT_104c0390->Find("yure", 0);
    DAT_1021bdf8[index][BS003_NODE_THUNDER] = DAT_104c0390->Find("rakurai", 0);
    DAT_1021bdf8[index][BS003_NODE_BREATH_B] = DAT_104c0390->Find("tokahika", 0);
    DAT_1021bdf8[index - 1][0] = DAT_104c0390->Find("bress2", 0);
    DAT_1021bdf8[index - 1][2] = DAT_10255f08->Find("mp_307", 0);
}

// The map model follows the "mapmove" node: its matrix goes to the map's two nodes and the map model slot.
static __forceinline void PlaceMapModel(int index, const Matrix4 &mapPose)
{
    DAT_1021bdf8[index - 1][2]->matrix = mapPose;
    DAT_1021bdf8[index - 1][2]->worldMatrix = mapPose;
    DAT_10255f0c->matrix = mapPose;
    DAT_10db6ee8[BS003_MAP_MODEL_SLOT].SetPosition(mapPose._41, mapPose._42, mapPose._43 + BS003_MAP_LIFT);
}

// True when key frame `frame` of animation node `node` is set (the node's translation track).
static __forceinline int HasKey(int index, int node, int frame)
{
    return DAT_1021bdf8[index][node]->extra->tracks[NODE_TRACK_TRANSLATION].HasFrame(frame);
}

// Ends the cut-scene text: restarts the frame timer (FUN_1015c9e0(0xf), then the texture manager's timer).
static __forceinline void RestartFrameTimer()
{
    FUN_1015c9e0(0xf);
    DAT_10836c70.ResetFrameTimer();
}

// Starts one dust effect of the arena shake at `where` after `delay` frames.
static __forceinline void StartShakeDust(int index, int effect, const Vec4 &where, int delay, Matrix4 &pose)
{
    FUN_1001d8b0(index, effect, where, -1, -1, 0, 0, delay, &pose, 0);
}

// Keeps the boss where it is but turns it upright again (the cut-scene hands over to the next state).
static __forceinline void ResetBossRotation(int index)
{
    Vec4 position;
    position.Copy(DAT_10db6ee8[index].root->matrix.GetTranslation());
    DAT_10db6ee8[index].root->matrix.SetIdentity();
    DAT_10db6ee8[index].root->matrix.SetTranslation(position);
}

// Remembers where the player stands as the cut-scene's shot point (integers, as the scene scripts keep them).
static __forceinline void StoreShotPoint(const Vec4 &point)
{
    DAT_10c6356c = (int)point.x;
    DAT_10c63570 = (int)point.y;
    DAT_10c63574 = (int)point.z;
}

// Options the boss's effects start with: its effect parameter, a random size around one and the list.
static __forceinline void InitBossEffectOptions(EffectOptions &options, int index, float size, int list)
{
    options.m_0000 = 0;
    options.m_0004 = DAT_10daaae8[index].stats[STAT_EFFECT_PARAM];
    options.m_0008 = size;
    options.m_000e = list;
}

// 0x100e25f0 (Bs003_Update). One frame of the BS_003 boss in slot `index`: the cut-scene states, the scripted
// movement of the map model, the body and the look point at the boss's frame, and the events the key frames start.
// Returns 0.
int Bs003_Update(int index)
{
    DAT_10daaae8[index].m_0141 = 1;
    DAT_104c02c5 = (unsigned char)index;
    if (DAT_1020b430[index].state < 3)
        DAT_104c02c7 = 100;
    else if (DAT_1020b430[index].state < 7)
        DAT_104c02c7 = 75;
    else
        DAT_104c02c7 = DAT_1020b430[index].state > 8 ? 25 : 50;
    Matrix4 mapPose;
    Matrix4 scratchPose; // working matrix: the node poses and the facing
    Matrix4 bodyPose;
    Vec4 zero;
    Vec4 bodyPos;
    Vec4 sightPos;
    Vec4 mapOffset;
    mapOffset.x = 2150.0f;
    mapOffset.y = 0.0f;
    mapOffset.z = 6400.0f;
    DAT_10db6ee8[index].uniformScale = 0.1f;
    DAT_10db6ee8[index].m_2390 = 0;
    DAT_10db6ee8[index - 1].m_2390 = 0;
    mapPose.SetIdentity();
    DAT_10daaae8[index - 1].m_0141 = 1;
    DAT_10255a88[index] = 0;
    DAT_10daaae8[index].stats[STAT_BUSY] = 1;
    DAT_104c0110 = index;
    Vec4 playerPos;
    Vec4 bossPos;
    playerPos.Copy(DAT_10db6ee8[0].matrix.GetTranslation());
    bossPos.Copy(DAT_10db6ee8[index].matrix.GetTranslation());
    DAT_10db6ee8[index].important = 1;
    (bossPos - playerPos).Length2D();
    float distance = (bossPos - playerPos).Length();
    if (distance >= 2000.0f)
        DAT_1020344c = 1.85f;
    else
        DAT_1020344c = distance * 0.0001f + 1.65f;
    DAT_1101dddc = 150.0f;
    int motionFrame = DAT_10db6ee8[index].motionFrame;
    if (((motionFrame - 5) % 0x1f == 0x1b && motionFrame < 0x5f) ||
        (motionFrame > 0x3e3 && motionFrame < 0x401 && (motionFrame - 0x3e3) % 0x1f == 0x1b) ||
        (motionFrame > 0x401 && motionFrame < 0x41f && (motionFrame - 0x401) % 0x1f == 0x1b))
        FUN_10065b10(index, BS003_SOUND_STEP, 1, 0);

    CharState &state = DAT_1020b430[index];
    if (state.state == BS003_STATE_SETUP)
    {
        if (DAT_10255f08 == 0)
            return 0;
        FindBossNodes(index);
        state.bossFrame = 0;
        state.state = BS003_STATE_WAIT_FOR_LOOKOUT;
        state.bossBeamSlot = -1;
        mapPose = DAT_1021bdf8[index][BS003_NODE_MAP_MOVE]->extra->AnimatedMatrix(0);
        PlaceMapModel(index, mapPose);
        DAT_10802c08[index][0].Fill(0.0f);
        scratchPose = DAT_1021bdf8[index][BS003_NODE_BODY_MOVE]->extra->AnimatedMatrix(state.bossFrame);
        bodyPose = scratchPose * mapPose;
        scratchPose = DAT_1021bdf8[index][BS003_NODE_SIGHT]->extra->AnimatedMatrix(state.bossFrame);
        scratchPose = scratchPose * mapPose;
        bodyPos.Copy(bodyPose.GetTranslation());
        sightPos.Copy(scratchPose.GetTranslation());
        bossPos.Copy(bodyPos);
        DAT_10255160[index][0] = atan2f(sightPos.x - bodyPos.x, sightPos.y - bodyPos.y);
        DAT_10255160[index][1] = DAT_10255160[index][0];
        while (DAT_10255160[index][1] > BS003_PI)
            DAT_10255160[index][1] -= BS003_TWO_PI;
        while (DAT_10255160[index][1] < -BS003_PI)
            DAT_10255160[index][1] += BS003_TWO_PI;
        float rise = sightPos.z - bodyPos.z;
        if (rise > 0.0f)
            scratchPose = RotationX(-(float)acos((sightPos - bodyPos).Length2D() / (sightPos - bodyPos).Length())) *
                     RotationZ(DAT_10255160[index][0]);
        else if (rise < 0.0f)
            scratchPose = RotationX(acosf((sightPos - bodyPos).Length2D() / (sightPos - bodyPos).Length())) *
                     RotationZ(DAT_10255160[index][0]);
        else
            scratchPose = RotationZ(DAT_10255160[index][0]);
        DAT_10db6ee8[index].root->matrix = scratchPose;
        DAT_10daaae8[index].stats[STAT_HEALTH] = DAT_10daaae8[index].stats[STAT_MAX_HEALTH];
        DAT_10daaae8[index - 1].stats[STAT_HEALTH] = DAT_10daaae8[index - 1].stats[STAT_MAX_HEALTH];
        Bs003ApplyVariant(index, 2);
        DAT_10db6ee8[index].m_022c.Fill(0.0f);
    }
    else if (state.state == BS003_STATE_WAIT_FOR_LOOKOUT)
    {
        if (DAT_10c63390 != 0)
        {
            DAT_1032d4b0 = -DAT_104bf8f0 / 30.0f;
            DAT_10c63394 = 1;
            DAT_10c62e50[DAT_10daaae8[index].routeRecord] = 0;
            DAT_10210d30[index] = 0;
            DAT_10db6ee8[index].alpha = 1.0f;
            state.state = BS003_STATE_INTRODUCTION;
            state.bossFrame = -30;
            DAT_104bf8e8 = 0;
            DAT_104bf8ec = 0;
            DAT_104bf8e4 = 30;
        }
        mapPose = DAT_1021bdf8[index][BS003_NODE_MAP_MOVE]->extra->AnimatedMatrix(state.bossFrame);
        PlaceMapModel(index, mapPose);
        scratchPose = DAT_1021bdf8[index][BS003_NODE_BODY_MOVE]->extra->AnimatedMatrix(state.bossFrame);
        bodyPose = scratchPose * mapPose;
        scratchPose = DAT_1021bdf8[index][BS003_NODE_SIGHT]->extra->AnimatedMatrix(state.bossFrame);
        scratchPose = scratchPose * mapPose;
        bodyPos.Copy(bodyPose.GetTranslation());
        sightPos.Copy(scratchPose.GetTranslation());
        DAT_10255160[index][0] = atan2f(sightPos.x - bodyPos.x, sightPos.y - bodyPos.y) - BS003_HALF_PI;
        float rise = sightPos.z - bodyPos.z;
        if (rise > 0.0f)
            scratchPose = RotationX(-(float)acos((sightPos - bodyPos).Length2D() / (sightPos - bodyPos).Length())) *
                     RotationZ(DAT_10255160[index][0]);
        else if (rise < 0.0f)
            scratchPose = RotationX(acosf((sightPos - bodyPos).Length2D() / (sightPos - bodyPos).Length())) *
                     RotationZ(DAT_10255160[index][0]);
        else
            scratchPose = RotationZ(DAT_10255160[index][0]);
        DAT_10db6ee8[index].root->matrix = scratchPose;
    }
    else if (state.state == BS003_STATE_INTRODUCTION)
    {
        if (state.bossFrame == 0)
            FUN_10065b10(index, BS003_SOUND_ROAR, 1, 0);
        state.bossFrame++;
        if (state.bossFrame == 0x352)
        {
            FUN_1000da40(0, 100, 30);
            DAT_104c00c8 = 1;
        }
        else if (state.bossFrame == 900)
            state.state = BS003_STATE_SPEECH_ONE;
    }
    else if (state.state == BS003_STATE_SPEECH_ONE)
    {
        if (DAT_104c00d0 == 0)
        {
            StoreShotPoint(playerPos);
            if (DAT_10c64f8c == 0)
            {
                FUN_1000da40(0, 0, 0);
                FUN_100cc1d0("houdai0.txt", DAT_10c6476c);
            }
            FUN_1015c9e0(0xf);
            DAT_10836c70.ResetFrameTimer();
            DAT_104c00c8 = 0;
            state.state = BS003_STATE_FIRST_FORM;
            state.bossFrame = 0x8fc;
            ResetBossRotation(index);
            DAT_10daaae8[index].stats[STAT_HEALTH] += DAT_10daaae8[index].stats[STAT_MAX_HEALTH] / -3;
        }
    }
    else if (state.state == BS003_STATE_FIRST_FORM)
    {
        if (state.bossFrame == 0x8fc)
        {
            RestartFrameTimer();
            FUN_10034920(index, 1);
            FUN_1000da40(0, 0, 0x1e);
            playerPos.x = (float)DAT_10c6356c;
            playerPos.y = (float)DAT_10c63570;
            playerPos.z = (float)DAT_10c63574;
            DAT_10db6ee8[0].SetPosition(2587.0f, 0.0f, 6525.0f);
            DAT_104c00c8 = 0;
            DAT_10db6ee8[index].m_0294 = 0;
            DAT_10db6ee8[index].PlayMotion(10, 1, 0, 1.0f);
            state.bossFrame++;
        }
        else if (state.bossFrame == 0xea6)
        {
            FUN_1000da40(0, 100, 30);
            DAT_104c00c8 = 1;
            state.bossFrame++;
        }
        else
        {
            if (state.bossFrame == 0xed8)
                state.state = BS003_STATE_SPEECH_TWO;
            state.bossFrame++;
        }
    }
    else if (state.state == BS003_STATE_SPEECH_TWO)
    {
        if (DAT_104c00d0 == 0)
        {
            StoreShotPoint(playerPos);
            if (DAT_10c64f8c == 0)
            {
                FUN_1000da40(0, 0, 0);
                FUN_100cc1d0("houdai2.txt", DAT_10c6476c);
            }
            FUN_1015c9e0(0xf);
            DAT_10836c70.ResetFrameTimer();
            for (int shard = 0; shard < BS003_THROWN_SHARDS; shard++)
                DAT_10868838[index - 1][shard * 2 + 0]._24 = 0.0f;
            DAT_104c00c8 = 0;
            state.state = BS003_STATE_SECOND_FORM;
            state.bossFrame = 0xf3c;
            ResetBossRotation(index);
        }
    }
    else if (state.state == BS003_STATE_SECOND_FORM)
    {
        if (state.bossFrame == 0xf3c)
        {
            RestartFrameTimer();
            Bs003ApplyVariant(index, 4);
            FUN_1000da40(0, 0, 0x1e);
            playerPos.x = (float)DAT_10c6356c;
            playerPos.y = (float)DAT_10c63570;
            playerPos.z = (float)DAT_10c63574;
            DAT_10db6ee8[0].SetPosition(2587.0f, 0.0f, 6525.0f);
            DAT_104c00c8 = 0;
            DAT_10db6ee8[index].PlayMotion(10, 1, 0, 1.0f);
            DAT_10daaae8[index].stats[STAT_HEALTH] += DAT_10daaae8[index].stats[STAT_MAX_HEALTH] / -3;
            DAT_10db6ee8[index].m_0294 = 0;
            state.bossFrame++;
        }
        else if (state.bossFrame == 0x1612)
        {
            FUN_1000da40(0, 100, 30);
            DAT_104c00c8 = 1;
            for (int slot = BS003_PEOPLE_FIRST; slot < BS003_PEOPLE_END; slot++)
                if (DAT_10daaae8[slot].kind == 0)
                    DAT_10daaae8[slot].stats[STAT_HEALTH] = 0;
            state.bossFrame++;
        }
        else
        {
            if (state.bossFrame == 0x1644)
            {
                state.state = BS003_STATE_SPEECH_THREE;
                state.bossFrame = 0x1644;
                DAT_104c00c8 = 0;
            }
            state.bossFrame++;
        }
    }
    else if (state.state == BS003_STATE_SPEECH_THREE)
    {
        if (DAT_104c00d0 == 0)
        {
            DAT_104c00c8 = 0;
            StoreShotPoint(playerPos);
            if (DAT_10c64f8c == 0)
            {
                FUN_1000da40(0, 0, 0);
                FUN_100cc1d0("houdai3.txt", DAT_10c6476c);
            }
            FUN_1015c9e0(0xf);
            DAT_10836c70.ResetFrameTimer();
            state.state = BS003_STATE_THIRD_FORM;
            state.bossFrame = 0x1644;
            ResetBossRotation(index);
        }
    }
    else if (state.state == BS003_STATE_THIRD_FORM && DAT_104c00d0 == 0)
    {
        Bs003ApplyVariant(index, 3);
        RestartFrameTimer();
        DAT_10daaae8[index].stats[STAT_HEALTH] = 0;
    }

    if (DAT_104bfe6c == 0)
    {
        int frame = (state.bossFrame > 0 || state.state >= 100) ? state.bossFrame : 0;
        mapPose = DAT_1021bdf8[index][BS003_NODE_MAP_MOVE]->extra->AnimatedMatrix(frame);
        Vec4 &lookPoint = DAT_10802bb8[index][0];
        lookPoint.Copy(DAT_118e69e8);
        if ((lookPoint - mapPose.GetTranslation()).Length2D() > 2700.0f)
        {
            Vec4 offset;
            (lookPoint - mapPose.GetTranslation()).Length2D();
            offset.Copy(lookPoint - mapPose.GetTranslation());
            float around = atan2f(offset.x, offset.y) + BS003_PI;
            offset.Fill(0.0f);
            offset.z = -2700.0f;
            offset.RotateZ(-around);
            float reach = ((offset + mapPose.GetTranslation()) - playerPos).Length2D();
            offset.z = reach / 780.0f * 140.0f + playerPos.z - mapPose._43;
            lookPoint.Copy(offset + mapPose.GetTranslation());
            DAT_118e69e8.Copy(lookPoint * 0.5f + DAT_118e69e8 * 0.5f);
            DAT_1020344c = (lookPoint - DAT_118e6cb8).Length2D() / 780.0f;
            if (DAT_1020344c > 1.85f)
                DAT_1020344c = 1.85f;
        }
        if (state.state > BS003_STATE_LAST_SCENE_STATE)
            return 0;
        PlaceMapModel(index, mapPose);
        // the body and look-point poses use the boss's frame, or frame 0 before the boss's animation starts
        if (state.bossFrame > 0)
            scratchPose = DAT_1021bdf8[index][BS003_NODE_BODY_MOVE]->extra->AnimatedMatrix(state.bossFrame);
        else
            scratchPose = DAT_1021bdf8[index][BS003_NODE_BODY_MOVE]->extra->AnimatedMatrix(0);
        bodyPose = scratchPose * mapPose;
        if (state.bossFrame > 0)
            scratchPose = DAT_1021bdf8[index][BS003_NODE_SIGHT]->extra->AnimatedMatrix(state.bossFrame);
        else
            scratchPose = DAT_1021bdf8[index][BS003_NODE_SIGHT]->extra->AnimatedMatrix(0);
        scratchPose = scratchPose * mapPose;
        bodyPos.Copy(bodyPose.GetTranslation());
        sightPos.Copy(scratchPose.GetTranslation());
        DAT_10255160[index][0] = atan2f(sightPos.x - bodyPos.x, sightPos.y - bodyPos.y) - BS003_HALF_PI;
        float rise = sightPos.z - bodyPos.z;
        float pitch;
        if (rise > 0.0f)
            pitch = (float)acos((sightPos - bodyPos).Length2D() / (sightPos - bodyPos).Length());
        else if (rise < 0.0f)
            pitch = -acosf((sightPos - bodyPos).Length2D() / (sightPos - bodyPos).Length());
        else
            pitch = 0.0f;
        DAT_10db6ee8[index].root->matrix = RotationX(pitch) * RotationZ(DAT_10255160[index][0]);
        DAT_10db6ee8[index].targetHeading = -BS003_HALF_PI;
        DAT_10db6ee8[index].heading = -BS003_HALF_PI;
    }

    DAT_10255160[index][0] = FoldHeading(DAT_10255160[index][0]);
    float turn = DAT_10255160[index][0] - DAT_10255160[index][1];
    if (turn > BS003_PI)
        turn -= BS003_TWO_PI;
    else if (turn < -BS003_PI)
        turn += BS003_TWO_PI;
    int playing = DAT_10db6ee8[index].motionFrame;
    if (turn > BS003_LEVEL_ANGLE)
    {
        if ((state.bossPose == 0 || state.bossPose == 2) && (playing - 5) % BS003_TURN_PERIOD == 0)
        {
            state.bossPose = 1;
            DAT_10db6ee8[index].PlayMotion(0x10, 0, 5, 1.0f);
        }
    }
    else if (turn < -BS003_LEVEL_ANGLE)
    {
        if ((state.bossPose == 0 || state.bossPose == 1) && (playing - 5) % BS003_TURN_PERIOD == 0)
        {
            state.bossPose = 2;
            DAT_10db6ee8[index].PlayMotion(0x11, 0, 5, 1.0f);
        }
    }
    else if ((state.bossPose == 0 || state.bossPose == 1) && (playing - 9) % BS003_TURN_PERIOD == 0)
        state.bossPose = 0;
    DAT_10255160[index][1] = DAT_10255160[index][0];

    if (HasKey(index, BS003_NODE_BREATH_A, state.bossFrame) && state.bossFrame > 0)
    {
        int motion;
        if (state.state < 5)
        {
            state.bossPose = 2;
            motion = 0xc;
        }
        else
        {
            motion = 0x1b;
            state.bossPose = state.state < 7 ? 3 : 4;
        }
        DAT_10db6ee8[index].PlayMotion(motion, 0, 5, 1.0f);
    }

#define BEAM_SLOT DAT_10f08880[state.bossBeamSlot]  // re-read at every use, as the original does
    if (HasKey(index, BS003_NODE_LASER, state.bossFrame) && state.bossFrame > 0 && state.bossBreathHeld == 0)
    {
        // The laser leaves the eye root and aims at the boss's own position, raised to the beam height.
        Matrix4 muzzle;
        Vec4 mouth;
        Vec4 eyeAt;
        Vec4 aim;
        EffectOptions options;
        mouth.Copy(bossPos);
        mouth.z = BS003_BEAM_Z;
        eyeAt.Copy(Bs003Bone(BS003_BONE_EYE_ROOT)->worldMatrix.GetTranslation());
        aim.Copy(bossPos - eyeAt);
        if (eyeAt.z < mouth.z)
            muzzle = RotationX(acosf(aim.Length2D() / aim.Length())) * RotationZ(atan2f(aim.x, aim.y) + BS003_PI);
        else
            muzzle = RotationX(-acosf(aim.Length2D() / aim.Length())) * RotationZ(atan2f(aim.x, aim.y) + BS003_PI);
        muzzle.SetTranslation(eyeAt);
        options.m_0004 = DAT_10daaae8[index].stats[STAT_EFFECT_PARAM];
        options.m_0000 = 0;
        int beam = FUN_10034f70(&DAT_10db6ee8[0].matrix, 0.0f, 0.0f, -(DAT_10db6ee8[0].matrix._43 - mouth.z), 0x32);
        aim.Fill(0.0f);
        mouth.z = BS003_BEAM_Z;
        FUN_1001d8b0(index, 0x606, aim, -1, -1, &Bs003Bone(BS003_BONE_EYE_ROOT)->worldMatrix, (int)&DAT_10f08880[beam], 0,
                     &muzzle, 0);
        if (state.state < 7)
        {
            FUN_1001d8b0(index, 0x608, mouth, -1, -1, 0, 0, 0, 0, &options);
            FUN_10054550(BS003_SOUND_BREATH_HEAD, 0xf, &mouth);
        }
        else
        {
            // The third form's beam is a slot that sweeps: its marker starts at the eye, its step points away from
            // the boss's side of the eye (40 units a frame) and the marker lives 50 frames.
            Vec4 eye;
            Vec4 from;
            Vec4 step;
            state.bossBeamSlot = beam;
            eye.Copy(Bs003Bone(BS003_BONE_EYE_ROOT)->worldMatrix.GetTranslation());
            from.Copy(bossPos);
            step.x = from.x - eye.x;
            step.z = 0.0f;
            step.y = from.y - eye.y;
            step.Normalized3();
            float distance = (eye - from).Length2D();
            if (((eye - from) - step).Length2D() < distance)
                step.Copy(step * -1.0f);
            step.Copy(step * 40.0f);
            BEAM_SLOT._11 = eye.x;
            BEAM_SLOT._12 = eye.y;
            BEAM_SLOT._13 = BS003_MARKER_Z;
            eye.z = BS003_MARKER_Z;
            BEAM_SLOT.SetTranslation(eye);
            BEAM_SLOT._14 = 50.0f;
            BEAM_SLOT._21 = step.x;
            BEAM_SLOT._22 = step.y;
        }
        FUN_1003ad20(BS003_SOUND_BEAM, &mouth, BS003_SOUND_VOLUME);
    }

    if (HasKey(index, BS003_NODE_CHARGE, state.bossFrame) && state.bossFrame > 0)
    {
        if (state.bossFlameOn == 0)
        {
            FUN_10065b10(index, BS003_SOUND_FLAME_ON, 1, 0);
            FUN_10065b10(index, BS003_SOUND_FLAME_ON_B, 1, 0);
            state.bossFlameOn = 1;
            DAT_10db6ee8[index].PlayMotion(0x18, 0, 5, 1.0f);
        }
        else
        {
            state.bossFlameOn = 0;
            DAT_10db6ee8[index].PlayMotion(0x1a, 0, 5, 1.0f);
        }
    }

    if (HasKey(index, BS003_NODE_SHAKE, state.bossFrame) && state.bossFrame > 0)
    {
        FUN_1016b230("\x33\x83\x92?\x82\xe0\x82\xa4\x93\x6e\x82\xc1\x82\xbd\x82\xbe\x81\x49");
        FUN_10055ee0();
        FUN_10065b10(index, BS003_SOUND_SHAKE, 1, 0);
        Vec4 none;
        Matrix4 at;
        at.SetIdentity();
        at.SetTranslation(Bs003Bone(BS003_BONE_SPINE)->Find("Bip01 Neck", 0)->worldMatrix.GetTranslation());
        at.translation.z = 6480.0f;
        if ((at.GetTranslation() - none).Length2D() < 600.0f)
        {
            none.Fill(0.0f);
            StartShakeDust(index, 0x44c, none, 0, at);
            StartShakeDust(index, 0x44d, none, 0, at);
            StartShakeDust(index, 0x44f, none, 0, at);
            StartShakeDust(index, 0x44c, none, 5, at);
            StartShakeDust(index, 0x44d, none, 5, at);
            StartShakeDust(index, 0x44f, none, 5, at);
            StartShakeDust(index, 0x44c, none, 10, at);
            StartShakeDust(index, 0x44d, none, 10, at);
            StartShakeDust(index, 0x44f, none, 10, at);
        }
    }

    if (state.bossPose == 0)
    {
        Playback *motion = DAT_10db6ee8[index].motion;
        if ((motion->layer < 0x18 || motion->layer > 0x1b) && (motion->nextLayer < 0x18 || motion->nextLayer > 0x1b))
            DAT_10db6ee8[index].PlayMotion(10, 0, 5, 1.0f);
    }

    if (state.bossPose == 2)
    {
        if (DAT_10db6ee8[index].motionFrame == 0x4f)
        {
            Vec4 hitPoint;
            Matrix4 hitMatrix;
            EffectOptions options;
            hitPoint.Copy(Bs003Bone(BS003_BONE_JAW)->worldMatrix.GetTranslation());
            hitMatrix.SetIdentity();
            hitMatrix = RotationX(-0.1f) * RotationZ(DAT_10255160[index][0] - BS003_HALF_PI);
            hitMatrix.SetTranslation(hitPoint);
            options.m_0004 = DAT_10daaae8[index].stats[STAT_EFFECT_PARAM];
            options.m_0000 = 0;
            hitPoint.Fill(0.0f);
            FUN_1001d8b0(index, 10000, hitPoint, -1, -1, &Bs003Bone(BS003_BONE_JAW)->worldMatrix, 0, 0, &hitMatrix,
                         &options);
            FUN_10065b10(index, BS003_SOUND_BLAST, 1, 0);
        }
        else if (DAT_10db6ee8[index].motionFrame == 0x5e)
        {
            state.bossPose = 0;
            DAT_10db6ee8[index].PlayMotion(10, 0, 0, 1.0f);
        }
    }
    else if (state.bossPose == 3)
    {
        if (DAT_10db6ee8[index].motionFrame == 0x460)
        {
            Vec4 hitPoint;
            Vec4 spawn;
            Matrix4 hitMatrix;
            EffectOptions options;
            hitPoint.Copy(Bs003Bone(BS003_BONE_JAW)->worldMatrix.GetTranslation());
            hitMatrix.SetIdentity();
            hitMatrix = RotationX(-0.1f) * RotationZ(DAT_10255160[index][0] - BS003_HALF_PI);
            hitMatrix.SetTranslation(hitPoint);
            options.m_0004 = DAT_10daaae8[index].stats[STAT_EFFECT_PARAM];
            options.m_0000 = 0;
            DAT_10868838[index - 1][0].SetIdentity();
            DAT_10868838[index - 1][0].SetTranslation(hitPoint);
            DAT_10868838[index - 1][1].SetIdentity();
            DAT_10868838[index - 1][1].SetTranslation(hitPoint);
            spawn.x = BS003_ARENA_X;
            spawn.y = 0.0f;
            spawn.z = 6600.0f;
            float angle = (float)(FUN_1013f880() % 0x168) / 180.0f * 3.14159f;
            hitPoint.x = 0.0f;
            hitPoint.y = -600.0f;
            hitPoint.z = 0.0f;
            hitPoint.RotateZ(-angle);
            spawn.Copy(spawn + hitPoint);
            DAT_10868838[index - 1][2] = RotationZ(angle + BS003_PI);
            DAT_10868838[index - 1][2].SetTranslation(spawn);
            FUN_1001d8b0(index, 0x6b9, hitPoint, -1, -1, &DAT_10868838[index - 1][0], 0, 0, &hitMatrix, &options);
            FUN_1001d8b0(index, 0x6b9, hitPoint, -1, -1, &DAT_10868838[index - 1][1], 0, 0, &hitMatrix, &options);
            DAT_10868838[index - 1][0]._11 = (DAT_10868838[index - 1][2]._41 - DAT_10868838[index - 1][0]._41) / 60.0f;
            DAT_10868838[index - 1][0]._12 = (DAT_10868838[index - 1][2]._42 - DAT_10868838[index - 1][0]._42) / 60.0f;
            DAT_10868838[index - 1][0]._13 = (DAT_10868838[index - 1][2]._43 - DAT_10868838[index - 1][0]._43) / 60.0f;
            DAT_10868838[index - 1][1]._11 = ((BS003_ARENA_X - (DAT_10868838[index - 1][2]._41 - BS003_ARENA_X)) - DAT_10868838[index - 1][1]._41) / 60.0f;
            DAT_10868838[index - 1][1]._12 = (-DAT_10868838[index - 1][2]._42 - DAT_10868838[index - 1][1]._42) / 60.0f;
            state.bossRockFrames = 180;
            DAT_10868838[index - 1][1]._13 = (DAT_10868838[index - 1][2]._43 - DAT_10868838[index - 1][1]._43) / 60.0f;
            FUN_10065b10(index, BS003_SOUND_THUNDER, 1, 0);
        }
        else if (DAT_10db6ee8[index].motionFrame == 0x469)
        {
            state.bossPose = 0;
            DAT_10db6ee8[index].PlayMotion(10, 0, 0, 1.0f);
        }
    }

    if (state.bossBeamSlot > -1)
    {
        // The slot's first row holds the beam marker (x, y, z and the frames left), its second row the marker's step.
        // The beam's marker advances along its heading; the slot's translation is where the line from the eye
        // through the marker meets the ground (BS003_GROUND_Z), and the marker itself decides the rock effects.
        Vec4 previous;
        Vec4 marker;
        Vec4 ground;
        Vec4 eye;
        eye.Copy(Bs003Bone(BS003_BONE_EYE_ROOT)->worldMatrix.GetTranslation());
        previous.Copy(BEAM_SLOT.GetTranslation());
        marker.z = BEAM_SLOT._13;
        BEAM_SLOT._11 = marker.x = BEAM_SLOT._21 + BEAM_SLOT._11;
        ground.z = BS003_GROUND_Z;
        BEAM_SLOT._12 = marker.y = BEAM_SLOT._22 + BEAM_SLOT._12;
        float reach = (eye.z - BS003_GROUND_Z) / (eye.z - BS003_MARKER_Z);
        ground.x = (eye.x - marker.x) * reach;
        ground.y = (eye.y - marker.y) * reach;
        ground.x = eye.x - ground.x;
        ground.y = eye.y - ground.y;
        BEAM_SLOT.SetTranslation(ground);
        marker.x = marker.x - BS003_ARENA_X;
        ground.Copy(marker);
        if (ground.Length2D() < 500.0f && (int)BEAM_SLOT._14 % 5 == 0)
        {
            Matrix4 pose;
            EffectOptions options;
            ground.x = ground.x + BS003_ARENA_X;
            options.m_0004 = DAT_10daaae8[index].stats[STAT_EFFECT_PARAM];
            options.m_0000 = 0;
            ground.z = BS003_BEAM_Z;
            pose.SetIdentity();
            pose.SetTranslation(ground);
            ground.Fill(0.0f);
            FUN_1001d8b0(index, 0x69d, ground, -1, -1, 0, 0, 0, &pose, &options);
            FUN_1001d8b0(index, 0x138a, ground, -1, -1, 0, 0, 5, &pose, &options);
            FUN_1001d8b0(index, 0x138a, ground, -1, -1, 0, 0, 10, &pose, &options);
            FUN_1001d8b0(index, 0x138a, ground, -1, -1, 0, 0, 15, &pose, &options);
            FUN_1001d8b0(index, 0x138a, ground, -1, -1, 0, 0, 20, &pose, &options);
            FUN_1001d8b0(index, 0x138a, ground, -1, -1, 0, 0, 20, &pose, &options);
            FUN_1003ad20(0x2e6, &pose.GetTranslation(), BS003_SOUND_VOLUME);
        }
        BEAM_SLOT._14 -= 1.0f;
        if (BEAM_SLOT._14 < 1.0f)
            state.bossBeamSlot = -1;
    }
#undef BEAM_SLOT

    if (state.bossRockFrames > 0)
    {
        if (state.bossRockFrames > 0x78)
        {
            DAT_10868838[index - 1][0].translation.x += DAT_10868838[index - 1][0]._11;
            DAT_10868838[index - 1][0].translation.y += DAT_10868838[index - 1][0]._12;
            DAT_10868838[index - 1][0].translation.z += DAT_10868838[index - 1][0]._13;
            DAT_10868838[index - 1][1].translation.x += DAT_10868838[index - 1][1]._11;
            DAT_10868838[index - 1][1].translation.y += DAT_10868838[index - 1][1]._12;
            DAT_10868838[index - 1][1].translation.z += DAT_10868838[index - 1][1]._13;
        }
        else if (state.bossRockFrames == 0x5a)
        {
            Vec4 none;
            EffectOptions options;
            options.m_0004 = DAT_10daaae8[index].stats[STAT_EFFECT_PARAM];
            options.m_0000 = 0;
            options.m_0008 = (float)(FUN_1013f880() % 200) * 0.01f + 0.9f;
            options.m_000e = 5;
            DAT_10868838[index - 1][2].SetTranslation(DAT_10868838[index - 1][0].GetTranslation());
            FUN_1001d8b0(index, 0x6c0, none, -1, -1, 0, (int)&DAT_10868838[index - 1][1], 0, &DAT_10868838[index - 1][0], &options);
            FUN_1003ad20(0x28a, &DAT_10868838[index - 1][1].GetTranslation(), BS003_SOUND_VOLUME);
            FUN_1003ad20(0x28a, &DAT_10868838[index - 1][0].GetTranslation(), BS003_SOUND_VOLUME);
        }
        else if (state.bossRockFrames > 10 && state.bossRockFrames < 0x55 && state.bossRockFrames % 10 == 0)
        {
            Vec4 none;
            FUN_1001d8b0(index, 0x6bd, none, -1, -1, &DAT_10868838[index - 1][1], 0, 0, &DAT_10868838[index - 1][2], 0);
        }
        state.bossRockFrames--;
    }

    if (state.state > 6)
    {
        for (int shard = 0; shard < BS003_THROWN_SHARDS; shard++)
        {
            Matrix4 &piece = DAT_10868838[index][shard + 1];
            if (piece._14 > 1.0f)
            {
                piece._14 -= 1.0f;
                if (piece._14 <= 89.0f)
                {
                    if (piece._14 == 60.0f || piece._14 == 30.0f)
                    {
                        Vec4 awayFromPlayer;
                        Vec4 none;
                        EffectOptions options;
                        Matrix4 spin;
                        options.m_0004 = DAT_10daaae8[index].stats[STAT_EFFECT_PARAM];
                        options.m_0000 = 0;
                        options.m_0008 = (float)(FUN_1013f880() % 0x14) * 0.01f + 0.9f;
                        options.m_000e = 5;
                        awayFromPlayer.Copy(playerPos - piece.GetTranslation());
                        for (int spread = -2; spread < 3; spread++)
                        {
                            spin = RotationX(BS003_FLAME_PITCH) * RotationZ(atan2f(awayFromPlayer.x, awayFromPlayer.y) + (float)spread * 0.1f + BS003_PI);
                            spin.SetTranslation(piece.GetTranslation());
                            DAT_10daaa80.Start(0x6c2, none, -1, -1, 0, 0, 0, &spin, &options,
                                               &DAT_10219770[index]);
                        }
                        FUN_1003ad20(BS003_SOUND_SHARD_LANDING, &spin.GetTranslation(), BS003_SOUND_VOLUME);
                    }
                }
                else
                {
                    piece.translation.x += piece._11;
                    piece.translation.y += piece._12;
                    piece.translation.z += piece._13;
                }
            }
        }
    }

    if (state.bossFlameOn != 0)
    {
        // The flame leaves the eye root, a little in front of it along the boss's heading, and is stored in the
        // boss's first effect matrix so the spray follows it.
        Vec4 flameAt;
        flameAt.Fill(0.0f);
        flameAt.z = -310.0f;
        flameAt.RotateX(BS003_FLAME_PITCH);
        flameAt.RotateZ(BS003_HALF_PI - DAT_10255160[index][0]);
        flameAt.Copy(flameAt + Bs003Bone(BS003_BONE_EYE_ROOT)->worldMatrix.GetTranslation());
        Matrix4 &flameMatrix = DAT_10868838[index][0];
        flameMatrix.SetIdentity();
        flameMatrix.SetTranslation(flameAt);
        if (state.bossFrame % 5 == 0)
        {
            Matrix4 spray;
            EffectOptions options;
            options.m_0004 = DAT_10daaae8[index].stats[STAT_EFFECT_PARAM];
            options.m_0000 = 0;
            options.settings[0] = 1;
            spray = RotationX(BS003_FLAME_PITCH) * RotationZ(DAT_10255160[index][0] - BS003_HALF_PI);
            spray.SetTranslation(flameAt);
            flameAt.Fill(0.0f);
            DAT_10daaa80.Start(0x4e2, flameAt, -1, -1, &flameMatrix, 0, 0, &spray, &options, &DAT_10219770[index]);
        }
        EffectOptions options;
        options.m_0004 = DAT_10daaae8[index].stats[STAT_EFFECT_PARAM];
        options.m_0000 = 0;
        options.m_000e = 5;
        flameAt.Fill(0.0f);
        Node *bodyRoot = DAT_10db6ee8[index].root->Find("Bip01", 0);
        DAT_10daaa80.Start(0x4e7, flameAt, -1, -1, &bodyRoot->worldMatrix, 0, 0, 0, &options, &DAT_10219770[index]);
    }

    if (state.state > 4)
    {
        state.bossBlastTimer++;
        if (state.bossBlastTimer == 300)
            state.bossBlastTimer = 0;
        if (state.bossBlastTimer % 3 == 0)
        {
            Matrix4 at;
            Vec4 burstAt;
            int bone[3];
            do
            {
                bone[0] = FUN_1013f880() % 7;
                bone[1] = FUN_1013f880() % 7;
                bone[2] = FUN_1013f880() % 7;
            } while (bone[0] == bone[1] || bone[0] == bone[2]);
            for (int pick = 0; pick < 3; pick++)
            {
                burstAt.Copy(Bs003Bone(bone[pick])->worldMatrix.GetTranslation());
                at.SetIdentity();
                at.SetTranslation(burstAt);
                burstAt.Fill(0.0f);
                if (state.state < 7)
                    DAT_10daaa80.Start(0x4e6, burstAt, -1, -1, &Bs003Bone(bone[pick])->worldMatrix, 0, 0, &at, 0,
                                       &DAT_10219770[index]);
                else if (state.state < 9)
                    DAT_10daaa80.Start(0x138a, burstAt, -1, -1, &Bs003Bone(bone[pick])->worldMatrix, 0, 0, &at, 0,
                                       &DAT_10219770[index]);
            }
        }
    }

    if (HasKey(index, BS003_NODE_THUNDER, state.bossFrame + 0x1e) && state.bossFrame > 0 && state.state < 7)
    {
        int shard = 1;
        while (shard < BS003_SHARD_COUNT && DAT_10868838[index][shard]._14 >= 0.9f)
            shard++;
        if (shard != BS003_SHARD_COUNT)
        {
            Matrix4 &piece = DAT_10868838[index][shard];
            piece.SetIdentity();
            piece.SetTranslation(DAT_1021bdf8[index][BS003_NODE_THUNDER]->extra->AnimatedMatrix(state.bossFrame + 0x1e).GetTranslation());
            piece.translation.z = 4540.0f;
            piece._14 = 120.0f;
            piece._24 = 1.0f;
            DAT_104c4bd8[5 - shard].Copy(
                piece.GetTranslation() -
                DAT_1021bdf8[index][BS003_NODE_MAP_MOVE]->extra->AnimatedMatrix(state.bossFrame + 0x1e).GetTranslation());
            FUN_10054550(0x2f7, 0x1e, &piece.GetTranslation());
            Vec4 none;
            EffectOptions options;
            options.m_0004 = DAT_10daaae8[index].stats[STAT_EFFECT_PARAM];
            options.m_0000 = 0;
            options.m_0008 = (float)(FUN_1013f880() % 10) * 0.02f + 1.0f;
            options.m_000e = 0;
            DAT_10daaa80.Start(0x6b1, none, -1, -1, &piece, 0, 0, 0, &options, &DAT_10219770[index]);
        }
    }

    if (HasKey(index, BS003_NODE_BREATH_B, state.bossFrame) && state.bossFrame > 0)
    {
        if (state.state == BS003_STATE_FIRST_FORM)
        {
            Matrix4 headMatrix;
            Vec4 none;
            headMatrix.SetIdentity();
            headMatrix.SetTranslation(Bs003Bone(BS003_BONE_HEAD)->worldMatrix.GetTranslation());
            DAT_10daaa80.Start(0x6b8, none, -1, -1, &Bs003Bone(BS003_BONE_HEAD)->worldMatrix, 0, 0, &headMatrix, 0,
                               &DAT_10219770[index]);
            DAT_10daaa80.Start(0x6b8, none, -1, -1, &Bs003Bone(BS003_BONE_HEAD)->worldMatrix, 0, 10, &headMatrix, 0,
                               &DAT_10219770[index]);
        }
        else if (state.state == BS003_STATE_SECOND_FORM)
        {
            // A free shard is thrown from the head towards a random point of the arena's rim; its step is the
            // way there in 30 frames.
            Vec4 step;
            for (int shard = 0; shard < BS003_THROWN_SHARDS; shard++)
            {
                Matrix4 &piece = DAT_10868838[index][shard + 1];
                if (piece._14 < 1.0f)
                {
                    piece.SetIdentity();
                    piece.SetTranslation(Bs003Bone(BS003_BONE_HEAD)->worldMatrix.GetTranslation());
                    step.x = BS003_ARENA_X;
                    step.y = 0.0f;
                    step.Copy(step - piece.GetTranslation());
                    float towardsArena = atan2f(step.x, step.y) + BS003_PI;
                    step.x = 0.0f;
                    step.y = -800.0f;
                    step.RotateZ((float)(FUN_1013f880() % 0xb4) / 180.0f * 3.141593f - (towardsArena + BS003_FLAME_PITCH));
                    step.x = step.x + BS003_ARENA_X;
                    step.z = 6600.0f;
                    step.Copy(step - piece.GetTranslation());
                    step.Copy(step.Divided(30.0f));
                    piece._11 = step.x;
                    piece._12 = step.y;
                    piece._13 = step.z;
                    piece._14 = 120.0f;
                    step.Fill(0.0f);
                    DAT_10daaa80.Start(0x6c1, step, -1, -1, &piece, 0, 0, 0, 0, &DAT_10219770[index]);
                    DAT_10daaa80.Start(0x6b8, step, -1, -1, 0, 0, 0, &piece, 0, &DAT_10219770[index]);
                    FUN_10065b10(index, BS003_SOUND_SHARD, 1, 0);
                    break;
                }
            }
        }
    }

    for (int shard = 0; shard < BS003_SHARD_COUNT; shard++)
    {
        Matrix4 &piece = DAT_10868838[index][shard];
        Vec4 &drift = DAT_104c4bd8[5 - shard];
        if (piece._14 > 0.9f && state.state < 7)
        {
            piece.translation.x = mapPose.translation.x + drift.x;
            piece.translation.y = mapPose.translation.y + drift.y;
            piece.translation.z = mapPose.translation.z + drift.z;
            piece._14 -= 1.0f;
            if (piece._24 == 1.0f && (int)piece._14 % 6 == 5)
            {
                Vec4 spot;
                spot.x = BS003_ARENA_X;
                spot.z = BS003_MARKER_Z;
                if ((piece.GetTranslation() - spot).Length2D() < 400.0f)
                {
                    spot.x = piece.translation.x;
                    spot.y = piece.translation.y;
                    spot.z = BS003_BEAM_Z;
                    Matrix4 at;
                    at.SetIdentity();
                    at.SetTranslation(spot);
                    spot.Fill(0.0f);
                    DAT_10daaa80.Start(0x6b5, spot, -1, -1, 0, 0, 0, &at, 0, &DAT_10219770[index]);
                }
            }
        }
    }
    Vec4 &follow = DAT_10802c08[index][0];
    sightPos.Copy(bodyPos - bossPos);
    bodyPos.Copy(sightPos * 0.9f + follow * 0.1f);
    follow.Copy(bodyPos);
    DAT_10db6ee8[index].SetPosition(bodyPos.x + bossPos.x, bodyPos.y + bossPos.y, bodyPos.z + bossPos.z);
    return 0;
}
