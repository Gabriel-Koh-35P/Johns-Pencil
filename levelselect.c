//---------------------------------------------------------
// file:	levelselect.c
// author:	Gabriel Koh Quan Kai, Muhd Nur Aiman Bin Azmi
// email:	gabrielquankai.koh@digipen.edu, m.binazmi@digipen.edu
//
// brief:	Level select screen with 18 levels across three pages.
//
//		Functions:
//		Level_Select_Init   - loads the images, sets button
//		                      positions and opens the page
//		                      holding the current level
//		Level_Select_Update - draws the current page and handles
//		                      level selection, page navigation
//		                      and the back button 
// 
//      Level_Select_Exit   - empty, nothing is done on exit
//
// Copyright © 2026 DigiPen, All rights reserved.
//---------------------------------------------------------
#include <math.h>
#include "cprocessing.h"
#include "levelselect.h"
#include "mainmenu.h"
#include "game.h"
#include "progress.h"
#include "utils.h"
#include <stdio.h>

// for the level buttons, locked overlays, page titles and backgrounds
#define LEVEL_COUNT 18 // total number of levels in the game
#define LEVELS_PER_PAGE 6 // 2 rows of 3 levels each page
#define PAGE_COUNT 3 // currently how many "chapters" or pages of levels there are
#define COLS 3
#define BTN_W   250.0f
#define BTN_H   140.0f
#define LOCKED_BTN_W   300.0f
#define LOCKED_BTN_H   180.0f
#define LOCKED2_W   300.0f
#define LOCKED2_H   180.0f
#define BTN_GAP_X 60.0f
#define BTN_GAP_Y 60.0f
#define BACK_BTN_W 500.0f
#define BACK_BTN_H 250.0f
#define PAGE_BTN_W 200.0f
#define PAGE_BTN_H 100.0f

// for the image rendering
static CP_Image levelImages[LEVEL_COUNT];
static CP_Image lockedImage;
static CP_Image lockedImage2; /* locked image for page 2*/
static CP_Image backBtnImage;
static CP_Image pageTitleImage;
static CP_Image pageTitle2Image;
static CP_Image pageTitle3Image;
static CP_Image pageBg2Image;
static CP_Image pageBg3Image;
static CP_Image arrowBtnImage;

static float btnX[LEVEL_COUNT];
static float btnY[LEVEL_COUNT];
static float backX, backY;

static int currentPage;
static float pageBtnX, pageBtnY;

/*!
@brief Loads level button icons, locked overlays, page titles, and backgrounds, and sets grid coordinates for the level select screen.
@author Gabriel Koh Quan Kai
@return void
*//*______________________________________________________________________*/
void Level_Select_Init(void)
{
    float w = (float)CP_System_GetWindowWidth();
    float h = (float)CP_System_GetWindowHeight();
    float totalWidth = COLS * BTN_W + (COLS - 1) * BTN_GAP_X;
    float startX = (w - totalWidth) / 2.0f + BTN_W / 2.0f;
    float row0Y = h * 0.3f;
    int i;

    Progress_Init();
    Progress_LoadBackground();

    CP_Settings_TextSize(80.0f);
    CP_Settings_TextAlignment(CP_TEXT_ALIGN_H_CENTER, CP_TEXT_ALIGN_V_MIDDLE);
    CP_Settings_RectMode(CP_POSITION_CENTER);

    for (i = 0; i < LEVEL_COUNT; i++)
    {
        char path[32];
        sprintf_s(path, sizeof(path), "Assets/level_%d.png", i + 1);
        levelImages[i] = CP_Image_Load(path);
    }

    lockedImage = CP_Image_Load("Assets/locked_level.png");
    lockedImage2 = CP_Image_Load("Assets/locked_level2.png"); /* locked image for page 2 */
    backBtnImage = CP_Image_Load("Assets/menu_back_btn.png");
    pageTitleImage = CP_Image_Load("Assets/page_1.png");
    pageTitle2Image = CP_Image_Load("Assets/page_2.png");
    pageTitle3Image = CP_Image_Load("Assets/page_3.png");
    pageBg2Image = CP_Image_Load("Assets/background_stage_2_new.png");
    pageBg3Image = CP_Image_Load("Assets/background_stage_3.png");
    arrowBtnImage = CP_Image_Load("Assets/next_page.png");

    for (i = 0; i < LEVELS_PER_PAGE; i++) // changed: positions are now calculated based on the current page and the number of levels per page
    {
        int col = i % COLS;
        int row = i / COLS;

        btnX[i] = startX + col * (BTN_W + BTN_GAP_X);
        btnY[i] = row0Y + row * (BTN_H + BTN_GAP_Y);
    }

    backX = w * 0.5f;
    backY = h * 0.85f;

    //currentPage = 0; /* REMOVE: this resets to page 1 every time you re-enter */
    currentPage = (Progress_GetCurrentLevel() - 1) / LEVELS_PER_PAGE;
    pageBtnX = w * 0.85f;
    pageBtnY = h * 0.85f;
}

