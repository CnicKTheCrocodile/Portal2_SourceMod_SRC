//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Antline indicator dot, signage, panel, and door signage textures
//
//==========================================================================//

#ifndef ANTLINE_TEXTURE_MANAGER_H
#define ANTLINE_TEXTURE_MANAGER_H

#ifdef _WIN32
#pragma once
#endif

#include "puzzlemaker_internal.h"

enum DoorSignage_t
{
	DOOR_SIGNAGE_STICKMAN = 0,
	DOOR_SIGNAGE_ARROW = 1,
	DOOR_SIGNAGE_COOP_ORANGE = 2,
	DOOR_SIGNAGE_COOP_BLUE = 3,
	DOOR_SIANAGE_COUNT = 4,
};

enum IndicatorDotType_t
{
	INDICATOR_DOT_FULL = 0,
	INDICATOR_DOT_CORNER = 1,
	INDICATOR_DOT_HOLLOW = 2,
	INDICATOR_DOT_COUNT = 3,
};

enum IndicatorPanelType_t
{
	INDICATOR_PANEL_UNCHECKED = 0,
	INDICATOR_PANEL_TIMER = 1,
	INDICATOR_PANEL_NONE = 2,
	INDICATOR_PANEL_COUNT = 2,
};

enum IndicatorSignageType_t
{
	INDICATOR_SIGNAGE_BOX = 0,
	INDICATOR_SIGNAGE_CROSS = 1,
	INDICATOR_SIGNAGE_DOT = 2,
	INDICATOR_SIGNAGE_MOON = 3,
	INDICATOR_SIGNAGE_SLASH = 4,
	INDICATOR_SIGNAGE_TRIANGLE = 5,
	INDICATOR_SIGNAGE_SINE = 6,
	INDICATOR_SIGNAGE_STAR = 7,
	INDICATOR_SIGNAGE_CIRCLE = 8,
	INDICATOR_SIGNAGE_WAVY = 9,
	INDICATOR_SIGNAGE_NONE = 10,
	INDICATOR_SIGNAGE_COUNT = 10,
};

class CAntLineTextureManager
{
public:
	CAntLineTextureManager( void );

	void LoadAntLineTextures( void );

	unsigned int GetIndicatorDotTexture( IndicatorDotType_t dotType ) const;
	unsigned int GetIndicatorSignageTexture( IndicatorSignageType_t signageType ) const;
	unsigned int GetIndicatorPanelTexture( IndicatorPanelType_t panelType ) const;
	unsigned int GetDoorSignageTexture( DoorSignage_t doorSignage ) const;

	QString GetIndicatorDotMaterial( IndicatorDotType_t dotType ) const;
	QString GetIndicatorSignageMaterial( IndicatorSignageType_t signageType ) const;
	QString GetDoorSignageMaterial( DoorSignage_t doorSignage ) const;

	void ResetSignage( void ) { m_nCurrentSignage = 0; }
	IndicatorSignageType_t GetIndicatorSignageType( void );

private:
	unsigned int	m_indicatorDotTextures[INDICATOR_DOT_COUNT];
	unsigned int	m_indicatorSignageTextures[INDICATOR_SIGNAGE_COUNT];
	unsigned int	m_indicatorPanelTextures[INDICATOR_PANEL_COUNT];
	unsigned int	m_doorSignageTextures[DOOR_SIANAGE_COUNT];
	QString			m_indicatorDotMaterials[INDICATOR_DOT_COUNT];
	QString			m_indicatorSignageMaterials[INDICATOR_SIGNAGE_COUNT];
	QString			m_doorSignageMaterials[DOOR_SIANAGE_COUNT];
	int				m_nCurrentSignage;
};

CAntLineTextureManager *GetAntLineTextureManager( void );

#endif // ANTLINE_TEXTURE_MANAGER_H
