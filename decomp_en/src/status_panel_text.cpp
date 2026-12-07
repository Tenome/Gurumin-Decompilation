// Text lines of the status panel (EN build). Ported from the matched JP source decomp/src/status_panel_text.cpp.

#include <stdio.h>
#include <string.h>

#include "font_renderer.h"
#include "game.h"
#include "status_panel.h"

const int PANEL_OPENING_START = 1;          // states 1..14 open the panel, 15 = open, 16..29 close it
const int PANEL_OPEN = 15;
const int PANEL_CLOSING_START = 16;
const int PANEL_STATES = 30;
const int NO_RECORD_SHOWN = -1;
const int RECORD_FIRST_FLAG = 0x4b0;        // the map records are the flags 0x4b0..0x4ef (two flags each)
const int RECORD_LAST_FLAG = 0x4ef;
const int FLAG_PANEL_BLOCKED = 297;         // while set the panel stays closed
const int FLAG_ENEMIES_TOTAL = 1024;
const int FLAG_ITEMS_TOTAL_A = 1048;
const int FLAG_ITEMS_TOTAL_B = 1084;
const float TEXT_SCALE = 0.7f;
const int VALUE_RIGHT_X = 175;              // x where the number in front of the slash ends
const int SLASH_RIGHT_X = 190;              // x of the total behind it
const int COLUMN_CENTRE_X = 185;
const int NOT_CLEARED_COUNT_X = 159;        // x of the placeholder behind the enemy, container and spare captions
const int NOT_CLEARED_GAME_OVER_X = 175;    // x of the placeholder behind the game over caption
const int NOT_CLEARED_TIME_X = 162;         // x of the placeholder behind the time caption
const int NOT_CLEARED_GRADE_X = 182;        // x of the placeholder behind the grade caption
const int NO_CLEAR_COLOUR_VALUE = 2;        // g_statusPanelLevel for an uncleared map

// A map record packs its numbers into the decimal digits of two flags (see StatusPanel_UpdateText).
const int ENEMIES_DIVISOR = 100000;         // enemies defeated: the digits above the container counts
const int CONTAINERS_DIVISOR = 1000;        // vases opened sit above the chest count
const int CHESTS_MODULUS = 1000;            // the chest count takes the three lowest digits
const int DIGIT_PAIR_MODULUS = 100;         // two decimal digits (vases opened, seconds, game overs, grade)
const int MINUTES_DIVISOR = 1000000;
const int SECONDS_DIVISOR = 10000;
const int GAME_OVERS_DIVISOR = 100;

// The original copies its lines with an open-coded loop.
#define CopyText(destination, source) \
    { \
        int index = 0; \
        char character; \
        do \
        { \
            character = (source)[index]; \
            (destination)[index] = character; \
            index++; \
        } while (character != 0); \
    }

