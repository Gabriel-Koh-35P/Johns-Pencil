//---------------------------------------------------------
// file:	progress.c
// author:	Gabriel Koh Quan Kai, Ng Jia Hock
// email:	gabrielquankai.koh@digipen.edu
//
// brief:	Manages level progression, unlock states, and stage backgrounds.
//
// Copyright © 2026 DigiPen, All rights reserved.
//---------------------------------------------------------
#include <math.h>
#include "cprocessing.h"
#include "progress.h"

#define LEVEL_COUNT 18

static int unlocked[LEVEL_COUNT];
static int currentLevel;
static int initialized;
static CP_Image stage1Background;
static CP_Image stage2Background;
static CP_Image stage3Background;
static int       backgroundLoaded;

/*!
@brief Loads the stage background images once if they have not been loaded yet.
@author Gabriel Koh Quan Kai
@return void
*//*______________________________________________________________________*/
void Progress_LoadBackground(void)
{
    if (backgroundLoaded)
        return;

    stage1Background = CP_Image_Load("Assets/background_main_menu_stage_1.png");
    stage2Background = CP_Image_Load("Assets/background_stage_2.png");
    stage3Background = CP_Image_Load("Assets/background_stage_3.png");
    backgroundLoaded = 1;
}

/* Returns the background for the current level's stage: stage 1 (levels 1-6),
   stage 2 (levels 7-12) or stage 3 (levels 13-18). Any other level uses
   the stage 1 background. */
CP_Image Progress_GetBackground(void)
{
    if (currentLevel >= 13 && currentLevel <= 18) {
        return stage3Background;
    }
    else if (currentLevel >= 7 && currentLevel <= 12) {
        return stage2Background;
    }
    else {
        return stage1Background;
    }
}

/*!
@brief Draws the current stage background stretched across the full game window.
@author Gabriel Koh Quan Kai
@return void
*//*______________________________________________________________________*/
static void DrawBackground(void)
{
    float w = (float)CP_System_GetWindowWidth();
    float h = (float)CP_System_GetWindowHeight();

    CP_Image_Draw(Progress_GetBackground(), w / 2.0f, h / 2.0f, w, h, 255);
}

/*!
@brief Initializes level unlock states and sets the starting level to 1 on first call.
@author Gabriel Koh Quan Kai
@return void
*//*______________________________________________________________________*/
void Progress_Init(void)
{
    int i;

    if (initialized)    /* guard: only the very first call does anything */
        return;
    initialized = 1;

    unlocked[0] = 1;    /* level 1 always available */
    for (i = 1; i < LEVEL_COUNT; i++)
        // this is the line that needs to be changed to 1 for all levels to be unlocked for testing purposes
        unlocked[i] = 1;  /* DEBUG: was 1 */ // user must unlock levels in order, so only the first is unlocked at the start

    currentLevel = 1;
}

/*!
@brief Checks whether a given 1-based level number is currently unlocked.
@author Gabriel Koh Quan Kai
@param level The 1-based level index to query (1 to LEVEL_COUNT).
@return 1 if the level is unlocked, or 0 if locked or out of range.
*//*______________________________________________________________________*/
int Progress_IsUnlocked(int level)
{
    if (level < 1 || level > LEVEL_COUNT)
        return 0;
    return unlocked[level - 1];
}

/*!
@brief Marks the specified 1-based level number as unlocked if within valid bounds.
@author Gabriel Koh Quan Kai
@param level The 1-based level index to unlock (1 to LEVEL_COUNT).
@return void
*//*______________________________________________________________________*/
void Progress_UnlockLevel(int level)
{
    if (level < 1 || level > LEVEL_COUNT)
        return;
    unlocked[level - 1] = 1;
}

/*!
@brief Retrieves the currently active level number.
@author Gabriel Koh Quan Kai
@return The current 1-based level number.
*//*______________________________________________________________________*/
int Progress_GetCurrentLevel(void) { return currentLevel; }

/*!
@brief Sets the currently active level number.
@author Gabriel Koh Quan Kai
@param level The 1-based level number to set as active.
@return void
*//*______________________________________________________________________*/
void Progress_SetCurrentLevel(int level) { currentLevel = level; }