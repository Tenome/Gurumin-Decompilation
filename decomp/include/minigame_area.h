// The scratch area of the field and the map 0x15..0x18 mini games (the same addresses mean different things in each):
// MapWorkWords at 0x1020c2b0, with the obstacle records of dodge_game.h (map 0x16) and the words of football_state.h (map 0x18).
#ifndef GURUMIN_MINIGAME_AREA_H
#define GURUMIN_MINIGAME_AREA_H

#include "matrix4.h"

// Obstacles that can be in play at once.
#define DODGE_OBJECT_COUNT 15

// One obstacle (0x40 bytes, MapWorkWords::obstacle).
struct DodgeObjectState
{
    union
    {
        int kind;        // 0x00: DODGE_KIND_*
        int footballKick;   // map 0x18: how the human's kick turned out
        int galaxyFade;     // neo_galaxy_update.cpp: frames of the fade-out once the Neo Galaxy fight is over
    };
    int reserved;        // 0x04: cleared at set-up, not used afterwards
    int driftX;          // 0x08: kinds 9..12: x step per frame before scaling (4..12)
    int driftY;          // 0x0c: kinds 9..12: y step per frame before scaling (16 - driftX)
    int pad[12];
};

// Roster entries of the football map in the first words of the map work words (soccer_ai.h, football_state.h).
#define SOCCER_ROSTER_SIZE 8

// Field_Update clears this many rows of this many words on its first frame (the first MapWorkWords words).
#define MAP_WORK_CLEARED_ROWS 3
#define MAP_WORK_ROW_WORDS 16

// The map work words (0x1020c2b0): scratch state that the field and the map 0x15..0x18 mini games share, so the same
// word means different things in each of them (every name below is one use of the word). Field_Update clears the first
// three rows (16 words each) on its first frame. The words from 0x1020c2f0 on are, in the dodge game, the obstacle
// records (map 0x16, DODGE_OBJECT_COUNT of them, running on past the end of the three rows).
struct MapWorkWords
{
    union
    {
        struct
        {
            // Row 0 (0x1020c2b0).
            union
            {
                struct
                {
                    int state;                    // the running map game: DODGE_STATE_*, the Neo Galaxy state, 0/1 in the field item menu
                    int frames;                   // frames since the game started (the dodge game raises the obstacle speed with it)
                    int spawnFrames;              // dodge game: frames since the last obstacle was spawned
                    int walkBlocked;              // field: set while the player must not walk (a queued script or the open menu)
                    int cameraPoint;              // the chosen camera point; current map table entry
                    int roamPathChapter;          // chapter of the recorded path of the roamers (100 frames each)
                    int playerFrames;             // frames the player update has run
                    int galaxyNextRound;          // Neo Galaxy: set to 1 when the fight asks for the next round
                };
                int footballRoster[SOCCER_ROSTER_SIZE];   // football map: the character slot of each member of the roster
            };
            union
            {
                int movie;                        // the movie playing
                int goalTimeline;                 // football: frames the ball has been inside a net, negative while a goal is celebrated
            };
            int galaxyAttackCount;                // Neo Galaxy: attacks counted towards the round change (x3 = percent chance)
            int clearedEveryFrame;                // field: cleared every frame
            int menuKeyHeld;                      // field: 1 while the menu key is held (copy of the input frame's key byte)
            int sceneryPrepared;                  // football: 1 once the scenery nodes of slots 0x5c..0x7b are prepared (first frame only)
            union
            {
                int secondScorePopFrames;         // frames left of the second score pop effect (map 0x15; 0 = none)
                int galaxyFrames;                 // Neo Galaxy: frames the fight has run
            };
            union
            {
                int miniGameFrames;               // frames since the mini game started (0 = not started; the start banner runs to 119)
                int menuKeyFrames;                // field: frames the menu key has been held
            };
            union
            {
                int scorePopFrames;               // frames left of the score pop effect (0 = none)
                int promptState;                  // field: 5 while the player stands at a prompt marker or near a character
            };

