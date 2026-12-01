//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Antline indicator dot, signage, panel, and door signage textures
//
//==========================================================================//

#include "puzzlemaker_pch.h"
#include "antline_texture_manager.h"
#include "viewport.h"

CAntLineTextureManager g_AntLineTextureManager;

//-----------------------------------------------------------------------------
// Singleton accessor
//-----------------------------------------------------------------------------
CAntLineTextureManager *GetAntLineTextureManager( void )
{
	return &g_AntLineTextureManager;
}

//-----------------------------------------------------------------------------
// Constructor
//-----------------------------------------------------------------------------
CAntLineTextureManager::CAntLineTextureManager( void )
	: m_nCurrentSignage( 0 )
{
	m_indicatorDotMaterials[INDICATOR_DOT_FULL] = "signage/indicator_lights/indicator_lights_floor";
	m_indicatorDotMaterials[INDICATOR_DOT_CORNER] = "signage/indicator_lights/indicator_lights_corner_floor";

	m_indicatorSignageMaterials[INDICATOR_SIGNAGE_BOX] = "signage/shape05";
	m_indicatorSignageMaterials[INDICATOR_SIGNAGE_CROSS] = "signage/shape04";
	m_indicatorSignageMaterials[INDICATOR_SIGNAGE_DOT] = "signage/shape01";
	m_indicatorSignageMaterials[INDICATOR_SIGNAGE_MOON] = "signage/shape02";
	m_indicatorSignageMaterials[INDICATOR_SIGNAGE_SLASH] = "signage/signage_shape_slash";
	m_indicatorSignageMaterials[INDICATOR_SIGNAGE_TRIANGLE] = "signage/shape03";
	m_indicatorSignageMaterials[INDICATOR_SIGNAGE_SINE] = "signage/signage_shape_sine";
	m_indicatorSignageMaterials[INDICATOR_SIGNAGE_STAR] = "signage/signage_shape_star";
	m_indicatorSignageMaterials[INDICATOR_SIGNAGE_CIRCLE] = "signage/signage_shape_circle";
	m_indicatorSignageMaterials[INDICATOR_SIGNAGE_WAVY] = "signage/signage_shape_wavy";

	m_doorSignageMaterials[DOOR_SIGNAGE_STICKMAN] = "signage/signage_exit";
	m_doorSignageMaterials[DOOR_SIGNAGE_ARROW] = "signage/signage_overlay_arrow";
	m_doorSignageMaterials[DOOR_SIGNAGE_COOP_ORANGE] = "";
	m_doorSignageMaterials[DOOR_SIGNAGE_COOP_BLUE] = "";
}

