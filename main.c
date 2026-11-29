//---------------------------------------------------------
// file:	main.c
// author:	Gabriel Koh Quan Kai
// email:	gabrielquankai.koh@digipen.edu
//
// brief:	Main entry point for John's Pencil using the
//			CProcessing library
//
// Copyright © 2026 DigiPen, All rights reserved.
//---------------------------------------------------------

#include "cprocessing.h"
#include "splashscreen.h"

static int isFullscreen = 0;

/*!
@brief Handles global keyboard shortcuts across all game states, toggling fullscreen mode when F is pressed. 
       This function will unfortunately not work as intended because the position of all the walls and enemies are hardcoded and will not scale with the window size. 
       The game is designed to be played in 1600x900 resolution.
@author Gabriel Koh Quan Kai
@return void
*//*______________________________________________________________________*/
void HandleGlobalHotkeys(void)
{
    if (CP_Input_KeyTriggered(KEY_F))
    {
        isFullscreen = !isFullscreen;
        if (isFullscreen)
        {
            CP_System_Fullscreen();
        }
        else
        {
            /* Restore your default windowed resolution (e.g., 1600x900 or 1280x720) */
            CP_System_SetWindowSize(1600, 900);
        }
    }
}

/*!
@brief Application entry point; configures the initial game state, window dimensions, and global pre-update hook before starting the engine loop.
@author Gabriel Koh Quan Kai
@return 0 upon normal program termination.
*//*______________________________________________________________________*/
int main(void)
{
    CP_Engine_SetNextGameState(Splash_Init, Splash_Update, Splash_Exit);
    CP_System_SetWindowSize(1600, 900);
    CP_Engine_SetPreUpdateFunction(HandleGlobalHotkeys);
    CP_Engine_Run(0);
    return 0;
}