//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Common editor item declarations, enumerations, structs, and colors
//
//==========================================================================//

#ifndef EDITORITEMDECLARATIONS_H
#define EDITORITEMDECLARATIONS_H

#ifdef _WIN32
#pragma once
#endif

#include "puzzlemaker_internal.h"
#include "intvector.h"

//-----------------------------------------------------------------------------
// Surface and collision flags
//-----------------------------------------------------------------------------
#define INVALID_SURFACE_FLOOR		( 1 << 0 )
#define INVALID_SURFACE_CEILING		( 1 << 1 )
#define INVALID_SURFACE_WALL		( 1 << 2 )

#define COLLIDE_EVERYTHING			( -1 )
#define COLLIDE_NOTHING				( 0 )
#define COLLIDE_SOLID				( 1 << 0 )
#define COLLIDE_PHYSICS				( 1 << 1 )
#define COLLIDE_ANTLINES			( 1 << 2 )
#define COLLIDE_FIZZLER				( 1 << 3 )
#define COLLIDE_BRIDGE				( 1 << 4 )
#define COLLIDE_GLASS				( 1 << 5 )
#define COLLIDE_GRATING				( 1 << 6 )

//-----------------------------------------------------------------------------
// Property update flags
//-----------------------------------------------------------------------------
#define PROP_UPDATE_NONE				( 0 )
#define PROP_UPDATE_WORLD				( 1 << 0 )
#define PROP_UPDATE_ITEMS				( 1 << 1 )
#define PROP_UPDATE_CONNECTIONS			( 1 << 2 )

//-----------------------------------------------------------------------------
// Item enumerations
//-----------------------------------------------------------------------------
enum Orientation_t
{
	INVALID_ORIENTATION = -1,
	ORIENTATION_X_POS = 0,
	ORIENTATION_Y_POS = 1,
	ORIENTATION_Z_POS = 2,
	ORIENTATION_X_NEG = 3,
	ORIENTATION_Y_NEG = 4,
	ORIENTATION_Z_NEG = 5,
	ORIENTATION_COUNT = 6,
};

static const IntVector3D g_ivSurfaceNormals[ORIENTATION_COUNT] =
{
	IntVector3D(  1,  0,  0 ),
	IntVector3D(  0,  1,  0 ),
	IntVector3D(  0,  0,  1 ),
	IntVector3D( -1,  0,  0 ),
	IntVector3D(  0, -1,  0 ),
	IntVector3D(  0,  0, -1 ),
};

static const QVector3D g_vSurfaceNormals[ORIENTATION_COUNT] =
{
	QVector3D(  1.0f,  0.0f,  0.0f ),
	QVector3D(  0.0f,  1.0f,  0.0f ),
	QVector3D(  0.0f,  0.0f,  1.0f ),
	QVector3D( -1.0f,  0.0f,  0.0f ),
	QVector3D(  0.0f, -1.0f,  0.0f ),
	QVector3D(  0.0f,  0.0f, -1.0f ),
};

enum MaterialGridType_t
{
	GRID_1x1 = 0,
	GRID_2x1 = 1,
	GRID_2x2 = 2,
	GRID_4x4 = 3,
	GRID_4x4_CHECKERED = 4,
	GRID_DEFAULT = 5,
};

enum ConnectionType_t
{
	INVALID_CONNECTION_TYPE = -1,
	CONNECTION_STANDARD = 0,
	CONNECTION_CATAPULT_TARGET = 1,
	CONNECTION_BOX_DROPPER = 2,
	CONNECTION_PAINT_DROPPER = 3,
	CONNECTION_HAZARD = 4,
	CONNECTION_HAZARD_MODEL = 5,
	CONNECTION_HAZARD_BRUSH = 6,
	CONNECTION_BARRIER_ANCHOR_TO_EXTENT = 7,
	CONNECTION_TBEAM_POLARITY = 8,
	CONNECTION_TYPE_COUNT = 9,
	CONNECTION_TYPE_ANY = 10,
};

enum ConnectionVisibility_t
{
	CONNECTION_VISIBILITY_ANTLINE = 0,
	CONNECTION_VISIBILITY_SIGNAGE = 1,
	CONNECTION_VISIBILITY_NONE = 2,
	CONNECTION_VISIBILITY_TYPE_COUNT = 3,
};

enum DesiredOrientation_t
{
	DESIRES_ANYTHING = 0,
	DESIRES_UP = 1,
	DESIRES_DOWN = 2,
	DESIRES_HORIZONTAL = 3,
};

