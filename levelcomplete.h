#pragma once
//---------------------------------------------------------
// file:	levelcomplete.h
// author:	Gabriel Koh Quan Kai
// email:	gabrielquankai.koh@digipen.edu
//
// brief:	Header file for levelcomplete.c
//
// Copyright © 2026 DigiPen, All rights reserved.
//---------------------------------------------------------

/*!
@brief Initializes UI assets, button positions, and completion audio for the level complete screen.
@author Gabriel Koh Quan Kai
@return void
*//*______________________________________________________________________*/
void Level_Complete_Init(void);

/*!
@brief Draws the level complete screen and handles clicks for advancing to the next level, level select, or main menu.
@author Gabriel Koh Quan Kai
@return void
*//*______________________________________________________________________*/
void Level_Complete_Update(void);

/*!
@brief Cleans up resources when exiting the level complete state.
@author Gabriel Koh Quan Kai
@return void
*//*______________________________________________________________________*/
void Level_Complete_Exit(void);