            // Rows 1 and 2 (0x1020c2f0): the field's words, or the dodge game's obstacle records.
            union
            {
                struct
                {
                    int unused_02f0;
                    union
                    {
                        int arrowFrames;          // field: frames the pointer arrow shows (counts up to 15, down to 0)
                        int kickCleared;          // football: cleared with the kick
                    };
                    union
                    {
                        int promptMarkerNear;     // field: 1 while the player stands near a prompt marker
                        int ballDirectionFrames;  // football: frames the ball keeps its direction after a kick
                    };
                    union
                    {
                        int cameraPathFrame;      // frame of the camera path DAT_104c03ac the camera is held at (negative = none)
                        int ballVerticalSpeed;    // football: the ball's vertical speed (bounce)
                    };
                    int kickCleared2;             // football: cleared with the other words of the kick
                    union
                    {
                        int inputLocked;          // field: non-zero = the field input is locked (counts inputLockFrames up to 10)
                        int ballOnGround;         // football: 1 while the ball rolls on the ground
                    };
                    union
                    {
                        int lastStepLength;       // length of the last step, rounded (0 = standing)
                        int ballRisingFrames;     // football: frames the ball keeps rising (counts down)
                    };
                    union
                    {
                        int lastStepHeading;      // heading of the last step plus pi, times 1000
                        int lastKickTeam;         // football: team that last kicked (1 = human's, 2 = opponents)
                    };
                    union
                    {
                        int stepTaken;            // 1 once a step was taken: the next input is turned towards that heading
                        int lastKickForgetFrames; // football: frames before the last kicking team is forgotten
                    };
                    union
                    {
                        int cameraPathKey;        // the camera path key (frame) the player is nearest to
                        int fighterPhase;         // the fight of the first fighter: 1 = hurt to half, 2 = twin called in
                    };
                    int playerScreenX;            // x of the player on the screen (the mouse walks towards the pointer from it)
                    union
                    {
                        int playerScreenY;        // y of the player on the screen
                        int fighterCallTimer;     // the first fighter hurt to half: frames set when it calls its twin (0xd2)
                    };
                    int cloudShadow1;             // texture slot of the first cloud shadow (the menu scene's shadow of the first and third caster)
                    union
                    {
                        int cloudShadow2;         // texture slot of the second cloud shadow
                        int secondScore;          // the second score of the map 0x15 and 0x18 mini games
                    };
                    int cloudShadow3;             // texture slot of the third cloud shadow
                    union
                    {
                        int wakuTexture;          // field: texture slot of "waku04.bmp"
                        int miniGameScore;        // the mini game score as the score counter last saw it
                    };
                    int panelState;               // status panel state, 0 = hidden; the text shows in states 8..22
                    int panelRecord;              // the map record the panel text was built for, -1 = none
                    int saveLoadState;            // save/load menu state
                    int nearCharacter;            // field: the character the player stands near (0 = none); while standing still its script, 20000 + this, is queued
                    int promptShown;              // 1 while the prompt of a nearby character is shown
                    int itemTaken;                // set to 1 when an item is taken in hand
                    int helmetItem;               // the helmet item shown on the player now
                    int guideBeam;                // 0 = off, 1 = start at the scene registers, 2 = running
                    int unused_0350;
                    int inputLockFrames;          // frames the field input stays locked after a menu window or the book
                    int unused_0358[6];           // (0x1020c368 on is FootballCelebration, football_state.h)
                };
                DodgeObjectState obstacle[DODGE_OBJECT_COUNT];
            };
        };
        int firstFrameRows[MAP_WORK_CLEARED_ROWS][MAP_WORK_ROW_WORDS];                // the words Field_Update clears on its first frame
    };
};

extern "C" MapWorkWords DAT_1020c2b0;

// The obstacle's speed factor (0x10 bytes, DAT_10255510): its first float, drawn when it was spawned.
struct DodgeObjectSpeed
{
    union
    {
        float scale;
        float footballSpeedFactor;   // map 0x18: the ball's speed factor, 1 + frames / 10000, at most 2
    };
    float pad[3];
};

// The obstacle's segment and its effects (0x180 bytes, DAT_1086e0b8): the translations of endA and endB are the segment's
// end points; landingA/landingB are the same one step further down, passed to the landing splash effect.
struct DodgeObjectMatrices
{
    Matrix4 endA;
    Matrix4 endB;
    Matrix4 landingA;
    Matrix4 landingB;
    Matrix4 pad[2];
};

extern "C" DodgeObjectSpeed DAT_10255510[DODGE_OBJECT_COUNT];
extern "C" DodgeObjectMatrices DAT_1086e0b8[DODGE_OBJECT_COUNT];   // menu_scene.h declares only its first matrix

#endif
