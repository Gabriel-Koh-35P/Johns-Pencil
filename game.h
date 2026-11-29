#pragma once
#pragma once
//---------------------------------------------------------
// file:	game.h
// author:	Gabriel Koh Quan Kai
// email:	gabrielquankai.koh@digipen.edu
//
// brief:	Header file for game.c
//
// Copyright © 2026 DigiPen, All rights reserved.
//---------------------------------------------------------

/*!
@brief Loads gameplay assets, initializes level entities, and resets player and projectile states.
@author Gabriel Koh Quan Kai
@return void
*//*______________________________________________________________________*/
void Game_Init(void);

/*!
@brief Processes player input, updates projectiles, boss movement, and win/loss conditions, and renders the gameplay scene each frame.
@author Gabriel Koh Quan Kai
@return void
*//*______________________________________________________________________*/
void Game_Update(void);

/*!
@brief Frees loaded audio resources when exiting the gameplay state.
@author Gabriel Koh Quan Kai
@return void
*//*______________________________________________________________________*/
void Game_Exit(void);