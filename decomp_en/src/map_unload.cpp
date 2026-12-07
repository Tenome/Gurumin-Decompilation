// Releasing the per-map data when a map is left or the game is reset (called by Game_Reset, Game_Startup and the
// map loader): the map's object records, models and textures are freed and every per-map table is cleared.
// EN build; ported from the matched JP source decomp/src/map_unload.cpp (0x10023d30).

#include <string.h>

#include "camera.h"
#include "char_shots.h"
#include "collide_regions.h"
#include "doppler_loops.h"
#include "engine_memory.h"
#include "group_tables.h"
#include "hover_watcher.h"
#include "map_vars.h"
#include "node.h"
#include "npc_greet.h"
#include "npc_hover_carrier.h"
#include "region_view.h"
#include "scene_tables.h"
#include "shaga.h"
#include "sound_delayed.h"
#include "status_panel.h"
#include "swing_platform.h"
#include "texture_mgr.h"
#include "vec4.h"
#include "wave_update.h"

// Pictures and windows: the texture slots are freed with the force flag.
const int TEXTURE_RELEASE_FORCE = 1;
// Slots the map's texture globals hold when nothing is loaded.
const int TEXTURE_SLOT_NONE = -1;
// Vectors of a shot slot cleared with it: the position and the last step.
const int SHOT_CLEARED_VECTORS = 2;

