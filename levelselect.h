#pragma once
//---------------------------------------------------------
// file:	levelselect.h
// author:	Gabriel Koh Quan Kai
// email:	gabrielquankai.koh@digipen.edu
//
// brief:	Header file for levelselect.c
//
// Copyright © 2026 DigiPen, All rights reserved.
//---------------------------------------------------------

/*!
@brief Loads level button icons, locked overlays, page titles, and backgrounds, and sets grid coordinates for the level select screen.
@author Gabriel Koh Quan Kai
@return void
*//*______________________________________________________________________*/
void Level_Select_Init(void);

/*!
@brief Draws the current page of level buttons and handles clicks for level selection, page navigation, and returning to the main menu.
@author Gabriel Koh Quan Kai
@return void
*//*______________________________________________________________________*/
void Level_Select_Update(void);

/*!
@brief Cleans up resources when exiting the level select state.
@author Gabriel Koh Quan Kai
@return void
*//*______________________________________________________________________*/
void Level_Select_Exit(void);