enum HandleType_t
{
	HANDLE_NONE = 0,
	HANDLE_4_DIRECTIONS = 1,
	HANDLE_36_DIRECTIONS = 2,
	HANDLE_8_POSITIONS = 3,
	HANDLE_6_POSITIONS = 4,
	HANDLE_5_POSITIONS = 5,
	HANDLE_CATAPULT = 6,
};

enum InvalidItemState_t
{
	INVALID_POSITION = 0,
	INVALID_CONNECTION = 1,
	INVALID_SUBMERGED_IN_GOO = 2,
	INVALID_POSITION_NOT_ALLIGNED = 3,
	INVALID_NO_CONNECTIONS = 4,
	INVALID_STATE_COUNT = 5,
};

enum InvalidStateSeverity_t
{
	STATE_SEVERITY_WARNING = 0,
	STATE_SEVERITY_ERROR = 1,
};

struct InvalidItemStateData_t
{
	InvalidItemState_t		m_state;
	InvalidStateSeverity_t	m_severity;
};

extern InvalidItemStateData_t g_InvalidStateData[INVALID_STATE_COUNT];

enum ItemPropertyType_t
{
	INVALID_ITEM_PROPERTY = -1,
	ITEM_PROPERTY_CONNECTION_COUNT = 0,
	ITEM_PROPERTY_CONNECTION_COUNT_POLARITY = 1,
	ITEM_PROPERTY_BUTTON_TYPE = 2,
	ITEM_PROPERTY_ANGLED_PANEL_TYPE = 3,
	ITEM_PROPERTY_PAINT_TYPE = 4,
	ITEM_PROPERTY_BARRIER_HAZARD_TYPE = 5,
	ITEM_PROPERTY_CUBE_TYPE = 6,
	ITEM_PROPERTY_DROPPER_ENABLED = 7,
	ITEM_PROPERTY_ALLOW_STREAK_PAINT = 8,
	ITEM_PROPERTY_DROPPER_FALL_STRAIGHT_DOWN = 9,
	ITEM_PROPERTY_PAINT_FLOW_TYPE = 10,
	ITEM_PROPERTY_START_ENABLED = 11,
	ITEM_PROPERTY_START_DEPLOYED = 12,
	ITEM_PROPERTY_START_OPEN = 13,
	ITEM_PROPERTY_START_REVERSED = 14,
	ITEM_PROPERTY_AUTO_DROP_CUBE = 15,
	ITEM_PROPERTY_AUTO_RESPAWN_CUBE = 16,
	ITEM_PROPERTY_TIMER_DELAY = 17,
	ITEM_PROPERTY_TIMER_SOUND = 18,
	ITEM_PROPERTY_CATAPULT_SPEED = 19,
	ITEM_PROPERTY_TARGET_NAME = 20,
	ITEM_PROPERTY_PORTALABLE = 21,
	ITEM_PROPERTY_INDICATOR_NAME = 22,
	ITEM_PROPERTY_ANGLED_PANEL_ANIMATION = 23,
	ITEM_PROPERTY_PISTON_LIFT_BOTTOM_LEVEL = 24,
	ITEM_PROPERTY_PISTON_LIFT_TOP_LEVEL = 25,
	ITEM_PROPERTY_PISTON_LIFT_START_UP = 26,
	ITEM_PROPERTY_VERTICAL_ALIGNMENT = 27,
	ITEM_PROPERTY_RAIL_OSCILLATE = 28,
	ITEM_PROPERTY_RAIL_STARTING_POSITION = 29,
	ITEM_PROPERTY_RAIL_TRAVEL_DISTANCE = 30,
	ITEM_PROPERTY_RAIL_SPEED = 31,
	ITEM_PROPERTY_RAIL_TRAVEL_DIRECTION = 32,
	ITEM_PROPERTY_RAIL_START_ACTIVE = 33,
	ITEM_PROPERTY_PAINT_EXPORT_TYPE = 34,
	ITEM_PROPERTY_IS_PANEL_TIMER = 35,
	ITEM_PROPERTY_BARRIER_TYPE = 36,
	ITEM_PROPERTY_HELPER_RADIUS = 37,
	ITEM_PROPERTY_USE_HELPER_ANGLES = 38,
	ITEM_PROPERTY_FORCE_PLACEMENT = 39,
	ITEM_PROPERTY_PISTON_ALLOW_AUTO_TRIGGER = 40,
	ITEM_PROPERTY_DOOR_INSTANCE_ID = 41,
	ITEM_PROPERTY_DOOR_IS_COOP = 42,
	ITEM_PROPERTY_COOP_EXIT_STARTS_LOCKED = 43,
	ITEM_PROPERTY_COUNT = 44,
};