// StatusPanel_UpdateText (EN 0x5aec10, JP 0x1001e4b0). Steps the panel's counter g_statusPanelState (1..14 opening,
// 15 open, 16..29 closing, then 0 and no record shown) and keeps it open while `recordFlag` names a map record
// (flags 0x4b0..0x4ef) and flag 297 is clear; otherwise it closes it. When a different record comes up, builds the
// text lines from the record's decimal digits: enemies defeated / total, containers opened / total, game-overs, the
// time as minutes : seconds and the grade letter (S+++ down to C), each number placed by the width of its text.
// `notCleared` puts dashes and question marks there instead. Returns 0.
extern "C" int StatusPanel_UpdateText(int recordFlag, int notCleared)
{
    if (((g_statusPanelState > 0 && g_statusPanelState < PANEL_OPEN) ||
         (g_statusPanelState > PANEL_OPEN && g_statusPanelState < PANEL_STATES)) &&
        (g_statusPanelState = g_statusPanelState + 1, g_statusPanelState == PANEL_STATES))
    {
        g_statusPanelState = 0;
        g_statusPanelRecord = NO_RECORD_SHOWN;
    }
    if (recordFlag < RECORD_FIRST_FLAG || recordFlag > RECORD_LAST_FLAG || g_game.scriptFlags[FLAG_PANEL_BLOCKED] != 0)
    {
        g_statusPanelRecord = NO_RECORD_SHOWN;
        if (g_statusPanelState == PANEL_OPEN)
            g_statusPanelState = PANEL_CLOSING_START;
        else if (g_statusPanelState < PANEL_OPEN && g_statusPanelState > 0)
            g_statusPanelState = PANEL_STATES - g_statusPanelState;
    }
    else
    {
        if (g_statusPanelState == 0)
            g_statusPanelState = PANEL_OPENING_START;
        else if (g_statusPanelState > PANEL_OPEN)
            g_statusPanelState = PANEL_STATES - g_statusPanelState;
        if (g_statusPanelRecord != recordFlag)
        {
            char numberText[64];
            char enemiesLine[64];
            char containersLine[64];
            char unusedLine[64];
            char gameOverLine[64];
            char timeLine[64];
            char gradeLine[64];
            char scratch[256];

            g_statusPanelRecord = recordFlag;
            int enemiesTotal = g_game.scriptFlags[FLAG_ENEMIES_TOTAL];
            int itemsTotalA = g_game.scriptFlags[FLAG_ITEMS_TOTAL_A];
            int itemsTotalB = g_game.scriptFlags[FLAG_ITEMS_TOTAL_B];
            // The first flag holds enemies defeated, vases and chests opened as the decimal digits EEVVCCC, the second
            // minutes, seconds, game overs and the grade as MMSSGGRR.
            int counts = g_game.TestScriptFlag(recordFlag);
            int enemies = counts / ENEMIES_DIVISOR;
            int chestsOpened = counts % CHESTS_MODULUS;
            int vasesOpened = (counts / CONTAINERS_DIVISOR) % DIGIT_PAIR_MODULUS;
            recordFlag = recordFlag + 1;
            int results = g_game.TestScriptFlag(recordFlag);
            int minutes = results / MINUTES_DIVISOR;
            int seconds = (results / SECONDS_DIVISOR) % DIGIT_PAIR_MODULUS;
            int gradeDigits = results % DIGIT_PAIR_MODULUS;
            int gameOvers = (results / GAME_OVERS_DIVISOR) % DIGIT_PAIR_MODULUS;
            if (notCleared != 0)
            {
                strcpy(scratch, "Enemies Defeated");
                CopyText(enemiesLine, scratch);
                strcpy(scratch, "Chests\x81@\x81\x95\x81@Jars");
                CopyText(containersLine, scratch);
                sprintf(gameOverLine, "Game Over");
                sprintf(timeLine, "Time");
                sprintf(gradeLine, "Evaluation");
                sprintf(enemiesLine, "%ss%d\x81|\x81|\x81^\x81|\x81|", enemiesLine, NOT_CLEARED_COUNT_X);
                sprintf(containersLine, "%ss%d\x81|\x81|\x81^\x81|\x81|", containersLine, NOT_CLEARED_COUNT_X);
                sprintf(unusedLine, "%ss%d\x81|\x81|\x81^\x81|\x81|", unusedLine, NOT_CLEARED_COUNT_X);
                sprintf(gameOverLine, "%ss%d\x81|\x81|", gameOverLine, NOT_CLEARED_GAME_OVER_X);
                sprintf(timeLine, "%ss%d\x81|\x81|\x81" "F\x81|\x81|", timeLine, NOT_CLEARED_TIME_X);
                sprintf(gradeLine, "%ss%d\x81|", gradeLine, NOT_CLEARED_GRADE_X);
                g_statusPanelLevel = NO_CLEAR_COLOUR_VALUE;
            }
            else
            {
                strcpy(scratch, "Enemies Defeated");
                CopyText(enemiesLine, scratch);
                strcpy(scratch, "Chests\x81@\x81\x95\x81@Jars");
                CopyText(containersLine, scratch);
                sprintf(gameOverLine, "Game Over");
                sprintf(timeLine, "Time");
                sprintf(gradeLine, "Evaluation");
                sprintf(numberText, "%d", enemies);
                int width = g_textRenderer.TextWidth(numberText, TEXT_SCALE);
                sprintf(enemiesLine, "%ss%03d%ds%d\x81^", enemiesLine, VALUE_RIGHT_X - width, enemies, COLUMN_CENTRE_X);
                sprintf(numberText, "\x81^");
                width = g_textRenderer.TextWidth(numberText, TEXT_SCALE);
                sprintf(enemiesLine, "%ss%03d%d", enemiesLine, width + SLASH_RIGHT_X, enemiesTotal);
                int containers = chestsOpened + vasesOpened;
                sprintf(numberText, "%d", containers);
                width = g_textRenderer.TextWidth(numberText, TEXT_SCALE);
                sprintf(containersLine, "%ss%03d%ds%d\x81^", containersLine, VALUE_RIGHT_X - width, containers, COLUMN_CENTRE_X);
                sprintf(numberText, "\x81^");
                width = g_textRenderer.TextWidth(numberText, TEXT_SCALE);
                sprintf(containersLine, "%ss%03d%d", containersLine, width + SLASH_RIGHT_X, itemsTotalB + itemsTotalA);
                sprintf(numberText, "%d", gameOvers);
                int overWidth = g_textRenderer.TextWidth(numberText, TEXT_SCALE);
                int slashWidth = g_textRenderer.TextWidth("\x81^", TEXT_SCALE);
                int centre = (slashWidth >> 1) + COLUMN_CENTRE_X;
                sprintf(gameOverLine, "%ss%03d%s", gameOverLine, centre - (overWidth >> 1), numberText);
                sprintf(numberText, "%02d", minutes);
                width = g_textRenderer.TextWidth(numberText, TEXT_SCALE);
                int colonWidth = g_textRenderer.TextWidth("\x81" "F", TEXT_SCALE);
                sprintf(timeLine, "%ss%03d%ss%03d\x81" "F", timeLine, VALUE_RIGHT_X - width, numberText, (centre - (colonWidth >> 1)) + 1);
                sprintf(numberText, "\x81^");
                int textWidth = g_textRenderer.TextWidth(numberText, TEXT_SCALE);
                sprintf(timeLine, "%ss%03d%02d", timeLine, textWidth + SLASH_RIGHT_X, seconds);
                switch (gradeDigits)
                {
                case 1:
                    strcpy(numberText, "\x82" "a");
                    break;
                case 2:
                    strcpy(numberText, "\x82`");
                    break;
                case 3:
                    strcpy(numberText, "\x82`\x81{");
                    break;
                case 4:
                    strcpy(numberText, "\x82r");
                    break;
                case 5:
                    strcpy(numberText, "\x82r\x81{");
                    break;
                case 6:
                    strcpy(numberText, "\x82r\x81{\x81{");
                    break;
                case 7:
                    strcpy(numberText, "\x82r\x81{\x81{\x81{");
                    break;
                default:
                    strcpy(numberText, "\x82" "b");
                }
                int gradeHalf = textWidth >> 1;
                width = g_textRenderer.TextWidth(numberText, TEXT_SCALE);
                textWidth = (int)(float)width;
                sprintf(gradeLine, "%ss%03d%s", gradeLine, gradeHalf - (textWidth >> 1) + COLUMN_CENTRE_X, numberText);
                g_statusPanelLevel = (char)gradeDigits;
            }
            CopyText(g_statusPanelLines[0], enemiesLine);
            CopyText(g_statusPanelLines[1], containersLine);
            CopyText(g_statusPanelLines[2], unusedLine);
            CopyText(g_statusPanelLines[3], gameOverLine);
            CopyText(g_statusPanelLines[4], timeLine);
            CopyText(g_statusPanelLines[5], gradeLine);
        }
    }
    return 0;
}