/* Draws the current page of level buttons and handles clicks: choosing a
level, moving between pages and going back to the main menu */
void Level_Select_Update(void)
{
    int i;
    float w = (float)CP_System_GetWindowWidth();
    float h = (float)CP_System_GetWindowHeight();
    float pageBtnDrawX = (currentPage == 0) ? w * 0.85f : w * 0.15f;
    const char* pageLabel = (currentPage == 0) ? ">" : "<";

    /* each page has its own background */
    CP_Image bg = Progress_GetBackground();
    if (currentPage == 1) bg = pageBg2Image;
    else if (currentPage == 2) bg = pageBg3Image;

    CP_Image_Draw(bg, w / 2.0f, h / 2.0f, w, h, 255);

    /* draw this page's levels, showing a locked image if not yet unlocked */
    for (i = 0; i < LEVELS_PER_PAGE; i++)
    {
        int levelNum = currentPage * LEVELS_PER_PAGE + i + 1;
        int isUnlocked = Progress_IsUnlocked(levelNum);

        CP_Image img = isUnlocked ? levelImages[levelNum - 1]
            : (currentPage == 1 ? lockedImage2 : lockedImage);

        float lw = (currentPage == 1) ? LOCKED2_W : LOCKED_BTN_W;
        float lh = (currentPage == 1) ? LOCKED2_H : LOCKED_BTN_H;

        CP_Image_Draw(img, btnX[i], btnY[i], isUnlocked ? BTN_W : LOCKED_BTN_W, isUnlocked ? BTN_H : LOCKED_BTN_H, 255);
    }

    CP_Image_Draw(backBtnImage, backX, backY, BACK_BTN_W, BACK_BTN_H, 255);

    /* page button: arrow flips 180 degrees on page 2 */
    if (currentPage == 0)
        CP_Image_Draw(arrowBtnImage, pageBtnDrawX, pageBtnY, PAGE_BTN_W, PAGE_BTN_H, 255);
    else
        CP_Image_DrawAdvanced(arrowBtnImage, pageBtnDrawX, pageBtnY, PAGE_BTN_W, PAGE_BTN_H, 255, 180.0f);

    /* title matching the current page */
    CP_Image title = pageTitleImage;
    if (currentPage == 1) title = pageTitle2Image;
    else if (currentPage == 2) title = pageTitle3Image;
    CP_Image_Draw(title, w * 0.5f, h * 0.1f, 300.0f, 86.0f, 255);

    /* next arrow (right side), hidden on the last page */
    if (currentPage < PAGE_COUNT - 1)
        CP_Image_Draw(arrowBtnImage, w * 0.85f, pageBtnY, PAGE_BTN_W, PAGE_BTN_H, 255);

    /* previous arrow (left side, flipped), hidden on the first page */
    if (currentPage > 0)
        CP_Image_DrawAdvanced(arrowBtnImage, w * 0.15f, pageBtnY, PAGE_BTN_W, PAGE_BTN_H, 255, 180.0f);

    /* handle left clicks */
    if (CP_Input_MouseTriggered(MOUSE_BUTTON_LEFT))
    {
        float mx = CP_Input_GetMouseX();
        float my = CP_Input_GetMouseY();
        float w = (float)CP_System_GetWindowWidth();   /* CHANGE: needed for arrow positions */

        /* levelNum converts the button slot into the actual level (1 to 18), so later pages load the right level */
        for (i = 0; i < LEVELS_PER_PAGE; i++)
        {
            int levelNum = currentPage * LEVELS_PER_PAGE + i + 1;

            /* only an unlocked level can be selected: check that it is unlocked
             and that the click landed on its button */
            if (Progress_IsUnlocked(levelNum) &&
                IsAreaClicked(btnX[i], btnY[i], BTN_W, BTN_H, mx, my))
            {
                /* remember the chosen level, then switch to the game screen */
                Progress_SetCurrentLevel(levelNum);
                CP_Engine_SetNextGameState(Game_Init, Game_Update, Game_Exit);
                return;
            }
        }

        /* right arrow: next page */
        if (currentPage < PAGE_COUNT - 1 &&
            IsAreaClicked(w * 0.85f, pageBtnY, PAGE_BTN_W, PAGE_BTN_H, mx, my))
        {
            currentPage++;
            return;
        }

        /* left arrow: previous page */
        if (currentPage > 0 &&
            IsAreaClicked(w * 0.15f, pageBtnY, PAGE_BTN_W, PAGE_BTN_H, mx, my))
        {
            currentPage--;
            return;
        }

        /* back button: return to the main menu */
        if (IsAreaClicked(backX, backY, BACK_BTN_W, BACK_BTN_H, mx, my)) {
            currentPage = 0; /* reset to page 1 when returning to level select */
            CP_Engine_SetNextGameState(Main_Menu_Init, Main_Menu_Update, Main_Menu_Exit);
        }

    }
}

/*!
@brief Cleans up resources when exiting the level select state (currently no-op).
@author Gabriel Koh Quan Kai
@return void
*//*______________________________________________________________________*/
void Level_Select_Exit(void)
{
}