//---------------------------------------------------------
// file:	utils.c
// author:	Gabriel Koh Quan Kai
// email:	gabrielquankai.koh@digipen.edu
//
// brief:	Contains the utility functions IsAreaClicked(), IsCircleClicked(),
//			AreCirclesIntersecting(), and DrawTextWithOutline().
//
// Copyright © 2026 DigiPen, All rights reserved.
//---------------------------------------------------------
#include <math.h>
#include "cprocessing.h"
#include "utils.h"

/*!
@brief Checks whether a point lies inside a centered axis-aligned rectangle.
@author Gabriel Koh Quan Kai
@param area_center_x The x-coordinate of the rectangle's center.
@param area_center_y The y-coordinate of the rectangle's center.
@param area_width The total width of the rectangle.
@param area_height The total height of the rectangle.
@param click_x The x-coordinate of the point to test.
@param click_y The y-coordinate of the point to test.
@return 1 if the point is inside or on the boundary of the rectangle, 0 otherwise.
*//*______________________________________________________________________*/
int IsAreaClicked(float area_center_x, float area_center_y, float area_width, float area_height, float click_x, float click_y)
{
    return (click_x >= area_center_x - area_width / 2.0f &&
        click_x <= area_center_x + area_width / 2.0f &&
        click_y >= area_center_y - area_height / 2.0f &&
        click_y <= area_center_y + area_height / 2.0f);
}

/*!
@brief Checks whether a point lies inside a circle defined by its center and diameter.
@author Gabriel Koh Quan Kai
@param circle_center_x The x-coordinate of the circle's center.
@param circle_center_y The y-coordinate of the circle's center.
@param diameter The full diameter of the circle.
@param click_x The x-coordinate of the point to test.
@param click_y The y-coordinate of the point to test.
@return 1 if the point is inside or on the boundary of the circle, 0 otherwise.
*//*______________________________________________________________________*/
int IsCircleClicked(float circle_center_x, float circle_center_y, float diameter, float click_x, float click_y)
{
    float dx = click_x - circle_center_x;
    float dy = click_y - circle_center_y;
    float r = diameter / 2.0f;
    return (dx * dx + dy * dy <= r * r);
}

/*!
@brief Checks whether two circles intersect or touch each other.
@author Gabriel Koh Quan Kai
@param c1_x The x-coordinate of the first circle's center.
@param c1_y The y-coordinate of the first circle's center.
@param r1 The radius of the first circle.
@param c2_x The x-coordinate of the second circle's center.
@param c2_y The y-coordinate of the second circle's center.
@param r2 The radius of the second circle.
@return 1 if the two circles overlap or touch, 0 otherwise.
*//*______________________________________________________________________*/
int AreCirclesIntersecting(float c1_x, float c1_y, float r1,
    float c2_x, float c2_y, float r2)
{
    float dx = c2_x - c1_x;
    float dy = c2_y - c1_y;
    float distSq = dx * dx + dy * dy;
    float radiiSum = r1 + r2;

    return (distSq <= radiiSum * radiiSum);
}

/*!
@brief Draws white text with a 4-directional black outline at the given coordinates.
@author Gabriel Koh Quan Kai
@param text Null-terminated string to render.
@param x The x-coordinate where the text is drawn.
@param y The y-coordinate where the text is drawn.
@return void
*//*______________________________________________________________________*/
void DrawTextWithOutline(const char* text, float x, float y)
{
    float offset = 2.0f;

    /* dark outline: draw 4 times, offset in each direction */
    CP_Settings_Fill(CP_Color_Create(0, 0, 0, 255));
    CP_Font_DrawText(text, x - offset, y);
    CP_Font_DrawText(text, x + offset, y);
    CP_Font_DrawText(text, x, y - offset);
    CP_Font_DrawText(text, x, y + offset);

    /* light fill on top */
    CP_Settings_Fill(CP_Color_Create(255, 255, 255, 255));
    CP_Font_DrawText(text, x, y);
}