enum AngledPanelType_t
{
	ANGLED_PANEL_90 = 0,
	ANGLED_PANEL_60 = 1,
	ANGLED_PANEL_45 = 2,
	ANGLED_PANEL_30 = 3,
	ANGLED_PANEL_TYPE_COUNT = 4,
};

enum ButtonType_t
{
	BUTTON_WEIGHTED = 0,
	BUTTON_CUBE = 1,
	BUTTON_SPHERE = 2,
	BUTTON_TYPE_COUNT = 3,
};

enum BarrierHazardType_t
{
	HAZARD_FIZZLER = 0,
	HAZARD_LASER_FIELD = 1,
	HAZARD_TYPE_COUNT = 2,
};

enum CubeType_t
{
	CUBE_STANDARD = 0,
	CUBE_COMPANION = 1,
	CUBE_REFLECTOR = 2,
	CUBE_SPHERE = 3,
	CUBE_FRANKENTURRET = 4,
	CUBE_TYPE_COUNT = 5,
};

enum PaintFlowType_t
{
	PAINT_FLOW_LIGHT = 0,
	PAINT_FLOW_MEDIUM = 1,
	PAINT_FLOW_HEAVY = 2,
	PAINT_FLOW_DRIP = 3,
	PAINT_FLOW_BOMB = 4,
	PAINT_FLOW_TYPE_COUNT = 5,
};

enum PaintType_t
{
	PAINT_BOUNCE = 0,
	PAINT_SPEED = 1,
	PAINT_PORTAL = 2,
	PAINT_WATER = 3,
	PAINT_TYPE_COUNT = 4,
};

enum AnimationSequence_t
{
	ANIM_IDLE = 0,
	ANIM_EDITING_ACTIVATE = 1,
	ANIM_EDITING_DEACTIVATE = 2,
	ANIM_ICON_SHOW = 3,
	ANIM_ICON_IDLE = 4,
	ANIM_ICON_HIDE = 5,
	ANIM_ICON_HEART_BREAK = 6,
	ANIM_ICON_HEART_SUCCESS = 7,
	ANIM_ICON_HEART_HAPPY_IDLE = 8,
	ANIM_FALLING_IDLE = 9,
	ANIM_FALLING_EDITING_ACTIVATE = 10,
	ANIM_FALLING_EDITING_DEACTIVATE = 11,
	ANIM_FALLING_TO_GROUND = 12,
	ANIM_GROUND_TO_FALLING = 13,
	ANIM_FALLING_TO_GROUND_EDITING = 14,
	ANIM_GROUND_TO_FALLING_EDITING = 15,
	ANIM_DISAPPEAR = 16,
	ANIM_REAPPEAR = 17,
	ANIM_COUNT = 18,
};

static const QString g_AnimSequenceStrings[ANIM_COUNT] =
{
	QString( "ANIM_IDLE" ),
	QString( "ANIM_EDITING_ACTIVATE" ),
	QString( "ANIM_EDITING_DEACTIVATE" ),
	QString( "ANIM_ICON_SHOW" ),
	QString( "ANIM_ICON_IDLE" ),
	QString( "ANIM_ICON_HIDE" ),
	QString( "ANIM_ICON_HEART_BREAK" ),
	QString( "ANIM_ICON_HEART_SUCCESS" ),
	QString( "ANIM_ICON_HEART_HAPPY_IDLE" ),
	QString( "ANIM_FALLING_IDLE" ),
	QString( "ANIM_FALLING_EDITING_ACTIVATE" ),
	QString( "ANIM_FALLING_EDITING_DEACTIVATE" ),
	QString( "ANIM_FALLING_TO_GROUND" ),
	QString( "ANIM_GROUND_TO_FALLING" ),
	QString( "ANIM_FALLING_TO_GROUND_EDITING" ),
	QString( "ANIM_GROUND_TO_FALLING_EDITING" ),
	QString( "ANIM_DISAPPEAR" ),
	QString( "ANIM_REAPPEAR" ),
};

enum ItemSoundEvent_t
{
	SOUND_CREATED = 0,
	SOUND_EDITING_ACTIVATE = 1,
	SOUND_EDITING_DEACTIVATE = 2,
	SOUND_DELETED = 3,
	SOUND_SELECTED = 4,
	SOUND_DESELECTED = 5,
	ITEM_SOUND_EVENT_COUNT = 6,
};

static const QString g_ItemSoundEventStrings[ITEM_SOUND_EVENT_COUNT] =
{
	QString( "SOUND_CREATED" ),
	QString( "SOUND_EDITING_ACTIVATE" ),
	QString( "SOUND_EDITING_DEACTIVATE" ),
	QString( "SOUND_DELETED" ),
	QString( "SOUND_SELETED" ),
	QString( "SOUND_DESELECTED" ),
};