// Map_Unload (EN 0x6cbad0, JP 0x10023d30). Frees the map object records, the held models and their data, resets the
// per-map matrices and vectors to identity and zero, clears the per-map tables, the character states and last
// positions, and releases the two map textures. Returns 0.
extern "C" int Map_Unload(void)
{
    int i;
    if (g_mapRegions != 0)
    {
        for (i = 0; i < g_mapRegionCount; i++)
        {
            g_engineFree(g_mapRegions[i].vertices);
            g_engineFree(g_mapRegions[i].points);
            g_engineFree(g_mapRegions[i].buffer0004);
            g_mapRegions[i].vertices = 0;
            g_mapRegions[i].points = 0;
            g_mapRegions[i].buffer0004 = 0;
        }
        g_engineFree(g_mapRegions);
        g_mapRegions = 0;
    }
    if (g_markerFree != 0)
    {
        g_engineFree(g_markerFree);
        g_markerFree = 0;
    }
    if (g_mapHeldNode != 0)
    {
        g_mapHeldNode->Release();
        g_engineFree(g_mapHeldNode);
        g_mapHeldNode = 0;
    }
    if (g_cameraFollowNode != 0)
    {
        g_cameraFollowNode->Release();
        g_engineFree(g_cameraFollowNode);
        g_cameraFollowNode = 0;
        g_engineFree(g_playerPlayback);
        g_playerPlayback = 0;
        g_mapNode91da38->Release();
        g_engineFree(g_mapNode91da38);
        g_mapNode91da38 = 0;
        g_markerNode = 0;
    }
    g_mapValue8894 = 0;
    memset(g_charTable88a0, 0, sizeof(g_charTable88a0));
    memset(g_charTable8aa0, 0, sizeof(g_charTable8aa0));
    memset(g_charAwake, 0, sizeof(g_charAwake));
    memset(g_charAwakeTimer, 0, sizeof(g_charAwakeTimer));
    memset(g_shotParams, 0, sizeof(g_shotParams));
    for (i = 0; i < CHAR_SLOT_COUNT; i++)
    {
        for (int j = 0; j < CHAR_NODE_MATRIX_COUNT; j++)
            g_characterNodeMatrices[i][j].SetIdentity();
        g_charHomes[i].Fill(0.0f);
        g_charScriptValue[i] = 0;
        memset(g_charNodes[i], 0, sizeof(g_charNodes[i]));
    }
    for (i = 0; i < DOPPLER_TRAIL_STORAGE; i++)
        g_playerTrail[i].Fill(0.0f);
    g_cameraSmoothingLocked = 0;
    g_cameraPositionGoal.Fill(0.0f);
    g_cameraTargetGoal.Fill(0.0f);
    g_cameraPreviousPosition.Fill(0.0f);
    g_cameraPreviousTarget.Fill(0.0f);
    for (i = 0; i < PICTURE_RECORD_COUNT; i++)
        for (int word = 0; word < PICTURE_RECORD_WORDS; word++)
            g_pictureRecords[i].words[word] = 0;
    for (i = 0; i < SCENE_TABLE_GROUPS; i++)
    {
        for (int j = 0; j < SCENE_TABLE_GROUP_INTS; j++)
        {
            g_sceneTable9185d0[i][j] = 0;
            if (j == SCENE_TABLE_NONE_ENTRY)
                g_sceneTable9185d0[i][SCENE_TABLE_NONE_ENTRY] = SCENE_TABLE_NONE;
        }
    }
    g_statusPanelLines[0][0] = 0;
    g_statusPanelLines[1][0] = 0;
    g_statusPanelLines[2][0] = 0;
    g_statusPanelLines[3][0] = 0;
    g_statusPanelLines[4][0] = 0;
    g_statusPanelLines[5][0] = 0;
    g_statusPanelLines[6][0] = 0;
    g_statusPanelLines[7][0] = 0;
    for (i = 0; i < MAP_TABLE_WORDS; i++)
        g_mapTable918ae0[i] = 0;
    g_mapValue908124 = -1;
    g_mapValue9160dc = 0;
    for (i = 0; i < ATTACH_SLOT_COUNT; i++)
    {
        g_attachMatrix[i].SetIdentity();
        g_attachOwner[i] = 0;
    }
    for (i = 0; i < DELAYED_SOUND_COUNT; i++)
    {
        g_delayedSoundId[i] = 0;
        g_delayedSoundFrames[i] = 0;
    }
    for (i = 0; i < CHAR_SLOT_COUNT; i++)
    {
        g_charTable91cc00[i] = 0;
        g_charTable91d200[i] = 0;
        g_charTable91d400[i] = 0;
        g_charInPlay[i] = 0;
        g_charMarkers[i].Fill(0.0f);
        g_charVariant[i] = 0;
        g_charFlag91d710[i] = 0;
        g_greetCountdown[i] = 0;
        g_charFlag91d9a0[i] = 0;
    }
    g_mapHeldNode = 0;
    g_cameraFollowNode = 0;
    g_playerPlayback = 0;
    g_mapValue91da34 = 0;
    g_mapNode91da38 = 0;
    g_markerNode = 0;
    g_mapValue90812c = 1;
    g_mapValue91dda4 = 0;
    g_mapValue91ddac = 0;
    for (i = 0; i < CHAR_GROUP_COUNT; i++)
        g_charGroupTimer[i] = 0;
    for (i = 0; i < CHAR_GROUP_COUNT; i++)
        g_charGroup[i] = 0;
    for (i = 0; i < CHAR_GROUP_COUNT; i++)
        g_charGroupValue91fa18[i] = 0;
    for (i = 0; i < CHAR_GROUP_COUNT; i++)
        g_charGroupValue91fc18[i] = 0;
    for (i = 0; i < CHAR_GROUP_COUNT; i++)
        g_charGroupValue91fe20[i] = 0;
    for (i = 0; i < CHAR_SLOT_COUNT; i++)
    {
        for (int word = 0; word < CHAR_STATE_SIZE / sizeof(int); word++)
            g_charState[i].words[word] = 0;
        // The position and the last step of the slot, as the first two of its four vectors.
        for (int vectorIndex = 0; vectorIndex < SHOT_CLEARED_VECTORS; vectorIndex++)
            g_shotSlots[i].VectorAt(vectorIndex).Fill(0.0f);
    }
    if (g_mapTextureSlotA > TEXTURE_SLOT_NONE)
    {
        Texture_Release(g_mapTextureSlotA, TEXTURE_RELEASE_FORCE);
        g_mapTextureSlotA = TEXTURE_SLOT_NONE;
    }
    if (g_mapTextureSlotB > TEXTURE_SLOT_NONE)
    {
        Texture_Release(g_mapTextureSlotB, TEXTURE_RELEASE_FORCE);
        g_mapTextureSlotB = TEXTURE_SLOT_NONE;
    }
    for (i = 0; i < SHAGA_SLOTS; i++)
        g_shagaNode[i] = 0;
    for (i = 0; i < SHAGA_SLOTS; i++)
        g_shagaTargetB[i] = 0;
    return 0;
}
