//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Color constants for the Puzzle Maker 3D viewport and controls
//
//==========================================================================//

#ifndef VIEWCOLORS_H
#define VIEWCOLORS_H

#ifdef _WIN32
#pragma once
#endif

#include "puzzlemaker_internal.h"

static const QColor COLOR_FACE_FLOOR_LT( 242, 243, 241, 255 );
static const QColor COLOR_FACE_FLOOR_LT_SEL( 242, 243, 241, 255 );

static const QColor COLOR_CARAT_BOUNDARY_LIGHT( 240, 215, 67, 180 );
static const QColor COLOR_CARAT_BOUNDARY_LIGHT_OVER( 245, 221, 91, 120 );
static const QColor COLOR_CARAT_BOUNDARY_LIGHT_PRESS( 255, 236, 143, 110 );
static const QColor COLOR_CARAT_BOUNDARY_LIGHT_DRAG( 248, 210, 29, 155 );
static const QColor COLOR_CARAT_BOUNDARY_LIGHT_GHOST( 240, 215, 67, 40 );
static const QColor COLOR_CARAT_BOUNDARY_LIGHT_GHOST_OVER( 245, 221, 91, 110 );
static const QColor COLOR_CARAT_BOUNDARY_LIGHT_GHOST_PRESS( 249, 221, 85, 255 );
static const QColor COLOR_CARAT_BOUNDARY_LIGHT_GHOST_DRAG( 248, 210, 29, 125 );

static const QColor COLOR_CARAT_BOUNDARY_DARK( 0, 0, 0, 150 );
static const QColor COLOR_CARAT_BOUNDARY_DARK_OVER( 0, 0, 0, 140 );
static const QColor COLOR_CARAT_BOUNDARY_DARK_PRESS( 0, 0, 0, 190 );
static const QColor COLOR_CARAT_BOUNDARY_DARK_DRAG( 0, 0, 0, 155 );
static const QColor COLOR_CARAT_BOUNDARY_DARK_GHOST( 0, 0, 0, 35 );
static const QColor COLOR_CARAT_BOUNDARY_DARK_GHOST_OVER( 0, 0, 0, 110 );
static const QColor COLOR_CARAT_BOUNDARY_DARK_GHOST_PRESS( 0, 0, 0, 255 );
static const QColor COLOR_CARAT_BOUNDARY_DARK_GHOST_DRAG( 0, 0, 0, 155 );

static const QColor BORDER_CONTROL_NORMAL_COLOR( 0, 0, 0, 28 );
static const QColor BORDER_CONTROL_HOVER_COLOR( 0, 0, 0, 52 );
static const QColor BORDER_CONTROL_ACTIVE_COLOR( 0, 0, 0, 88 );
static const QColor BORDER_CONTROL_NORMAL_TEXT_COLOR( 0, 0, 0, 156 );
static const QColor BORDER_CONTROL_ACTIVE_TEXT_COLOR( 0, 0, 0, 200 );

#endif // VIEWCOLORS_H
