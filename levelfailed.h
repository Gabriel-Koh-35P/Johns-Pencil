#pragma once
//---------------------------------------------------------
// file:	levelfailed.h
// author:	Gabriel Koh Quan Kai
// email:	gabrielquankai.koh@digipen.edu
//
// brief:	Header file for levelfailed.c
//
// Copyright © 2026 DigiPen, All rights reserved.
//---------------------------------------------------------

/*!
@brief Initializes UI assets, button layout positions, and failure audio for the level failed screen.
@author Gabriel Koh Quan Kai
@return void
*//*______________________________________________________________________*/
void Level_Failed_Init(void);

/*!
@brief Draws the level failed screen and handles mouse clicks to retry the level or return to level select.
@author Gabriel Koh Quan Kai
@return void
*//*______________________________________________________________________*/
void Level_Failed_Update(void);

/*!
@brief Cleans up resources when exiting the level failed state.
@author Gabriel Koh Quan Kai
@return void
*//*______________________________________________________________________*/
void Level_Failed_Exit(void);