enum EditorSoundEvent_t
{
	SOUND_STARTUP = 0,
	SOUND_CREATE_CONNECTION = 1,
	SOUND_DELETE_CONNECTION = 2,
	SOUND_EXTRUDE = 3,
	SOUND_CARVE = 4,
	SOUND_ERROR = 5,
	SOUND_MENU_FOCUS = 6,
	SOUND_MENU_SELECT = 7,
	SOUND_MENU_INCREMENT = 8,
	SOUND_MENU_DECREMENT = 9,
	SOUND_MENU_PANEL_RAISE = 10,
	SOUND_MENU_PANEL_LOWER = 11,
	SOUND_CONFIG_4_WAY_CHANGED = 12,
	SOUND_CONFIG_5_WAY_CHANGED = 13,
	SOUND_CONFIG_8_WAY_CHANGED = 14,
	SOUND_CONFIG_36_WAY_CHANGED = 15,
	SOUND_CONFIG_PSEUDO_HANDLE_CHANGED = 16,
	SOUND_ERROR_CORRECTED = 17,
	SOUND_SELECTION_PICKED = 18,
	SOUND_SELECTION_DOUBLE_CLICKED = 19,
	SOUND_DROPPER_ENABLED = 20,
	SOUND_DROPPER_DISABLED = 21,
	EDITOR_SOUND_EVENT_COUNT = 22,
};

//-----------------------------------------------------------------------------
// Model handle & overlay data structures
//-----------------------------------------------------------------------------
struct ModelHandle_t
{
	int nRenderModel;
	int nSelectModel;
	int nTexture;
};

static ModelHandle_t NullModelHandle = { 0, 0, 0 };

struct OverlayData_t
{
	QString		m_strMaterial;
	QString		m_strTargetName;
	IntVector3D	m_ivCenter;
	IntVector3D	m_ivDimensions;
	int			m_nRotation;
};

//-----------------------------------------------------------------------------
// Item rendering colors
//-----------------------------------------------------------------------------
static const QColor ITEM_COLOR_NORMAL						( 240, 240, 240, 255 );
static const QColor ITEM_COLOR_NORMAL_GLOW					(  30,  30,  30, 255 );
static const QColor ITEM_COLOR_HOVERED						( 255, 255, 255, 255 );
static const QColor ITEM_COLOR_HOVERED_GLOW_PO				(  90,  90,  90, 205 );
static const QColor ITEM_COLOR_HOVERED_GLOW_NP				(  70,  70,  70, 205 );
static const QColor ITEM_COLOR_SELECTED						( 255, 246, 214, 255 );
static const QColor ITEM_COLOR_SELECTED_GLOW_PO				( 238, 198,   0,  95 );
static const QColor ITEM_COLOR_SELECTED_GLOW_NP				( 255, 220,  15,  65 );
static const QColor ITEM_COLOR_SELECTED_ROLLOVER			( 255, 252, 230, 255 );
static const QColor ITEM_COLOR_SELECTED_GLOW_ROLLOVER_PO	( 249, 235,  17, 115 );
static const QColor ITEM_COLOR_SELECTED_GLOW_ROLLOVER_NP	( 249, 255,  37,  80 );
static const QColor ITEM_COLOR_INVALID						( 247,  71,  23, 218 );
static const QColor ITEM_COLOR_INVALID_GLOW					( 255,  41,  13, 115 );
static const QColor ITEM_COLOR_INVALID_HOVERED				( 247,  71,  23, 254 );
static const QColor ITEM_COLOR_INVALID_HOVERED_GLOW			( 255,  41,  13, 155 );
static const QColor ITEM_COLOR_INVALID_SELECTED				( 247, 111,  23, 225 );
static const QColor ITEM_COLOR_INVALID_SELECTED_GLOW		( 255,  91,  13, 215 );
static const QColor ITEM_COLOR_INVALID_SELECTED_ROLLOVER	( 255, 131,  33, 254 );
static const QColor ITEM_COLOR_INVALID_SELECTED_GLOW_ROLLOVER( 255, 91,  13, 251 );
static const QColor ITEM_COLOR_SELECTED_AND_INVALID			( 255, 150, 125, 255 );
static const QColor COLOR_PORTAL_BLUE						(   7, 195, 255, 255 );
static const QColor COLOR_PORTAL_ORANGE						( 255, 170,  17, 255 );
static const QColor ITEM_COLOR_SELECTED_ONLY				( 255, 246, 211, 255 );

#endif // EDITORITEMDECLARATIONS_H
