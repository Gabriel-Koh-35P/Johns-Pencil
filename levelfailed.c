//---------------------------------------------------------
// file:	levelfailed.c
// author:	Gabriel Koh Quan Kai
// email:	gabrielquankai.koh@digipen.edu
//
// brief:	Level failed screen displaying an out-of-ammo banner and
//			buttons to retry the current level or return to level select.
//
// Copyright © 2026 DigiPen, All rights reserved.
//---------------------------------------------------------
#include <math.h>
#include "cprocessing.h"
#include "levelfailed.h"
#include "levelselect.h"
#include "game.h"
#include "utils.h"
#include "progress.h"

// for button sizes and positions
#define TITLE_W       800.0f
#define TITLE_H       250.0f
#define BTN_W         400.0f
#define BTN_H         250.0f
#define MAIN_BTN_W    388.0f
#define MAIN_BTN_H    240.0f

// for the image rendering
static CP_Image titleImage;
static CP_Image retryBtnImage;
static CP_Image selectBtnImage;
static CP_Sound failedSound;

static float centerX;
static float titleY, retryY, selectY;

/*!
@brief Initializes UI assets, button layout positions, and failure audio for the level failed screen.
@author Gabriel Koh Quan Kai
@return void
*//*______________________________________________________________________*/
void Level_Failed_Init(void)
{
    float w = (float)CP_System_GetWindowWidth();
    float h = (float)CP_System_GetWindowHeight();

    centerX = w * 0.5f;
    titleY = h * 0.2f;
    retryY = h * 0.45f;
    selectY = h * 0.65f;

    Progress_LoadBackground();

    titleImage = CP_Image_Load("Assets/out-of-ammo.png");
    retryBtnImage = CP_Image_Load("Assets/try-again.png");
    selectBtnImage = CP_Image_Load("Assets/level-select.png");
    if (!failedSound)
        failedSound = CP_Sound_Load("Assets/lvlfailed.mp3");
    CP_Sound_Play(failedSound);

    CP_Settings_RectMode(CP_POSITION_CENTER);
}

/*!
@brief Draws the level failed screen and handles mouse clicks to retry the level or return to level select.
@author Gabriel Koh Quan Kai
@return void
*//*______________________________________________________________________*/
void Level_Failed_Update(void)
{
    float w = (float)CP_System_GetWindowWidth();
    float h = (float)CP_System_GetWindowHeight();

    CP_Image_Draw(Progress_GetBackground(), w / 2.0f, h / 2.0f, w, h, 255);

    CP_Image_Draw(titleImage, centerX, titleY, TITLE_W, TITLE_H, 255);

    CP_Image_Draw(retryBtnImage, centerX, retryY, BTN_W, BTN_H, 255);
    CP_Image_Draw(selectBtnImage, centerX, selectY, MAIN_BTN_W, MAIN_BTN_H, 255);

    if (CP_Input_MouseTriggered(MOUSE_BUTTON_LEFT))
    {
        float mx = CP_Input_GetMouseX();
        float my = CP_Input_GetMouseY();

        if (IsAreaClicked(centerX, retryY, BTN_W, BTN_H, mx, my))
            CP_Engine_SetNextGameState(Game_Init, Game_Update, Game_Exit);
        else if (IsAreaClicked(centerX, selectY, BTN_W, BTN_H, mx, my))
            CP_Engine_SetNextGameState(Level_Select_Init, Level_Select_Update, Level_Select_Exit);
    }
}

/*!
@brief Cleans up resources when exiting the level failed state (currently no-op).
@author Gabriel Koh Quan Kai
@return void
*//*______________________________________________________________________*/
void Level_Failed_Exit(void)
{
}