//-----------------------------------------------------------------------------
// Load OpenGL textures for antlines, indicator panels, and signage
//-----------------------------------------------------------------------------
void CAntLineTextureManager::LoadAntLineTextures( void )
{
	CQP2EditorViewport *pView = GetViewport();

	m_indicatorDotTextures[INDICATOR_DOT_FULL] = pView->LoadOpenGLTexture( "antline_circle_full.png" );
	m_indicatorDotTextures[INDICATOR_DOT_CORNER] = pView->LoadOpenGLTexture( "antline_circle_aperture.png" );
	m_indicatorDotTextures[INDICATOR_DOT_HOLLOW] = pView->LoadOpenGLTexture( "antline_circle_hollow.png" );

	m_indicatorPanelTextures[INDICATOR_PANEL_UNCHECKED] = pView->LoadOpenGLTexture( "signage_indicator_unchecked.png" );
	m_indicatorPanelTextures[INDICATOR_PANEL_TIMER] = pView->LoadOpenGLTexture( "signage_indicator_timer.png" );

	m_indicatorSignageTextures[INDICATOR_SIGNAGE_BOX] = pView->LoadOpenGLTexture( "signage_shape_box.png" );
	m_indicatorSignageTextures[INDICATOR_SIGNAGE_CROSS] = pView->LoadOpenGLTexture( "signage_shape_cross.png" );
	m_indicatorSignageTextures[INDICATOR_SIGNAGE_DOT] = pView->LoadOpenGLTexture( "signage_shape_dot.png" );
	m_indicatorSignageTextures[INDICATOR_SIGNAGE_MOON] = pView->LoadOpenGLTexture( "signage_shape_moon.png" );
	m_indicatorSignageTextures[INDICATOR_SIGNAGE_SLASH] = pView->LoadOpenGLTexture( "signage_shape_slash.png" );
	m_indicatorSignageTextures[INDICATOR_SIGNAGE_TRIANGLE] = pView->LoadOpenGLTexture( "signage_shape_triangle.png" );
	m_indicatorSignageTextures[INDICATOR_SIGNAGE_SINE] = pView->LoadOpenGLTexture( "signage_shape_sine.png" );
	m_indicatorSignageTextures[INDICATOR_SIGNAGE_STAR] = pView->LoadOpenGLTexture( "signage_shape_star.png" );
	m_indicatorSignageTextures[INDICATOR_SIGNAGE_CIRCLE] = pView->LoadOpenGLTexture( "signage_shape_circle.png" );
	m_indicatorSignageTextures[INDICATOR_SIGNAGE_WAVY] = pView->LoadOpenGLTexture( "signage_shape_wavy.png" );

	m_doorSignageTextures[DOOR_SIGNAGE_STICKMAN] = pView->LoadOpenGLTexture( "signage_doorexit02.png" );
	m_doorSignageTextures[DOOR_SIGNAGE_ARROW] = pView->LoadOpenGLTexture( "signage_doorexit01.png" );
	m_doorSignageTextures[DOOR_SIGNAGE_COOP_ORANGE] = pView->LoadOpenGLTexture( "signage_doorexit_coop_orange.png" );
	m_doorSignageTextures[DOOR_SIGNAGE_COOP_BLUE] = pView->LoadOpenGLTexture( "signage_doorexit_coop_blue.png" );
}

//-----------------------------------------------------------------------------
// Texture handle accessors
//-----------------------------------------------------------------------------
unsigned int CAntLineTextureManager::GetIndicatorDotTexture( IndicatorDotType_t type ) const
{
	return m_indicatorDotTextures[type];
}

unsigned int CAntLineTextureManager::GetIndicatorSignageTexture( IndicatorSignageType_t type ) const
{
	return m_indicatorSignageTextures[type];
}

unsigned int CAntLineTextureManager::GetIndicatorPanelTexture( IndicatorPanelType_t type ) const
{
	return m_indicatorPanelTextures[type];
}

unsigned int CAntLineTextureManager::GetDoorSignageTexture( DoorSignage_t type ) const
{
	return m_doorSignageTextures[type];
}

//-----------------------------------------------------------------------------
// Material name accessors
//-----------------------------------------------------------------------------
QString CAntLineTextureManager::GetIndicatorDotMaterial( IndicatorDotType_t type ) const
{
	return m_indicatorDotMaterials[type];
}

QString CAntLineTextureManager::GetIndicatorSignageMaterial( IndicatorSignageType_t type ) const
{
	return m_indicatorSignageMaterials[type];
}

QString CAntLineTextureManager::GetDoorSignageMaterial( DoorSignage_t type ) const
{
	return m_doorSignageMaterials[type];
}

//-----------------------------------------------------------------------------
// Cycle through available indicator signage shapes
//-----------------------------------------------------------------------------
IndicatorSignageType_t CAntLineTextureManager::GetIndicatorSignageType( void )
{
	IndicatorSignageType_t type = (IndicatorSignageType_t)m_nCurrentSignage;
	m_nCurrentSignage = ( m_nCurrentSignage + 1 ) % INDICATOR_SIGNAGE_COUNT;
	return type;
}
