#pragma once
//---------------------------------------------------------
// file:	mainmenu.h
// author:	Gabriel Koh Quan Kai
// email:	gabrielquankai.koh@digipen.edu
//
// brief:	Header file for mainmenu.c
//
// Copyright © 2026 DigiPen, All rights reserved.
//---------------------------------------------------------
#pragma once

/*!
@brief Initializes resources, layout positions, and settings for the main menu state.
@author Gabriel Koh Quan Kai
@return void
*//*______________________________________________________________________*/
void Main_Menu_Init(void);

/*!
@brief Updates main menu input handling and renders the menu UI each frame.
@author Gabriel Koh Quan Kai
@return void
*//*______________________________________________________________________*/
void Main_Menu_Update(void);

/*!
@brief Cleans up and frees resources when exiting the main menu state.
@author Gabriel Koh Quan Kai
@return void
*//*______________________________________________________________________*/
void Main_Menu_Exit(void);