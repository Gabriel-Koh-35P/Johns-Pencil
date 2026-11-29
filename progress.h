#pragma once
//---------------------------------------------------------
// file:	progress.h
// author:	Gabriel Koh Quan Kai
// email:	gabrielquankai.koh@digipen.edu
//
// brief:	Header file for progress.c
//
// Copyright © 2026 DigiPen, All rights reserved.
//---------------------------------------------------------

void Progress_Init(void);              /* safe to call many times; only resets once */
int  Progress_IsUnlocked(int level);   /* level is 1, 2, or 3 */

/*!
@brief Marks the specified 1-based level number as unlocked if within valid bounds.
@author Gabriel Koh Quan Kai
@param level The 1-based level index to unlock (1 to LEVEL_COUNT).
@return void
*//*______________________________________________________________________*/
void Progress_UnlockLevel(int level);

/*!
@brief Retrieves the currently active level number.
@author Gabriel Koh Quan Kai
@return The current 1-based level number.
*//*______________________________________________________________________*/
int  Progress_GetCurrentLevel(void);

/*!
@brief Sets the currently active level number.
@author Gabriel Koh Quan Kai
@param level The 1-based level number to set as active.
@return void
*//*______________________________________________________________________*/
void Progress_SetCurrentLevel(int level);

/*!
@brief Loads the stage background images once if they have not been loaded yet.
@author Gabriel Koh Quan Kai
@return void
*//*______________________________________________________________________*/
void     Progress_LoadBackground(void);

/*!
@brief Retrieves the background image corresponding to the current level's stage.
@author Gabriel Koh Quan Kai
@return The CP_Image handle for the active stage's background.
*//*______________________________________________________________________*/
CP_Image Progress_GetBackground(void);