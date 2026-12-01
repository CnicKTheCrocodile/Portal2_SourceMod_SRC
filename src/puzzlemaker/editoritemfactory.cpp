//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Editor item factory, item definitions, and item/connection manager
//
//==========================================================================//

#include "puzzlemaker_pch.h"
#include "editoritemfactory.h"
#include "editoritembase.h"
#include "editoritemconnection.h"
#include "editoritemconnectionantline.h"
#include "datamodel.h"
#include "viewport.h"
#include "mainwindow.h"
#include "actionfactory.h"
#include "actions.h"
#include "baserenderable.h"
#include "brushcreation.h"
#include "itemvmfexport.h"
#include "utils.h"
#include "vbsp_test.h"

#include "itemangledpanel.h"
#include "itembarrieranchor.h"
#include "itembarrierextent.h"
#include "itembarrierhazard.h"
#include "itembarrierhazardextent.h"
#include "itembuttonfloor.h"
#include "itemcatapult.h"
#include "itemcatapulttarget.h"
#include "itemcube.h"
#include "itemcubedropper.h"
#include "itemexitdoor.h"
#include "itemgoo.h"
#include "itemlaseremitter.h"
#include "itemlightbridge.h"
#include "itemlightstrip.h"
#include "itempaintdropper.h"
#include "itempaintsplat.h"
#include "itempanelflip.h"
#include "itempedestalbutton.h"
#include "itempistonplatform.h"
#include "itempistonplatformextent.h"
#include "itemrailplatform.h"
#include "itemrailplatformextent.h"
#include "itemstairs.h"
#include "itemtbeam.h"
#include "itemturret.h"

//-----------------------------------------------------------------------------
// Default sounds for item sound events
//-----------------------------------------------------------------------------
QString g_strDefaultSounds[ITEM_SOUND_EVENT_COUNT] =
{
	QString( "P2Editor.PlaceOther" ),
	QString( "P2Editor.ExpandOther" ),
	QString( "P2Editor.CollapseOther" ),
	QString( "P2Editor.RemoveOther" ),
	QString( "" ),
	QString( "" ),
};

//-----------------------------------------------------------------------------
// Purpose: ItemSubType constructor
//-----------------------------------------------------------------------------
CEditorItemFactory::ItemSubType::ItemSubType( void )
{
	for ( int i = 0; i < ANIM_COUNT; ++i )
	{
		m_animToSequences[i] = i;
	}

	for ( int i = 0; i < ITEM_SOUND_EVENT_COUNT; ++i )
	{
		m_strSounds[i] = g_strDefaultSounds[i];
	}
}

//-----------------------------------------------------------------------------
// Purpose: Marks an entire 4x4 surface of a voxel as occupied
//-----------------------------------------------------------------------------
void CEditorItemFactory::OccupiedVoxel::MarkEntireSurface( const IntVector3D &ivNormal )
{
	m_bOccupiesEntireVoxel = false;

	IntVector3D ivRight, ivUp;
	GetXYonPlane( NormalSurface( ivNormal ), ivRight, ivUp );

	ivRight = ( IntVector3D::dotProduct( ivRight, IntVector3D( 1, 1, 1 ) ) >= 0 ) ? ivRight : -ivRight;
	ivUp = ( IntVector3D::dotProduct( ivUp, IntVector3D( 1, 1, 1 ) ) >= 0 ) ? ivUp : -ivUp;

	IntVector3D ivNormalOffset = ( IntVector3D::dotProduct( ivNormal, IntVector3D( 1, 1, 1 ) ) <= 0 ) ? ( ivNormal * 3 ) : IntVector3D( 0, 0, 0 );

	for ( int i = 0; i < 4; ++i )
	{
		for ( int j = 0; j < 4; ++j )
		{
			IntVector3D ivPos = -ivNormalOffset + ( ivRight * i ) + ( ivUp * j );
			m_occupiedSurfaces.push_back( OccupiedSubSurface( ivNormal, ivPos ) );
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Marks an entire 4x4 slice of sub-positions in a voxel
//-----------------------------------------------------------------------------
void CEditorItemFactory::OccupiedVoxel::MarkSlice( const IntVector3D &ivOffset, const IntVector3D &ivNormal )
{
	IntVector3D ivRight, ivUp;
	GetXYonPlane( NormalSurface( ivNormal ), ivRight, ivUp );
	MarkPartialSlice( ivOffset, ivNormal, ivRight, 4 );
}

//-----------------------------------------------------------------------------
// Purpose: Marks a partial slice of sub-positions along a normal direction
//-----------------------------------------------------------------------------
void CEditorItemFactory::OccupiedVoxel::MarkPartialSlice( const IntVector3D &ivOffset, const IntVector3D &ivNormal, const IntVector3D &m_ivStartNormal, int nDistAlongStartNormal )
{
	IntVector3D ivRight, ivUp;
	GetXYonPlane( NormalSurface( ivNormal ), ivRight, ivUp );

	ivRight = ( IntVector3D::dotProduct( ivRight, IntVector3D( 1, 1, 1 ) ) >= 0 ) ? ivRight : -ivRight;
	ivUp = ( IntVector3D::dotProduct( ivUp, IntVector3D( 1, 1, 1 ) ) >= 0 ) ? ivUp : -ivUp;

	int nStartI = ( IntVector3D::dotProduct( m_ivStartNormal, ivRight ) >= 0 ) ? 0 : ( 4 - nDistAlongStartNormal );
	int nMaxI = ( IntVector3D::dotProduct( m_ivStartNormal, ivRight ) <= 0 ) ? 4 : nDistAlongStartNormal;

	int nStartJ = ( IntVector3D::dotProduct( m_ivStartNormal, ivUp ) >= 0 ) ? 0 : ( 4 - nDistAlongStartNormal );
	int nMaxJ = ( IntVector3D::dotProduct( m_ivStartNormal, ivUp ) <= 0 ) ? 4 : nDistAlongStartNormal;

	for ( int i = nStartI; i < nMaxI; ++i )
	{
		for ( int j = nStartJ; j < nMaxJ; ++j )
		{
			MarkEntirePosition( ivOffset + ( ivRight * i ) + ( ivUp * j ) );
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Marks all 6 faces of a sub-position within a voxel as occupied
//-----------------------------------------------------------------------------
void CEditorItemFactory::OccupiedVoxel::MarkEntirePosition( const IntVector3D &ivPos )
{
	m_bOccupiesEntireVoxel = false;

	for ( int i = 0; i < ORIENTATION_COUNT; ++i )
	{
		IntVector3D ivNormal = g_ivSurfaceNormals[i];
		m_occupiedSurfaces.push_back( OccupiedSubSurface( ivNormal, ivPos ) );
	}
}

//-----------------------------------------------------------------------------
// Purpose: CEditorItemFactory constructor
//-----------------------------------------------------------------------------
CEditorItemFactory::CEditorItemFactory( void )
	: m_CurrentItemID( 0 )
	, m_pSelectedItem( NULL )
	, m_bErrorSoundQueued( false )
	, m_bErrorCorrectedSoundQueued( false )
	, m_bItemsNeedUpdating( true )
	, m_bDisableItemsNeedUpdating( false )
	, m_bConnectionsNeedUpdating( true )
	, m_bWorldChanged( true )
{
}

//-----------------------------------------------------------------------------
// Purpose: CEditorItemFactory destructor
//-----------------------------------------------------------------------------
CEditorItemFactory::~CEditorItemFactory( void )
{
}

//-----------------------------------------------------------------------------
// Purpose: ItemData constructor
//-----------------------------------------------------------------------------
CEditorItemFactory::ItemData::ItemData( void )
	: m_pItemCreateFunc( NULL )
	, m_strItemClass( "default" )
	, m_strType( "" )
	, m_SubTypeProperty( INVALID_ITEM_PROPERTY )
	, m_handleType( HANDLE_NONE )
	, m_fInvalidSurfaces( 0 )
	, m_renderColor( 255, 255, 255, 255 )
	, m_desiredFacing( DESIRES_ANYTHING )
	, m_bCopyable( true )
	, m_bDeletable( true )
	, m_bCanAnchorOnBarriers( false )
	, m_bOccupiesVoxel( true )
	, m_bPseudoHandle( false )
	, m_bAnchorsOnGoo( false )
	, m_strTargetName( "" )
	, m_ivExportOffset( 0, 0, 0 )
{
	m_outputStrings.resize( CONNECTION_TYPE_COUNT );
	m_inputStrings.resize( CONNECTION_TYPE_COUNT );
	memset( m_iPropertyIndex, 0, sizeof( m_iPropertyIndex ) );
}

//-----------------------------------------------------------------------------
// Purpose: Initialize item factory tables and load editoritems.txt
//-----------------------------------------------------------------------------
void CEditorItemFactory::Init( void )
{
	ClearData();
	SetUpItemCreationFunctions();
	SetUpItemPropertyData();
	SetUpConnectionNames();
	LoadItemData();
}

//-----------------------------------------------------------------------------
// Purpose: Delete all active and deferred items and connections
//-----------------------------------------------------------------------------
void CEditorItemFactory::ClearData( void )
{
	for ( int i = 0; i < m_EditorItems.size(); ++i )
	{
		delete m_EditorItems[i];
	}
	m_EditorItems.clear();

	for ( int i = 0; i < m_EditorItemsMarkedForDeletion.size(); ++i )
	{
		delete m_EditorItemsMarkedForDeletion[i];
	}
	m_EditorItemsMarkedForDeletion.clear();

	for ( int i = 0; i < m_EditorConnections.size(); ++i )
	{
		delete m_EditorConnections[i];
	}
	m_EditorConnections.clear();

	for ( int i = 0; i < m_EditorConnnectionsMarkedForDeletion.size(); ++i )
	{
		delete m_EditorConnnectionsMarkedForDeletion[i];
	}
	m_EditorConnnectionsMarkedForDeletion.clear();

	m_pSelectedItem = NULL;
	m_CurrentItemID = 0;
}

//-----------------------------------------------------------------------------
// Purpose: Verify entity/brush/brush-side counts against an instance VMF
//-----------------------------------------------------------------------------
void VerifyInstanceData( const CEditorItemFactory::ItemData::InstanceData_t &instance, const QString &strItemType )
{
	if ( instance.m_strName.isEmpty() )
	{
		return;
	}

	QString strInstancePath = basepath + "sdk_content/maps/" + instance.m_strName;
	CKeyValues *pKeyValues = new CKeyValues( "InstanceData" );
	if ( pKeyValues->LoadFromFile( strInstancePath ) )
	{
		int nEntityCount = GetKeyNameCountFromKeyValues( pKeyValues, QString( "entity" ), true );
		if ( nEntityCount != instance.m_exportLimit.m_nEntityCount )
		{
			QString msg = "Entity count mismatch for " + strItemType + " with " +
						  QString::number( instance.m_exportLimit.m_nEntityCount ) +
						  " from editoritems.txt and " + QString::number( nEntityCount ) +
						  " from " + instance.m_strName + "\n";
			Warning( "%s", msg.Get() );
		}

		int nBrushCount = GetKeyNameCountFromKeyValues( pKeyValues, QString( "solid" ), true );
		if ( nBrushCount != instance.m_exportLimit.m_nBrushCount )
		{
			QString msg = "Brush count mismatch for " + strItemType + " with " +
						  QString::number( instance.m_exportLimit.m_nBrushCount ) +
						  " from editoritems.txt and " + QString::number( nBrushCount ) +
						  " from " + instance.m_strName + "\n";
			Warning( "%s", msg.Get() );
		}

		int nBrushSideCount = GetBrushSideCountFromInstance( pKeyValues );
		if ( nBrushSideCount != instance.m_exportLimit.m_nBrushSideCount )
		{
			QString msg = "Brush side count mismatch for " + strItemType + " with " +
						  QString::number( instance.m_exportLimit.m_nBrushSideCount ) +
						  " from editoritems.txt and " + QString::number( nBrushSideCount ) +
						  " from " + instance.m_strName + "\n";
			Warning( "%s", msg.Get() );
		}
	}

	pKeyValues->deleteThis();
}

//-----------------------------------------------------------------------------
// Purpose: Load item and renderable definitions from editoritems.txt
//-----------------------------------------------------------------------------
void CEditorItemFactory::LoadItemData( void )
{
	CKeyValues *pKeyValues = new CKeyValues( "ItemData" );
	QString strFileName = datapath + "editoritems.txt";
	bool bLoaded = pKeyValues->LoadFromFile( strFileName );

	if ( bLoaded )
	{
		for ( CKeyValues *pItemKey = pKeyValues->GetFirstSubKey(); pItemKey != NULL; pItemKey = pItemKey->GetNextKey() )
		{
			QString strItemType = pItemKey->GetString( "Type", "" );
			if ( QString( "Item" ) == pItemKey->GetName() && !strItemType.isEmpty() )
			{
				m_ItemData.resize( m_ItemData.size() + 1 );
				ItemData &itemData = m_ItemData.last();

				itemData.m_nItemDataIndex = m_ItemData.size() - 1;
				itemData.m_strType = strItemType;

				QString strItemClass = pItemKey->GetString( "ItemClass", "ItemBase" );
				if ( !strItemClass.isEmpty() )
				{
					itemData.m_strItemClass = strItemClass;
					if ( m_ItemCreateFunctions.contains( strItemClass.toLower() ) )
					{
						itemData.m_pItemCreateFunc = m_ItemCreateFunctions[ strItemClass.toLower() ];
					}
				}

				// Editor section
				CKeyValues *pEditorKey = pItemKey->FindKey( "Editor" );
				if ( pEditorKey != NULL )
				{
					for ( CKeyValues *pSubTypeKey = pEditorKey->GetFirstSubKey(); pSubTypeKey != NULL; pSubTypeKey = pSubTypeKey->GetNextKey() )
					{
						if ( QString( "SubType" ) == pSubTypeKey->GetName() )
						{
							itemData.m_SubTypes.resize( itemData.m_SubTypes.size() + 1 );
							ItemSubType &subType = itemData.m_SubTypes.last();

							subType.m_strItemName = pSubTypeKey->GetString( "Name", "" );

							for ( CKeyValues *pSubTypeDataKey = pSubTypeKey->GetFirstSubKey(); pSubTypeDataKey != NULL; pSubTypeDataKey = pSubTypeDataKey->GetNextKey() )
							{
								if ( QString( "Model" ) == pSubTypeDataKey->GetName() )
								{
									Model newModel;
									newModel.m_strModelName = pSubTypeDataKey->GetString( "ModelName", "error.mdl" );
									newModel.m_strTextureName = pSubTypeDataKey->GetString( "TextureName", "error.png" );
									subType.m_Models.push_back( newModel );
								}
								else if ( QString( "Animations" ) == pSubTypeDataKey->GetName() )
								{
									for ( int i = 0; i < ANIM_COUNT; ++i )
									{
										subType.m_animToSequences[i] = pSubTypeDataKey->GetInt( g_AnimSequenceStrings[i], ANIM_COUNT );
									}
								}
								else if ( QString( "Palette" ) == pSubTypeDataKey->GetName() )
								{
									subType.m_strToolTip = pSubTypeDataKey->GetString( "Tooltip", "" );
									subType.m_strPaletteImage = pSubTypeDataKey->GetString( "Image", "" );
									subType.m_ivPalettePosition = pSubTypeDataKey->GetIntVector( "Position" );
								}
								else if ( QString( "Sounds" ) == pSubTypeDataKey->GetName() )
								{
									for ( int i = 0; i < ITEM_SOUND_EVENT_COUNT; ++i )
									{
										subType.m_strSounds[i] = pSubTypeDataKey->GetString( g_ItemSoundEventStrings[i], "" );
									}
								}
							}
						}
					}

					if ( itemData.m_SubTypes.size() > 1 )
					{
						itemData.m_SubTypeProperty = GetPropertyTypeFromName( pEditorKey->GetString( "SubTypeProperty", "" ) );
					}

					itemData.m_bDeletable = ( pEditorKey->GetInt( "Deletable", 1 ) != 0 );
					itemData.m_bCopyable = ( pEditorKey->GetInt( "Copyable", 1 ) != 0 );
					itemData.m_bPseudoHandle = ( pEditorKey->GetInt( "PseudoHandle", 0 ) != 0 );
					itemData.m_handleType = GetHandleTypeFromString( pEditorKey->GetString( "MovementHandle", "HANDLE_NONE" ) );
					itemData.m_desiredFacing = GetDesiredFacingFromString( pEditorKey->GetString( "DesiredFacing", "DESIRES_ANYTHING" ) );
					itemData.m_renderColor = pEditorKey->GetColor( "RenderColor", ITEM_COLOR_NORMAL );
					itemData.m_bCanAnchorOnBarriers = ( pEditorKey->GetInt( "CanAnchorOnBarriers", 0 ) != 0 );
					itemData.m_bOccupiesVoxel = ( pEditorKey->GetInt( "OccupiesVoxel", 1 ) != 0 );
					itemData.m_bAnchorsOnGoo = ( pEditorKey->GetInt( "CanAnchorOnGoo", 0 ) != 0 );

					QString strInvalidSurfaces = pEditorKey->GetString( "InvalidSurface", "" );
					if ( !strInvalidSurfaces.isEmpty() )
					{
						QStringList surfaces = strInvalidSurfaces.split( " " );
						for ( int i = 0; i < surfaces.size(); ++i )
						{
							itemData.m_fInvalidSurfaces |= GetInvalidSurfacesFromString( surfaces[i] );
						}
					}
				}

				// Properties section
				CKeyValues *pPropertiesKey = pItemKey->FindKey( "Properties" );
				if ( pPropertiesKey != NULL )
				{
					for ( CKeyValues *pPropertyKey = pPropertiesKey->GetFirstSubKey(); pPropertyKey != NULL; pPropertyKey = pPropertyKey->GetNextKey() )
					{
						ItemPropertyType_t propertyType = GetPropertyTypeFromName( pPropertyKey->GetName() );
						if ( propertyType != INVALID_ITEM_PROPERTY )
						{
							QString strDefaultValue = pPropertyKey->GetString( "DefaultValue", m_ItemPropertyData[propertyType].m_strDefaultValue );
							int iIndex = pPropertyKey->GetInt( "Index", 0 );

							itemData.m_Properties.insert( propertyType, strDefaultValue );
							itemData.m_iPropertyIndex[propertyType] = iIndex;
						}
					}
				}

				// Exporting section
				CKeyValues *pExportingKey = pItemKey->FindKey( "Exporting" );
				if ( pExportingKey != NULL )
				{
					CKeyValues *pInstanceKey = pExportingKey->FindKey( "Instances" );
					if ( pInstanceKey != NULL )
					{
						for ( CKeyValues *pChildKey = pInstanceKey->GetFirstSubKey(); pChildKey != NULL; pChildKey = pChildKey->GetNextKey() )
						{
							ItemData::InstanceData_t instance;
							instance.m_strName = pChildKey->GetString( "Name", "" );
							instance.m_exportLimit.m_nEntityCount = pChildKey->GetInt( "EntityCount", 0 );
							instance.m_exportLimit.m_nBrushCount = pChildKey->GetInt( "BrushCount", 0 );
							instance.m_exportLimit.m_nBrushSideCount = pChildKey->GetInt( "BrushSideCount", 0 );
							instance.m_exportLimit.m_nOverlayCount = 0;
							itemData.m_instances.push_back( instance );
						}
					}

					itemData.m_strTargetName = pExportingKey->GetString( "TargetName", "" );
					itemData.m_ivExportOffset = pExportingKey->GetIntVector( "Offset" );

					for ( CKeyValues *pChildKey = pExportingKey->GetFirstSubKey(); pChildKey != NULL; pChildKey = pChildKey->GetNextKey() )
					{
						QString strKeyName = pChildKey->GetName();

						if ( strKeyName == "OccupiedVoxels" )
						{
							for ( CKeyValues *pVoxelKey = pChildKey->GetFirstSubKey(); pVoxelKey != NULL; pVoxelKey = pVoxelKey->GetNextKey() )
							{
								if ( QString( "Voxel" ) == pVoxelKey->GetName() )
								{
									itemData.m_collisionVoxels.resize( itemData.m_collisionVoxels.size() + 1 );
									OccupiedVoxel &vox = itemData.m_collisionVoxels.last();

									IntVector3D ivPos = pVoxelKey->GetIntVector( "Pos" );

									int fCollisionTypeFlags = COLLIDE_EVERYTHING;
									QString strCollideType = pVoxelKey->GetString( "CollideType", "" );
									if ( !strCollideType.isEmpty() )
									{
										fCollisionTypeFlags = COLLIDE_NOTHING;
										QStringList flags = strCollideType.split( " " );
										for ( int i = 0; i < flags.size(); ++i )
										{
											fCollisionTypeFlags |= GetVoxelCollisionFlagFromString( flags[i] );
										}
									}

									int fCollisionFlags = COLLIDE_EVERYTHING;
									QString strCollideAgainst = pVoxelKey->GetString( "CollideAgainst", "" );
									if ( !strCollideAgainst.isEmpty() )
									{
										fCollisionFlags = COLLIDE_NOTHING;
										QStringList flags = strCollideAgainst.split( " " );
										for ( int i = 0; i < flags.size(); ++i )
										{
											fCollisionFlags |= GetVoxelCollisionFlagFromString( flags[i] );
										}
									}

									bool bAnchor = ( pVoxelKey->GetInt( "Anchor", 1 ) != 0 );

									for ( CKeyValues *pSurfaceKey = pVoxelKey->FindKey( "Surface" ); pSurfaceKey != NULL; pSurfaceKey = pSurfaceKey->GetNextKey() )
									{
										CKeyValues *pPosKey = pSurfaceKey->FindKey( "Pos" );
										CKeyValues *pNormalKey = pSurfaceKey->FindKey( "Normal" );

										if ( pPosKey != NULL && pNormalKey != NULL )
										{
											vox.AddSubSurface( pSurfaceKey->GetIntVector( "Pos" ), pSurfaceKey->GetIntVector( "Normal" ) );
										}
										else if ( pPosKey != NULL )
										{
											vox.MarkEntirePosition( pSurfaceKey->GetIntVector( "Pos" ) );
										}
										else if ( pNormalKey != NULL )
										{
											vox.MarkEntireSurface( pSurfaceKey->GetIntVector( "Normal" ) );
										}
									}

									vox.Init( ivPos, fCollisionTypeFlags, fCollisionFlags, bAnchor, false );
								}
							}
						}
						else if ( strKeyName == "EmbeddedVoxels" )
						{
							for ( CKeyValues *pVoxelKey = pChildKey->GetFirstSubKey(); pVoxelKey != NULL; pVoxelKey = pVoxelKey->GetNextKey() )
							{
								if ( QString( "Voxel" ) == pVoxelKey->GetName() )
								{
									itemData.m_collisionVoxels.resize( itemData.m_collisionVoxels.size() + 1 );
									OccupiedVoxel &vox = itemData.m_collisionVoxels.last();

									IntVector3D ivPos = pVoxelKey->GetIntVector( "Pos" ) + IntVector3D( 0, 0, -1 );
									vox.Init( ivPos, COLLIDE_NOTHING, COLLIDE_NOTHING, false, true );
								}
								else if ( QString( "Volume" ) == pVoxelKey->GetName() )
								{
									IntVector3D ivPos1 = pVoxelKey->GetIntVector( "Pos1" );
									IntVector3D ivPos2 = pVoxelKey->GetIntVector( "Pos2" );
									IntVector3D ivMins = GetMins( ivPos1, ivPos2 );
									IntVector3D ivMaxs = GetMaxs( ivPos1, ivPos2 );

									for ( int x = ivMins.x(); x <= ivMaxs.x(); ++x )
									{
										for ( int y = ivMins.y(); y <= ivMaxs.y(); ++y )
										{
											for ( int z = ivMins.z(); z <= ivMaxs.z(); ++z )
											{
												itemData.m_collisionVoxels.resize( itemData.m_collisionVoxels.size() + 1 );
												OccupiedVoxel &vox = itemData.m_collisionVoxels.last();
												vox.Init( IntVector3D( 0, 0, -1 ) + IntVector3D( x, y, z ), COLLIDE_NOTHING, COLLIDE_NOTHING, false, true );
											}
										}
									}
								}
							}
						}
						else if ( strKeyName == "EmbedFace" )
						{
							for ( CKeyValues *pSolidKey = pChildKey->GetFirstSubKey(); pSolidKey != NULL; pSolidKey = pSolidKey->GetNextKey() )
							{
								if ( QString( "Solid" ) == pSolidKey->GetName() )
								{
									itemData.m_embedFaceSolids.resize( itemData.m_embedFaceSolids.size() + 1 );
									EmbedSolid &solid = itemData.m_embedFaceSolids.last();

									solid.m_ivCenter = pSolidKey->GetIntVector( "Center" );
									solid.m_ivDimensions = pSolidKey->GetIntVector( "Dimensions" );
									solid.m_Grid = GetGridTypeFromString( pSolidKey->GetString( "Grid", "" ) );
								}
							}
						}
						else if ( strKeyName == "Overlay" )
						{
							itemData.m_faceOverlays.resize( itemData.m_faceOverlays.size() + 1 );
							OverlayData_t &overlay = itemData.m_faceOverlays.last();

							overlay.m_strMaterial = pChildKey->GetString( "Material", "" );
							overlay.m_strTargetName = pChildKey->GetString( "TargetName", "" );
							overlay.m_ivCenter = pChildKey->GetIntVector( "Center" );
							overlay.m_ivDimensions = pChildKey->GetIntVector( "Dimensions" );
							overlay.m_nRotation = pChildKey->GetInt( "Rotation", 0 );
						}
						else if ( strKeyName == "Inputs" )
						{
							for ( CKeyValues *pInputKey = pChildKey->GetFirstSubKey(); pInputKey != NULL; pInputKey = pInputKey->GetNextKey() )
							{
								ConnectionType_t type = GetConnectionTypeFromName( pInputKey->GetName() );
								if ( type != INVALID_CONNECTION_TYPE )
								{
									itemData.m_inputStrings[type].m_strActivate = pInputKey->GetString( "Activate", "" );
									itemData.m_inputStrings[type].m_strDeactivate = pInputKey->GetString( "Deactivate", "" );
								}
							}
						}
						else if ( strKeyName == "Outputs" )
						{
							for ( CKeyValues *pOutputKey = pChildKey->GetFirstSubKey(); pOutputKey != NULL; pOutputKey = pOutputKey->GetNextKey() )
							{
								ConnectionType_t type = GetConnectionTypeFromName( pOutputKey->GetName() );
								if ( type != INVALID_CONNECTION_TYPE )
								{
									itemData.m_outputStrings[type].m_strActivate = pOutputKey->GetString( "Activate", "" );
									itemData.m_outputStrings[type].m_strDeactivate = pOutputKey->GetString( "Deactivate", "" );
								}
							}
						}
						else if ( strKeyName == "ConnectionPoints" )
						{
							for ( CKeyValues *pPointKey = pChildKey->GetFirstSubKey(); pPointKey != NULL; pPointKey = pPointKey->GetNextKey() )
							{
								QString strPointKeyName = pPointKey->GetName();
								int nPriority = pPointKey->GetInt( "Priority", 0 );
								if ( strPointKeyName == "Point" )
								{
									AddConnectionPoint(
										pPointKey->GetVector( "Pos" ),
										pPointKey->GetIntVector( "Dir" ),
										pPointKey->GetVector( "SignageOffset" ),
										nPriority,
										pPointKey->GetInt( "GroupID", 0 ),
										itemData );
								}
							}
						}
					}
				}
			}
			else if ( QString( "Renderables" ) == pItemKey->GetName() )
			{
				for ( CKeyValues *pRenderableKey = pItemKey->GetFirstSubKey(); pRenderableKey != NULL; pRenderableKey = pRenderableKey->GetNextKey() )
				{
					if ( QString( "Item" ) == pRenderableKey->GetName() )
					{
						m_RenderableData.resize( m_RenderableData.size() + 1 );
						RenderableData_t &renderableData = m_RenderableData.last();

						renderableData.m_strType = pRenderableKey->GetString( "Type", "" );
						renderableData.m_model.m_strModelName = pRenderableKey->GetString( "Model", "" );

						CKeyValues *pAnimKey = pRenderableKey->FindKey( "Animations" );
						if ( pAnimKey != NULL )
						{
							for ( int i = 0; i < ANIM_COUNT; ++i )
							{
								renderableData.m_animToSequences[i] = pAnimKey->GetInt( g_AnimSequenceStrings[i], 0 );
							}
						}
					}
				}
			}
		}
	}

	pKeyValues->deleteThis();
}

//-----------------------------------------------------------------------------
// Purpose: Create a new item instance from an item data index
//-----------------------------------------------------------------------------
CEditorItemBase *CEditorItemFactory::CreateItemFromItemIndex( int iItemDataIndex, const IntVector3D &ivVoxelPos, const IntVector3D &ivAngles )
{
	if ( iItemDataIndex == -1 )
	{
		return NULL;
	}

	CEditorItemBase *pNewItem = ( this->*( m_ItemData[iItemDataIndex].m_pItemCreateFunc ) )();
	pNewItem->Initialize( GetNextItemID(), ivVoxelPos, ivAngles, &m_ItemData[iItemDataIndex] );
	m_EditorItems.push_back( pNewItem );
	pNewItem->OnCreated();
	g_ItemManager.ItemsNeedUpdating();

	return pNewItem;
}

//-----------------------------------------------------------------------------
// Purpose: Create a new item instance by type string
//-----------------------------------------------------------------------------
CEditorItemBase *CEditorItemFactory::CreateItem( const QString &strItemType, const IntVector3D &ivVoxelPos, const IntVector3D &ivAngles )
{
	unsigned int iItemDataIndex = GetItemDataIndexFromType( strItemType );
	CEditorItemBase *pItem = CreateItemFromItemIndex( (int)iItemDataIndex, ivVoxelPos, ivAngles );
	return pItem;
}

//-----------------------------------------------------------------------------
// Purpose: Create an item dragged from the editor palette
//-----------------------------------------------------------------------------
CEditorItemBase *CEditorItemFactory::CreateItemFromPalette( int nItemDataIndex, int nItemSubType, const IntVector3D &ivVoxelPos )
{
	CEditorItemBase *pItem = CreateItemFromItemIndex( nItemDataIndex, ivVoxelPos, IntVector3D( 0, 0, 0 ) );
	if ( pItem != NULL )
	{
		pItem->CreateSubItemsBase();
		pItem->SetDroppedIn( false );
		if ( pItem->m_pItemData->m_SubTypes.size() > 1 )
		{
			pItem->SetPropertyValue( pItem->m_pItemData->m_SubTypeProperty, QString::number( nItemSubType ) );
		}
	}

	return pItem;
}

//-----------------------------------------------------------------------------
// Purpose: Duplicate an existing item and record an undoable add action
//-----------------------------------------------------------------------------
CEditorItemBase *CEditorItemFactory::CopyItem( const CEditorItemBase *pSourceItem )
{
	CEditorItemBase *pCopy = g_ItemManager.CreateItem( pSourceItem->m_pItemData->m_strType, pSourceItem->GetVoxelPos(), pSourceItem->GetAngles() );
	pCopy->Copy( pSourceItem );

	CAddObject *pAddObject = new CAddObject( true, pCopy );
	CActionFactory::Get()->AddAction( pAddObject );

	pCopy->SetDroppedIn( false );

	if ( !pCopy->IsFullyFormed() )
	{
		qDebug() << "Copied item," << pCopy->m_pItemData->m_strType << ", is not fully formed!  DELETING!";

		QVector< CEditorItemBase * > itemsToDelete;
		itemsToDelete.push_back( pCopy );
		pCopy->GetSubItems( itemsToDelete );
		pCopy->DeleteAllConnectionsOfType( CONNECTION_TYPE_ANY );

		while ( !itemsToDelete.isEmpty() )
		{
			DeleteItem( itemsToDelete.last(), true );
			itemsToDelete.pop_back();
		}
	}

	return pCopy;
}

//-----------------------------------------------------------------------------
// Purpose: Delete the first item at the given voxel position
//-----------------------------------------------------------------------------
bool CEditorItemFactory::DeleteItemAt( const IntVector3D &ivPos )
{
	CEditorItemBase *pItem = GetFirstItemAt( ivPos, IntVector3D( 0, 0, 0 ) );
	if ( pItem == NULL )
	{
		return false;
	}

	return DeleteItem( pItem );
}

//-----------------------------------------------------------------------------
// Purpose: Permanently delete an item from active or deferred lists
//-----------------------------------------------------------------------------
bool CEditorItemFactory::DeleteItem( CEditorItemBase *pItem, bool bForce )
{
	if ( pItem == NULL || ( !pItem->IsDeletable() && !bForce ) )
	{
		return false;
	}

	int nItemIndex = m_EditorItemsMarkedForDeletion.indexOf( pItem );
	if ( nItemIndex != -1 )
	{
		m_EditorItemsMarkedForDeletion.remove( nItemIndex );
	}
	else
	{
		nItemIndex = GetItemIndex( pItem );
		if ( nItemIndex == -1 )
		{
			return false;
		}
		m_EditorItems.remove( nItemIndex );
	}

	delete pItem;
	return true;
}

//-----------------------------------------------------------------------------
// Purpose: Move an item to the marked-for-deletion list (for undo support)
//-----------------------------------------------------------------------------
void CEditorItemFactory::MarkItemDeleted( CEditorItemBase *pItem )
{
	bool bPreviousDeleteState = pItem->IsMarkedAsDeleted();
	pItem->MarkAsDeleted( true );
	if ( pItem->IsMarkedAsDeleted() != bPreviousDeleteState )
	{
		int itemIndex = m_EditorItems.indexOf( pItem );
		m_EditorItems.remove( itemIndex );
		m_EditorItemsMarkedForDeletion.push_back( pItem );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Restore an item from the marked-for-deletion list
//-----------------------------------------------------------------------------
void CEditorItemFactory::MarkItemNotDeleted( CEditorItemBase *pItem )
{
	bool bPreviousDeleteState = pItem->IsMarkedAsDeleted();
	pItem->MarkAsDeleted( false );
	if ( pItem->IsMarkedAsDeleted() != bPreviousDeleteState )
	{
		int itemIndex = m_EditorItemsMarkedForDeletion.indexOf( pItem );
		m_EditorItemsMarkedForDeletion.remove( itemIndex );
		m_EditorItems.push_back( pItem );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Return index of an active item, or -1 if null/deleted/missing
//-----------------------------------------------------------------------------
int CEditorItemFactory::GetItemIndex( CEditorItemBase *pItem )
{
	if ( pItem == NULL || pItem->IsMarkedAsDeleted() )
	{
		return -1;
	}

	return m_EditorItems.indexOf( pItem );
}

//-----------------------------------------------------------------------------
// Purpose: Find first item occupying ivPos (and optionally matching vNormal)
//-----------------------------------------------------------------------------
CEditorItemBase *CEditorItemFactory::GetFirstItemAt( const IntVector3D &ivPos, const IntVector3D &vNormal ) const
{
	for ( int i = 0; i < m_EditorItems.size(); ++i )
	{
		if ( m_EditorItems[i]->IsVoxelWithinExtents( ivPos ) || ivPos == m_EditorItems[i]->GetVoxelPos() )
		{
			if ( vNormal.isNull() || m_EditorItems[i]->GetUp() == vNormal )
			{
				return m_EditorItems[i];
			}
		}
	}

	return NULL;
}

//-----------------------------------------------------------------------------
// Purpose: Gather all items occupying or positioned at ivPos
//-----------------------------------------------------------------------------
void CEditorItemFactory::GetItemsAt( const IntVector3D &ivPos, QVector< CEditorItemBase * > *pItemVector ) const
{
	for ( int i = 0; i < m_EditorItems.size(); ++i )
	{
		if ( m_EditorItems[i]->IsVoxelWithinExtents( ivPos ) || ivPos == m_EditorItems[i]->GetVoxelPos() )
		{
			pItemVector->push_back( m_EditorItems[i] );
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Gather all unique items anchored within the given voxel bounding box
//-----------------------------------------------------------------------------
void CEditorItemFactory::GetAnchoredItemsInBound( const IntVector3D &ivMins, const IntVector3D &ivMaxs, QVector< CEditorItemBase * > *pItemVector ) const
{
	for ( int x = ivMins.x(); x <= ivMaxs.x(); ++x )
	{
		for ( int y = ivMins.y(); y <= ivMaxs.y(); ++y )
		{
			for ( int z = ivMins.z(); z <= ivMaxs.z(); ++z )
			{
				IntVector3D ivPos( x, y, z );
				if ( g_TestChamber.IsPositionInBound( ivPos ) )
				{
					const QVector< CollisionEntry_t > *vCollision = g_TestChamber.GetVoxelExtraData( ivPos ).GetCollisionEntries();
					if ( vCollision != NULL )
					{
						for ( int i = 0; i < vCollision->size(); ++i )
						{
							const CollisionEntry_t &collisionEntry = ( *vCollision )[i];
							if ( collisionEntry.m_pVox->IsAnchorPoint() && !pItemVector->contains( collisionEntry.m_pItem ) )
							{
								pItemVector->push_back( collisionEntry.m_pItem );
							}
						}
					}
				}
			}
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Create a connection between two items
//-----------------------------------------------------------------------------
CEditorItemConnection *CEditorItemFactory::CreateConnection( CEditorItemBase *pSender, CEditorItemBase *pReceiver, ConnectionType_t type, bool bDuringLoad, bool bUpdateAntlines )
{
	CEditorItemConnection *pConnection = NULL;

	if ( type == CONNECTION_STANDARD || type == CONNECTION_TBEAM_POLARITY )
	{
		pConnection = new CEditorItemConnectionAntLine();
		pConnection->SetType( type );
		if ( bUpdateAntlines )
		{
			g_TestChamber.AntLineNeedsUpdate();
		}
	}
	else
	{
		pConnection = new CEditorItemConnection();
	}

	pConnection->SetSender( pSender );
	pConnection->SetReceiver( pReceiver );
	pConnection->SetType( type );

	pSender->AddOutput( pConnection );
	pReceiver->AddInput( pConnection, bDuringLoad );

	m_EditorConnections.push_back( pConnection );
	pConnection->OnUpdate();

	return pConnection;
}

//-----------------------------------------------------------------------------
// Purpose: Permanently delete a connection
//-----------------------------------------------------------------------------
void CEditorItemFactory::DeleteConnection( CEditorItemConnection *pConnection )
{
	if ( pConnection == NULL )
	{
		return;
	}

	if ( !pConnection->IsMarkedAsDeleted() )
	{
		if ( pConnection->GetSender() != NULL )
		{
			pConnection->GetSender()->RemoveOutput( pConnection );
		}
		if ( pConnection->GetReceiver() != NULL )
		{
			pConnection->GetReceiver()->RemoveInput( pConnection );
		}
	}

	int nConnectionIndex = m_EditorConnnectionsMarkedForDeletion.indexOf( pConnection );
	if ( nConnectionIndex != -1 )
	{
		m_EditorConnnectionsMarkedForDeletion.remove( nConnectionIndex );
	}
	else
	{
		nConnectionIndex = GetConnectionIndex( pConnection );
		if ( nConnectionIndex == -1 )
		{
			return;
		}
		m_EditorConnections.remove( nConnectionIndex );
	}

	delete pConnection;
}

//-----------------------------------------------------------------------------
// Purpose: Move a connection to the marked-for-deletion list
//-----------------------------------------------------------------------------
bool CEditorItemFactory::MarkConnectionDeleted( CEditorItemConnection *pConnection )
{
	int nIndex = GetConnectionIndex( pConnection );
	if ( nIndex == -1 )
	{
		return false;
	}

	m_EditorConnections.remove( nIndex );
	m_EditorConnnectionsMarkedForDeletion.push_back( pConnection );
	pConnection->MarkAsDeleted( true );

	pConnection->GetSender()->RemoveOutput( pConnection );
	pConnection->GetReceiver()->RemoveInput( pConnection );

	return true;
}

//-----------------------------------------------------------------------------
// Purpose: Restore a connection from the marked-for-deletion list
//-----------------------------------------------------------------------------
bool CEditorItemFactory::MarkConnectionNotDeleted( CEditorItemConnection *pConnection )
{
	if ( pConnection == NULL )
	{
		return false;
	}

	int nIndex = m_EditorConnnectionsMarkedForDeletion.indexOf( pConnection );
	if ( nIndex == -1 )
	{
		return false;
	}

	m_EditorConnnectionsMarkedForDeletion.remove( nIndex );
	m_EditorConnections.push_back( pConnection );
	pConnection->MarkAsDeleted( false );

	pConnection->GetSender()->AddOutput( pConnection );
	pConnection->GetReceiver()->AddInput( pConnection, false );

	return true;
}

//-----------------------------------------------------------------------------
// Purpose: Return existing connection from pSender to pReceiver, or NULL
//-----------------------------------------------------------------------------
CEditorItemConnection *CEditorItemFactory::ConnectionExists( CEditorItemBase *pSender, CEditorItemBase *pReceiver )
{
	for ( int i = 0; i < m_EditorConnections.size(); ++i )
	{
		if ( m_EditorConnections[i]->GetSender() == pSender && m_EditorConnections[i]->GetReceiver() == pReceiver )
		{
			return m_EditorConnections[i];
		}
	}

	return NULL;
}

//-----------------------------------------------------------------------------
// Purpose: Return index of an active connection, or -1
//-----------------------------------------------------------------------------
int CEditorItemFactory::GetConnectionIndex( CEditorItemConnection *pConnection )
{
	if ( pConnection == NULL )
	{
		return -1;
	}

	return m_EditorConnections.indexOf( pConnection );
}

//-----------------------------------------------------------------------------
// Purpose: Serialize all active items and connections to KeyValues
//-----------------------------------------------------------------------------
void CEditorItemFactory::WriteDataToKeyValues( CKeyValues *pKeyValues )
{
	if ( m_EditorItems.size() > 0 )
	{
		CKeyValues *pItemsBaseKey = pKeyValues->CreateKey( "Items" );

		for ( int i = 0; i < m_EditorItems.size(); ++i )
		{
			CEditorItemBase *pItem = m_EditorItems[i];
			CKeyValues *pItemKey = pItemsBaseKey->CreateKey( "Item" );

			pItemKey->SetInt( "Index", i );
			pItemKey->SetString( "Type", pItem->m_pItemData->m_strType );
			pItemKey->SetInt( "Deletable", pItem->IsDeletable() ? 1 : 0 );
			pItemKey->SetIntVector( "VoxelPos", pItem->GetVoxelPos() );
			pItemKey->SetVector( "LocalPos", pItem->GetLocalPos() );
			pItemKey->SetIntVector( "Angles", pItem->GetAngles() );

			const QMap< ItemPropertyType_t, QString > &itemProperties = pItem->GetProperties();
			for ( int j = 0; j < ITEM_PROPERTY_COUNT; ++j )
			{
				ItemPropertyType_t propType = (ItemPropertyType_t)j;
				if ( itemProperties.contains( propType ) )
				{
					pItemKey->SetString( m_ItemPropertyData[j].m_strSaveFileName, itemProperties[propType] );
				}
			}

			pItem->SaveExtraData( pItemKey );
		}
	}

	if ( m_EditorConnections.size() > 0 )
	{
		CKeyValues *pConnectionsBaseKey = pKeyValues->CreateKey( "Connections" );

		for ( int i = 0; i < m_EditorConnections.size(); ++i )
		{
			CKeyValues *pConnectionKey = pConnectionsBaseKey->CreateKey( "Connection" );
			pConnectionKey->SetInt( "Sender", GetItemIndex( m_EditorConnections[i]->GetSender() ) );
			pConnectionKey->SetInt( "Receiver", GetItemIndex( m_EditorConnections[i]->GetReceiver() ) );
			pConnectionKey->SetString( "Type", m_ConnectionSaveNames[ m_EditorConnections[i]->GetType() ] );
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Deserialize all items and connections from KeyValues
//-----------------------------------------------------------------------------
void CEditorItemFactory::ReadDataFromKeyValues( CKeyValues *pKeyValues )
{
	ClearData();

	QMap< int, CEditorItemBase * > itemIndexMap;

	CKeyValues *pItemsBaseKey = pKeyValues->FindKey( "Items" );
	if ( pItemsBaseKey != NULL )
	{
		for ( CKeyValues *pItemKey = pItemsBaseKey->GetFirstSubKey(); pItemKey != NULL; pItemKey = pItemKey->GetNextKey() )
		{
			if ( QString( "Item" ) == pItemKey->GetName() )
			{
				QString strItemType = pItemKey->GetString( "Type", "" );
				if ( IsValidItemType( strItemType ) )
				{
					IntVector3D ivVoxelPos = pItemKey->GetIntVector( "VoxelPos" );
					QVector3D vLocalPos = pItemKey->GetVector( "LocalPos" );
					IntVector3D ivAngles = pItemKey->GetIntVector( "Angles" );

					CEditorItemBase *pItem = CreateItem( strItemType, ivVoxelPos, ivAngles );
					if ( pItem != NULL )
					{
						pItem->SetLocalPos( vLocalPos );

						const QMap< ItemPropertyType_t, QString > &itemProperties = pItem->GetProperties();
						for ( int j = 0; j < ITEM_PROPERTY_COUNT; ++j )
						{
							ItemPropertyType_t propType = (ItemPropertyType_t)j;
							if ( itemProperties.contains( propType ) )
							{
								QString strValue = pItemKey->GetString( m_ItemPropertyData[j].m_strSaveFileName, m_ItemPropertyData[j].m_strDefaultValue );
								pItem->SetPropertyValue( propType, strValue, false );
							}
						}

						pItem->LoadExtraData( pItemKey );

						int nLoadedIndex = pItemKey->GetInt( "Index", 0 );
						itemIndexMap.insert( nLoadedIndex, pItem );
					}
				}
			}
		}
	}

	CKeyValues *pConnectionsBaseKey = pKeyValues->FindKey( "Connections" );
	if ( pConnectionsBaseKey != NULL )
	{
		for ( CKeyValues *pConnectionKey = pConnectionsBaseKey->GetFirstSubKey(); pConnectionKey != NULL; pConnectionKey = pConnectionKey->GetNextKey() )
		{
			if ( QString( "Connection" ) == pConnectionKey->GetName() )
			{
				int iSenderIndex = pConnectionKey->GetInt( "Sender", -1 );
				int iReceiverIndex = pConnectionKey->GetInt( "Receiver", -1 );
				ConnectionType_t type = GetConnectionTypeFromName( pConnectionKey->GetString( "Type", "" ) );

				if ( type != CONNECTION_TYPE_COUNT )
				{
					CEditorItemBase *pSender = NULL;
					if ( iSenderIndex >= 0 && itemIndexMap.contains( iSenderIndex ) )
					{
						pSender = itemIndexMap[iSenderIndex];
					}
					else
					{
						qDebug() << "Invalid sender in connection! Sender: " << iSenderIndex;
					}

					CEditorItemBase *pReceiver = NULL;
					if ( iReceiverIndex >= 0 && itemIndexMap.contains( iReceiverIndex ) )
					{
						pReceiver = itemIndexMap[iReceiverIndex];
					}
					else
					{
						qDebug() << "Invalid receiver in connection! Receiver: " << iReceiverIndex;
					}

					if ( pSender != NULL && pReceiver != NULL )
					{
						CreateConnection( pSender, pReceiver, type, true, true );
					}
				}
			}
		}
	}

	VerifyAllItems();

	for ( int i = 0; i < m_EditorItems.size(); ++i )
	{
		m_EditorItems[i]->InvalidateTransforms();
	}

	ItemsNeedUpdating();
}

//-----------------------------------------------------------------------------
// Purpose: Verify all items are fully formed and delete any broken items
//-----------------------------------------------------------------------------
bool CEditorItemFactory::VerifyAllItems( void )
{
	bool bAllValid = true;
	QVector< CEditorItemBase * > itemsToDelete;

	for ( int i = 0; i < m_EditorItems.size(); ++i )
	{
		CEditorItemBase *pItem = m_EditorItems[i];
		if ( !pItem->IsFullyFormed() )
		{
			qDebug() << "Loaded item," << pItem->m_pItemData->m_strType << ", is not fully formed!  DELETING!";
			itemsToDelete.push_back( pItem );
			pItem->GetSubItems( itemsToDelete );
			bAllValid = false;
		}
	}

	while ( !itemsToDelete.isEmpty() )
	{
		CEditorItemBase *pItem = itemsToDelete.last();
		pItem->DeleteAllConnectionsOfType( CONNECTION_TYPE_ANY );
		DeleteItem( pItem, true );
		itemsToDelete.pop_back();
	}

	itemsToDelete.clear();
	return bAllValid;
}

//-----------------------------------------------------------------------------
// Purpose: Export trigger_hurt and trigger_multiple entities for a goo span
//-----------------------------------------------------------------------------
void CEditorItemFactory::CreateGooTriggers( const IntVector3D &ivStartPos, const IntVector3D &ivEndPos, ExportLimitData_t &limit, QString *pStrExport )
{
	QVector3D vCenter(
		( ivStartPos.x() + 0.5f ) * 128.0f,
		( ivStartPos.y() + 0.5f ) * 128.0f,
		( ivStartPos.z() + 0.5f ) * 128.0f );

	VMFEntityGenericHeader( QString( "trigger_hurt" ), QString( "" ), limit, pStrExport );
	if ( pStrExport != NULL )
	{
		*pStrExport += "\t\"damage\" \"1000\"\n"
					   "\t\"damagecap\" \"1000\"\n"
					   "\t\"damagemodel\" \"0\"\n"
					   "\t\"damagetype\" \"262144\"\n"
					   "\t\"nodmgforce\" \"0\"\n"
					   "\t\"spawnflags\" \"4097\"\n"
					   "\t\"StartDisabled\" \"0\"\n";
		*pStrExport += VMFIntVector3D( QString( "origin" ), IntVector3D::FromQVector3D( vCenter ) );
	}
	CreateGooTrigger( ivStartPos, ivEndPos, 0.4f, limit, pStrExport );
	if ( pStrExport != NULL )
	{
		*pStrExport += "}\n";
	}

	VMFEntityGenericHeader( QString( "trigger_multiple" ), QString( "" ), limit, pStrExport );
	if ( pStrExport != NULL )
	{
		*pStrExport += "\t\"spawnflags\" \"4104\"\n"
					   "\t\"StartDisabled\" \"0\"\n"
					   "\t\"wait\" \"0.1\"\n";
		*pStrExport += VMFIntVector3D( QString( "origin" ), IntVector3D::FromQVector3D( vCenter ) );
		*pStrExport += "\tconnections\n"
					   "\t{\n"
					   "\t\t\"OnStartTouch\" \"!activator\x1B" "SilentDissolve\x1B\x1B" "0\x1B-1\"\n"
					   "\t\t\"OnStartTouch\" \"!activator\x1B" "Kill\x1B\x1B" "0.1\x1B-1\"\n"
					   "\t}\n";
	}
	CreateGooTrigger( ivStartPos, ivEndPos, 0.8f, limit, pStrExport );
	if ( pStrExport != NULL )
	{
		*pStrExport += "}\n";
	}
}

//-----------------------------------------------------------------------------
// Purpose: Export all chamber items, goo triggers, lights, indicators, and antlines to VMF
//-----------------------------------------------------------------------------
void CEditorItemFactory::ExportItemsToVMF( QString *pStrExport )
{
	m_bDisableItemsNeedUpdating = true;

	QVector< CEditorItemBase * > extraItems;
	IntVector3D ivChamberSize = g_TestChamber.GetChamberSize();

	QVector< CEditorItemBase * > gooItems;
	g_ItemManager.GetItemsOfDataType( QString( "ITEM_GOO" ), gooItems );

	IntVector3D INVALID_POS( -1, -1, -1 );
	IntVector3D ivStartPos = INVALID_POS;
	IntVector3D ivEndPos = INVALID_POS;

	ExportLimitData_t &gooLimit = g_ExportLimitDetailedData.GetItemExportLimit( QString( "ITEM_GOO" ) );

	for ( int z = 0; z < ivChamberSize.z(); ++z )
	{
		for ( int x = 0; x < ivChamberSize.x(); ++x )
		{
			ivStartPos = INVALID_POS;
			ivEndPos = INVALID_POS;

			for ( int y = 0; y < ivChamberSize.y(); ++y )
			{
				if ( !gooItems.isEmpty() )
				{
					IntVector3D ivPos( x, y, z );
					if ( g_TestChamber.GetVoxel( ivPos ).m_gooState == GOO_TOP )
					{
						if ( ivStartPos == INVALID_POS )
						{
							ivStartPos = ivPos;
						}
						ivEndPos = ivPos;
					}
					else if ( ivStartPos != INVALID_POS && ivEndPos != INVALID_POS && z == ivStartPos.z() )
					{
						CreateGooTriggers( ivStartPos, ivEndPos, gooLimit, pStrExport );
						ivStartPos = INVALID_POS;
						ivEndPos = INVALID_POS;
					}
				}

				AddLightInstanceItem( x, y, z, extraItems );
			}

			if ( !gooItems.isEmpty() && ivStartPos != INVALID_POS && ivEndPos != INVALID_POS )
			{
				CreateGooTriggers( ivStartPos, ivEndPos, gooLimit, pStrExport );
			}
		}
	}

	QVector< CEditorItemBase * > indicatorItems;
	AddIndicatorItems( indicatorItems );

	for ( int i = 0; i < m_EditorItems.size(); ++i )
	{
		if ( m_EditorItems[i] != NULL && !m_EditorItems[i]->IsMarkedAsDeleted() )
		{
			m_EditorItems[i]->OnPreExport();
		}
	}

	for ( int i = 0; i < m_EditorItems.size(); ++i )
	{
		if ( m_EditorItems[i] != NULL && !m_EditorItems[i]->IsMarkedAsDeleted() )
		{
			ExportLimitData_t &limit = g_ExportLimitDetailedData.GetItemExportLimit( m_EditorItems[i]->m_pItemData->m_nItemDataIndex );
			m_EditorItems[i]->Export( limit, pStrExport );
			m_EditorItems[i]->ExportOverlays( limit, pStrExport );
		}
	}

	for ( int i = 0; i < m_EditorItems.size(); ++i )
	{
		if ( m_EditorItems[i] != NULL && !m_EditorItems[i]->IsMarkedAsDeleted() )
		{
			m_EditorItems[i]->OnPostExport();
		}
	}

	CItemBarrierAnchor::ExportAllFrames( pStrExport );

	while ( !indicatorItems.isEmpty() )
	{
		CEditorItemBase *pItem = indicatorItems.last();
		const QVector< CEditorItemConnection * > &inputs = pItem->GetInputs();
		for ( int i = 0; i < inputs.size(); ++i )
		{
			DeleteConnection( inputs[i] );
		}
		DeleteItem( pItem );
		indicatorItems.pop_back();
	}

	for ( int i = 0; i < m_EditorConnections.size(); ++i )
	{
		if ( m_EditorConnections[i] != NULL )
		{
			m_EditorConnections[i]->Export( g_ExportLimitDetailedData.m_antlines, pStrExport );
		}
	}

	while ( !extraItems.isEmpty() )
	{
		g_ItemManager.DeleteItem( extraItems.last(), true );
		extraItems.pop_back();
	}

	m_bDisableItemsNeedUpdating = false;
}

//-----------------------------------------------------------------------------
// Purpose: Place temporary ambient point lights on every 4th empty voxel
//-----------------------------------------------------------------------------
void CEditorItemFactory::AddLightInstanceItem( int x, int y, int z, QVector< CEditorItemBase * > &extraItems )
{
	if ( ( x % 4 ) == 0 && ( y % 4 ) == 0 && ( z % 4 ) == 0 )
	{
		const VoxelData_t &voxel = g_TestChamber.GetVoxel( x, y, z );
		if ( !voxel.m_bSolid )
		{
			extraItems.push_back( g_ItemManager.CreateItem( QString( "ITEM_POINT_LIGHT" ), IntVector3D( x, y, z ), IntVector3D( 0, 0, 0 ) ) );
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Create temporary indicator toggle and panel items for VMF export
//-----------------------------------------------------------------------------
void CEditorItemFactory::AddIndicatorItems( QVector< CEditorItemBase * > &vItems )
{
	int iNumItems = m_EditorItems.size();
	for ( int i = 0; i < iNumItems; ++i )
	{
		CEditorItemBase *pItem = m_EditorItems[i];
		if ( pItem->GetOutputCountForType( CONNECTION_STANDARD ) > 0 || pItem->GetOutputCountForType( CONNECTION_TBEAM_POLARITY ) > 0 )
		{
			CEditorItemBase *pIndicatorToggle = CreateItem( QString( "ITEM_INDICATOR_TOGGLE" ), pItem->GetVoxelPos(), IntVector3D( 0, 0, 0 ) );
			vItems.push_back( pIndicatorToggle );
			CreateConnection( pItem, pIndicatorToggle, CONNECTION_STANDARD, false, false );
			pIndicatorToggle->SetPropertyValue( ITEM_PROPERTY_INDICATOR_NAME, "@" + pItem->m_pItemData->m_strTargetName + QString::number( pItem->GetID() ) + "_indicator" );
		}
	}

	for ( int i = 0; i < m_EditorConnections.size(); ++i )
	{
		if ( m_EditorConnections[i]->GetType() == CONNECTION_STANDARD || m_EditorConnections[i]->GetType() == CONNECTION_TBEAM_POLARITY )
		{
			CEditorItemConnectionAntLine *pAntLine = static_cast< CEditorItemConnectionAntLine * >( m_EditorConnections[i] );
			CEditorItemBase *pPanel = pAntLine->CreateIndicatorPanelItem();
			if ( pPanel != NULL )
			{
				vItems.push_back( pPanel );
				CreateConnection( pAntLine->GetSender(), pPanel, CONNECTION_STANDARD, false, false );
			}
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Export embedded world solids for all active items
//-----------------------------------------------------------------------------
void CEditorItemFactory::ExportWorldSolidsForItems( QString *pStrExport )
{
	for ( int i = 0; i < m_EditorItems.size(); ++i )
	{
		ExportLimitData_t &limit = g_ExportLimitDetailedData.GetItemExportLimit( m_EditorItems[i]->m_pItemData->m_nItemDataIndex );
		m_EditorItems[i]->ExportWorldSolidsForItem( limit, pStrExport );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Update item selection states based on the current carat bounds
//-----------------------------------------------------------------------------
void CEditorItemFactory::SelectItemsInCarat( void )
{
	if ( g_nOpState == VWPT_PRESS_PIECE || g_nOpState == VWPT_PRESS_PIECE_LOCK )
	{
		return;
	}

	int nHits = 0;
	CEditorItemBase *pFirstItem = NULL;

	for ( int i = 0; i < m_EditorItems.size(); ++i )
	{
		CEditorItemBase *pItem = GetItemAtIndex( i );
		if ( !pItem->m_pItemData->m_bPseudoHandle )
		{
			IntVector3D ivCaratNormal = g_ivSurfaceNormals[ g_TestChamber.m_carat.GetCurrentCarat().m_planeSide ];
			if ( ( !g_TestChamber.m_carat.IsSurfaceSelection() || ivCaratNormal == pItem->GetUp() ) &&
				 pItem->IsBoundIntersectingWithAnchorPoint( g_TestChamber.m_carat.GetMins(), g_TestChamber.m_carat.GetMaxs() ) )
			{
				if ( nHits > 0 )
				{
					CSelectItem *pSelectItem = new CSelectItem( pItem, SELECT_STATE_ONE_OF_MANY );
					CActionFactory::Get()->AddAction( pSelectItem );
				}
				else
				{
					pFirstItem = pItem;
				}
				++nHits;
			}
			else
			{
				CSelectItem *pSelectItem = new CSelectItem( pItem, SELECT_STATE_UNSELECTED );
				CActionFactory::Get()->AddAction( pSelectItem );
			}
		}
	}

	if ( nHits == 1 )
	{
		SetSelectedItem( pFirstItem );
	}
	else
	{
		CSelectItem *pSelectItem = new CSelectItem( pFirstItem, SELECT_STATE_ONE_OF_MANY );
		CActionFactory::Get()->AddAction( pSelectItem );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Squared distance from camera to item voxel position for depth sorting
//-----------------------------------------------------------------------------
float ItemDepthMetric( const CEditorItemBase *pItem )
{
	QVector3D vDiff = pItem->GetVoxelPos().ToQVector3D() - GetViewport()->GetMainCamera()->vPos;
	return vDiff.lengthSquared();
}

//-----------------------------------------------------------------------------
// Purpose: Back-to-front comparator for sorting translucent item renders
//-----------------------------------------------------------------------------
int DepthTest( CEditorItemBase * const *p1, CEditorItemBase * const *p2 )
{
	return (int)( ( ItemDepthMetric( *p2 ) - ItemDepthMetric( *p1 ) ) * 10.0f );
}

//-----------------------------------------------------------------------------
// Purpose: Fill sortedItems with active items sorted back-to-front from camera
//-----------------------------------------------------------------------------
void CEditorItemFactory::GetBackToFrontSortedItems( QVector< CEditorItemBase * > &sortedItems )
{
	sortedItems.clear();
	for ( int i = 0; i < m_EditorItems.size(); ++i )
	{
		sortedItems.push_back( m_EditorItems[i] );
	}
	sortedItems.Sort( DepthTest );
}

//-----------------------------------------------------------------------------
// Purpose: Return number of active items
//-----------------------------------------------------------------------------
int CEditorItemFactory::ItemCount( void ) const
{
	return m_EditorItems.size();
}

//-----------------------------------------------------------------------------
// Purpose: Change an item's ItemData type definition in place
//-----------------------------------------------------------------------------
void CEditorItemFactory::Transmute( CEditorItemBase *pItem, const QString &strNewType )
{
	int nIndex = (int)GetItemDataIndexFromType( strNewType );
	pItem->SetNewItemType( &m_ItemData[nIndex] );
}

//-----------------------------------------------------------------------------
// Purpose: Return active item at index, or NULL if out of range
//-----------------------------------------------------------------------------
CEditorItemBase *CEditorItemFactory::GetItemAtIndex( int index ) const
{
	if ( index < 0 || index >= m_EditorItems.size() )
	{
		return NULL;
	}

	return m_EditorItems[index];
}

//-----------------------------------------------------------------------------
// Purpose: Find active item by unique ID
//-----------------------------------------------------------------------------
CEditorItemBase *CEditorItemFactory::GetItemByID( unsigned int id )
{
	for ( int i = 0; i < m_EditorItems.size(); ++i )
	{
		if ( m_EditorItems[i]->GetID() == id )
		{
			return m_EditorItems[i];
		}
	}

	return NULL;
}

//-----------------------------------------------------------------------------
// Purpose: Return number of active connections
//-----------------------------------------------------------------------------
int CEditorItemFactory::ConnectionCount( void ) const
{
	return m_EditorConnections.size();
}

//-----------------------------------------------------------------------------
// Purpose: Finish connecting items and trigger heart success animation if valid
//-----------------------------------------------------------------------------
void CEditorItemFactory::EndConnectingItems( CEditorItemBase *pStartingItem, CEditorItemBase *pEndingItem )
{
	if ( pEndingItem != NULL && UTIL_CanConnectItems( pStartingItem, pEndingItem, false ) )
	{
		pEndingItem->SetHeartAnimation( ANIM_ICON_HEART_SUCCESS, true );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Return active connection at index, or NULL if out of range
//-----------------------------------------------------------------------------
CEditorItemConnection *CEditorItemFactory::GetConnectionAtIndex( int index ) const
{
	if ( index < 0 || index >= m_EditorConnections.size() )
	{
		return NULL;
	}

	return m_EditorConnections[index];
}

//-----------------------------------------------------------------------------
// Purpose: Allocate next unique item ID
//-----------------------------------------------------------------------------
unsigned int CEditorItemFactory::GetNextItemID( void )
{
	return m_CurrentItemID++;
}

//-----------------------------------------------------------------------------
// Purpose: Check if any active item embeds into voxel (x, y, z)
//-----------------------------------------------------------------------------
bool CEditorItemFactory::CheckIfItemEmbeds( int x, int y, int z ) const
{
	IntVector3D ivPos( x, y, z );
	for ( int i = 0; i < m_EditorItems.size(); ++i )
	{
		if ( m_EditorItems[i]->CheckEmbedsHere( ivPos ) )
		{
			return true;
		}
	}

	return false;
}

//-----------------------------------------------------------------------------
// Purpose: Check if pItem's collision voxels intersect any other item's voxels
//-----------------------------------------------------------------------------
bool CEditorItemFactory::DoesItemIntersectWithOtherItems( CEditorItemBase *pItem ) const
{
	const OccupiedVoxelVector *itemOccupiedVoxels = pItem->GetTransformedCollisionVoxels();
	for ( int i = 0; i < itemOccupiedVoxels->size(); ++i )
	{
		const OccupiedVoxel &vox = ( *itemOccupiedVoxels )[i];
		const QVector< CollisionEntry_t > *entries = g_TestChamber.GetVoxelExtraData( vox.m_ivPos ).GetCollisionEntries();
		if ( entries != NULL )
		{
			for ( int j = 0; j < entries->size(); ++j )
			{
				const CollisionEntry_t &collision = ( *entries )[j];
				if ( collision.m_pItem != pItem )
				{
					if ( vox.Intersects( *collision.m_pVox ) )
					{
						return true;
					}
				}
			}
		}
	}

	return false;
}

//-----------------------------------------------------------------------------
// Purpose: Assign loaded OpenGL model handles to an item subtype model
//-----------------------------------------------------------------------------
void CEditorItemFactory::SetRenderInfoForItemData( unsigned int uiItemDataIndex, int nSubType, int nModelIndex, ModelHandle_t hModel )
{
	m_ItemData[uiItemDataIndex].m_SubTypes[nSubType].m_Models[nModelIndex].m_modelHandle = hModel;
}

//-----------------------------------------------------------------------------
// Purpose: Return ItemData definition by index
//-----------------------------------------------------------------------------
const CEditorItemFactory::ItemData &CEditorItemFactory::GetItemDataFromIndex( int index ) const
{
	if ( index >= m_ItemData.size() )
	{
		return m_ItemData[0];
	}

	return m_ItemData[index];
}

//-----------------------------------------------------------------------------
// Purpose: Return ItemData definition by type string
//-----------------------------------------------------------------------------
const CEditorItemFactory::ItemData &CEditorItemFactory::GetItemDataFromType( const QString &strItemType ) const
{
	int itemDataCount = m_ItemData.size();
	for ( int i = 0; i < itemDataCount; ++i )
	{
		if ( m_ItemData[i].m_strType == strItemType )
		{
			return m_ItemData[i];
		}
	}

	qDebug() << "Unrecognised item type:" << strItemType;
	return m_ItemData[0];
}

//-----------------------------------------------------------------------------
// Purpose: Return count of loaded ItemData definitions
//-----------------------------------------------------------------------------
unsigned int CEditorItemFactory::GetItemDataCount( void ) const
{
	return (unsigned int)m_ItemData.size();
}

//-----------------------------------------------------------------------------
// Purpose: Return ItemData index by type string, or (unsigned int)-1 if unknown
//-----------------------------------------------------------------------------
unsigned int CEditorItemFactory::GetItemDataIndexFromType( const QString &strItemType ) const
{
	int itemDataCount = m_ItemData.size();
	for ( int i = 0; i < itemDataCount; ++i )
	{
		if ( m_ItemData[i].m_strType == strItemType )
		{
			return (unsigned int)i;
		}
	}

	qDebug() << "Unrecognised item type:" << strItemType;
	return (unsigned int)-1;
}

//-----------------------------------------------------------------------------
// Purpose: Return true if strItemType matches a loaded ItemData definition
//-----------------------------------------------------------------------------
bool CEditorItemFactory::IsValidItemType( const QString &strItemType ) const
{
	unsigned int uiDataIndex = GetItemDataIndexFromType( strItemType );
	return uiDataIndex != (unsigned int)-1;
}

//-----------------------------------------------------------------------------
// Purpose: Gather all active items matching strDataType
//-----------------------------------------------------------------------------
void CEditorItemFactory::GetItemsOfDataType( const QString &strDataType, QVector< CEditorItemBase * > &items )
{
	int nDataIndex = (int)g_ItemManager.GetItemDataIndexFromType( strDataType );
	for ( int i = 0; i < m_EditorItems.size(); ++i )
	{
		if ( m_EditorItems[i]->m_pItemData->m_nItemDataIndex == nDataIndex )
		{
			items.push_back( m_EditorItems[i] );
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Validate all items in the chamber before compilation/export
//-----------------------------------------------------------------------------
bool CEditorItemFactory::AllItemsValid( void )
{
	if ( GetViewport()->IsItemBeingCreated() )
	{
		return false;
	}

	VerifyAllItems();

	bool bAllValid = true;
	for ( int i = 0; i < m_EditorItems.size(); ++i )
	{
		CEditorItemBase *pItem = m_EditorItems[i];
		if ( !pItem->IsValid() )
		{
			const IntVector3D &ivPos = pItem->GetVoxelPos();
			qDebug() << "INVALID ITEM: " << pItem->m_pItemData->m_strTargetName << "\t(" << ivPos.x() << "," << ivPos.y() << "," << ivPos.z() << ")";
			bAllValid = false;
		}
	}

	return bAllValid;
}

//-----------------------------------------------------------------------------
// Purpose: Populate property metadata table for all item properties
//-----------------------------------------------------------------------------
void CEditorItemFactory::SetUpItemPropertyData( void )
{
	m_ItemPropertyData[ITEM_PROPERTY_CONNECTION_COUNT].m_strSaveFileName = "ITEM_PROPERTY_CONNECTION_COUNT";
	m_ItemPropertyData[ITEM_PROPERTY_CONNECTION_COUNT].m_strExportName = "connectioncount";
	m_ItemPropertyData[ITEM_PROPERTY_CONNECTION_COUNT].m_strDataFileName = "ConnectionCount";
	m_ItemPropertyData[ITEM_PROPERTY_CONNECTION_COUNT].m_strDefaultValue = "0";
	m_ItemPropertyData[ITEM_PROPERTY_CONNECTION_COUNT].m_fUpdateFlags = PROP_UPDATE_WORLD;

	m_ItemPropertyData[ITEM_PROPERTY_CONNECTION_COUNT_POLARITY].m_strSaveFileName = "ITEM_PROPERTY_CONNECTION_COUNT_POLARITY";
	m_ItemPropertyData[ITEM_PROPERTY_CONNECTION_COUNT_POLARITY].m_strExportName = "connectioncount_polarity";
	m_ItemPropertyData[ITEM_PROPERTY_CONNECTION_COUNT_POLARITY].m_strDataFileName = "ConnectionCountPolarity";
	m_ItemPropertyData[ITEM_PROPERTY_CONNECTION_COUNT_POLARITY].m_strDefaultValue = "0";

	m_ItemPropertyData[ITEM_PROPERTY_START_ENABLED].m_strSaveFileName = "ITEM_PROPERTY_START_ENABLED";
	m_ItemPropertyData[ITEM_PROPERTY_START_ENABLED].m_strExportName = "start_enabled";
	m_ItemPropertyData[ITEM_PROPERTY_START_ENABLED].m_strDataFileName = "StartEnabled";
	m_ItemPropertyData[ITEM_PROPERTY_START_ENABLED].m_strDefaultValue = "0";
	m_ItemPropertyData[ITEM_PROPERTY_START_ENABLED].m_fUpdateFlags = PROP_UPDATE_WORLD;

	m_ItemPropertyData[ITEM_PROPERTY_START_DEPLOYED].m_strSaveFileName = "ITEM_PROPERTY_START_DEPLOYED";
	m_ItemPropertyData[ITEM_PROPERTY_START_DEPLOYED].m_strExportName = "start_deployed";
	m_ItemPropertyData[ITEM_PROPERTY_START_DEPLOYED].m_strDataFileName = "StartDeployed";
	m_ItemPropertyData[ITEM_PROPERTY_START_DEPLOYED].m_strDefaultValue = "1";
	m_ItemPropertyData[ITEM_PROPERTY_START_DEPLOYED].m_fUpdateFlags = PROP_UPDATE_WORLD;

	m_ItemPropertyData[ITEM_PROPERTY_START_OPEN].m_strSaveFileName = "ITEM_PROPERTY_START_OPEN";
	m_ItemPropertyData[ITEM_PROPERTY_START_OPEN].m_strExportName = "start_open";
	m_ItemPropertyData[ITEM_PROPERTY_START_OPEN].m_strDataFileName = "StartOpen";
	m_ItemPropertyData[ITEM_PROPERTY_START_OPEN].m_strDefaultValue = "1";
	m_ItemPropertyData[ITEM_PROPERTY_START_OPEN].m_fUpdateFlags = PROP_UPDATE_WORLD;

	m_ItemPropertyData[ITEM_PROPERTY_START_REVERSED].m_strSaveFileName = "ITEM_PROPERTY_START_REVERSED";
	m_ItemPropertyData[ITEM_PROPERTY_START_REVERSED].m_strExportName = "start_reversed";
	m_ItemPropertyData[ITEM_PROPERTY_START_REVERSED].m_strDataFileName = "StartReversed";
	m_ItemPropertyData[ITEM_PROPERTY_START_REVERSED].m_strDefaultValue = "0";

	m_ItemPropertyData[ITEM_PROPERTY_CUBE_TYPE].m_strSaveFileName = "ITEM_PROPERTY_CUBE_TYPE";
	m_ItemPropertyData[ITEM_PROPERTY_CUBE_TYPE].m_strExportName = "cube_type";
	m_ItemPropertyData[ITEM_PROPERTY_CUBE_TYPE].m_strDataFileName = "CubeType";
	m_ItemPropertyData[ITEM_PROPERTY_CUBE_TYPE].m_strDefaultValue = "0";

	m_ItemPropertyData[ITEM_PROPERTY_DROPPER_FALL_STRAIGHT_DOWN].m_strSaveFileName = "ITEM_PROPERTY_DROPPER_FALL_STRAIGHT_DOWN";
	m_ItemPropertyData[ITEM_PROPERTY_DROPPER_FALL_STRAIGHT_DOWN].m_strExportName = "item_fall_straight_down";
	m_ItemPropertyData[ITEM_PROPERTY_DROPPER_FALL_STRAIGHT_DOWN].m_strDataFileName = "ItemFallStraightDown";
	m_ItemPropertyData[ITEM_PROPERTY_DROPPER_FALL_STRAIGHT_DOWN].m_strDefaultValue = "1";

	m_ItemPropertyData[ITEM_PROPERTY_AUTO_RESPAWN_CUBE].m_strSaveFileName = "ITEM_PROPERTY_AUTO_RESPAWN_CUBE";
	m_ItemPropertyData[ITEM_PROPERTY_AUTO_RESPAWN_CUBE].m_strExportName = "disable_autorespawn";
	m_ItemPropertyData[ITEM_PROPERTY_AUTO_RESPAWN_CUBE].m_strDataFileName = "AutoRespawn";
	m_ItemPropertyData[ITEM_PROPERTY_AUTO_RESPAWN_CUBE].m_strDefaultValue = "0";

	m_ItemPropertyData[ITEM_PROPERTY_AUTO_DROP_CUBE].m_strSaveFileName = "ITEM_PROPERTY_AUTO_DROP_CUBE";
	m_ItemPropertyData[ITEM_PROPERTY_AUTO_DROP_CUBE].m_strExportName = "disable_autodrop";
	m_ItemPropertyData[ITEM_PROPERTY_AUTO_DROP_CUBE].m_strDataFileName = "AutoDrop";
	m_ItemPropertyData[ITEM_PROPERTY_AUTO_DROP_CUBE].m_strDefaultValue = "0";

	m_ItemPropertyData[ITEM_PROPERTY_PAINT_TYPE].m_strSaveFileName = "ITEM_PROPERTY_PAINT_TYPE";
	m_ItemPropertyData[ITEM_PROPERTY_PAINT_TYPE].m_strExportName = "";
	m_ItemPropertyData[ITEM_PROPERTY_PAINT_TYPE].m_strDataFileName = "PaintType";
	m_ItemPropertyData[ITEM_PROPERTY_PAINT_TYPE].m_strDefaultValue = "3";

	m_ItemPropertyData[ITEM_PROPERTY_PAINT_EXPORT_TYPE].m_strSaveFileName = "ITEM_PROPERTY_PAINT_EXPORT_TYPE";
	m_ItemPropertyData[ITEM_PROPERTY_PAINT_EXPORT_TYPE].m_strExportName = "paint_type";
	m_ItemPropertyData[ITEM_PROPERTY_PAINT_EXPORT_TYPE].m_strDataFileName = "PaintExportType";
	m_ItemPropertyData[ITEM_PROPERTY_PAINT_EXPORT_TYPE].m_strDefaultValue = "4";

	m_ItemPropertyData[ITEM_PROPERTY_PAINT_FLOW_TYPE].m_strSaveFileName = "ITEM_PROPERTY_PAINT_FLOW_TYPE";
	m_ItemPropertyData[ITEM_PROPERTY_PAINT_FLOW_TYPE].m_strExportName = "";
	m_ItemPropertyData[ITEM_PROPERTY_PAINT_FLOW_TYPE].m_strDataFileName = "PaintFlowType";
	m_ItemPropertyData[ITEM_PROPERTY_PAINT_FLOW_TYPE].m_strDefaultValue = "1";

	m_ItemPropertyData[ITEM_PROPERTY_DROPPER_ENABLED].m_strSaveFileName = "ITEM_PROPERTY_DROPPER_ENABLED";
	m_ItemPropertyData[ITEM_PROPERTY_DROPPER_ENABLED].m_strExportName = "";
	m_ItemPropertyData[ITEM_PROPERTY_DROPPER_ENABLED].m_strDataFileName = "DropperEnabled";
	m_ItemPropertyData[ITEM_PROPERTY_DROPPER_ENABLED].m_strDefaultValue = "1";
	m_ItemPropertyData[ITEM_PROPERTY_DROPPER_ENABLED].m_fUpdateFlags = -1;

	m_ItemPropertyData[ITEM_PROPERTY_ALLOW_STREAK_PAINT].m_strSaveFileName = "ITEM_PROPERTY_ALLOW_STREAK_PAINT";
	m_ItemPropertyData[ITEM_PROPERTY_ALLOW_STREAK_PAINT].m_strExportName = "";
	m_ItemPropertyData[ITEM_PROPERTY_ALLOW_STREAK_PAINT].m_strDataFileName = "AllowStreak";
	m_ItemPropertyData[ITEM_PROPERTY_ALLOW_STREAK_PAINT].m_strDefaultValue = "1";

	m_ItemPropertyData[ITEM_PROPERTY_TIMER_DELAY].m_strSaveFileName = "ITEM_PROPERTY_TIMER_DELAY";
	m_ItemPropertyData[ITEM_PROPERTY_TIMER_DELAY].m_strExportName = "timer_delay";
	m_ItemPropertyData[ITEM_PROPERTY_TIMER_DELAY].m_strDataFileName = "TimerDelay";
	m_ItemPropertyData[ITEM_PROPERTY_TIMER_DELAY].m_strDefaultValue = "3";

	m_ItemPropertyData[ITEM_PROPERTY_TIMER_SOUND].m_strSaveFileName = "ITEM_PROPERTY_TIMER_SOUND";
	m_ItemPropertyData[ITEM_PROPERTY_TIMER_SOUND].m_strExportName = "timer_sound";
	m_ItemPropertyData[ITEM_PROPERTY_TIMER_SOUND].m_strDataFileName = "TimerSound";
	m_ItemPropertyData[ITEM_PROPERTY_TIMER_SOUND].m_strDefaultValue = "0";

	m_ItemPropertyData[ITEM_PROPERTY_CATAPULT_SPEED].m_strSaveFileName = "ITEM_PROPERTY_CATAPULT_SPEED";
	m_ItemPropertyData[ITEM_PROPERTY_CATAPULT_SPEED].m_strExportName = "catapult_speed";
	m_ItemPropertyData[ITEM_PROPERTY_CATAPULT_SPEED].m_strDataFileName = "CatapultSpeed";
	m_ItemPropertyData[ITEM_PROPERTY_CATAPULT_SPEED].m_strDefaultValue = "500";

	m_ItemPropertyData[ITEM_PROPERTY_TARGET_NAME].m_strSaveFileName = "ITEM_PROPERTY_TARGET_NAME";
	m_ItemPropertyData[ITEM_PROPERTY_TARGET_NAME].m_strExportName = "target_name";
	m_ItemPropertyData[ITEM_PROPERTY_TARGET_NAME].m_strDataFileName = "TargetName";
	m_ItemPropertyData[ITEM_PROPERTY_TARGET_NAME].m_strDefaultValue = "0";

	m_ItemPropertyData[ITEM_PROPERTY_PORTALABLE].m_strSaveFileName = "ITEM_PROPERTY_PORTALABLE";
	m_ItemPropertyData[ITEM_PROPERTY_PORTALABLE].m_strExportName = "";
	m_ItemPropertyData[ITEM_PROPERTY_PORTALABLE].m_strDataFileName = "Portalable";
	m_ItemPropertyData[ITEM_PROPERTY_PORTALABLE].m_strDefaultValue = "0";

	m_ItemPropertyData[ITEM_PROPERTY_BUTTON_TYPE].m_strSaveFileName = "ITEM_PROPERTY_BUTTON_TYPE";
	m_ItemPropertyData[ITEM_PROPERTY_BUTTON_TYPE].m_strExportName = "";
	m_ItemPropertyData[ITEM_PROPERTY_BUTTON_TYPE].m_strDataFileName = "ButtonType";
	m_ItemPropertyData[ITEM_PROPERTY_BUTTON_TYPE].m_strDefaultValue = "0";

	m_ItemPropertyData[ITEM_PROPERTY_ANGLED_PANEL_TYPE].m_strSaveFileName = "ITEM_PROPERTY_ANGLED_PANEL_TYPE";
	m_ItemPropertyData[ITEM_PROPERTY_ANGLED_PANEL_TYPE].m_strExportName = "";
	m_ItemPropertyData[ITEM_PROPERTY_ANGLED_PANEL_TYPE].m_strDataFileName = "AngledPanelType";
	m_ItemPropertyData[ITEM_PROPERTY_ANGLED_PANEL_TYPE].m_strDefaultValue = "2";

	m_ItemPropertyData[ITEM_PROPERTY_INDICATOR_NAME].m_strSaveFileName = "ITEM_PROPERTY_INDICATOR_NAME";
	m_ItemPropertyData[ITEM_PROPERTY_INDICATOR_NAME].m_strExportName = "indicator_name";
	m_ItemPropertyData[ITEM_PROPERTY_INDICATOR_NAME].m_strDataFileName = "IndicatorName";
	m_ItemPropertyData[ITEM_PROPERTY_INDICATOR_NAME].m_strDefaultValue = "";

	m_ItemPropertyData[ITEM_PROPERTY_ANGLED_PANEL_ANIMATION].m_strSaveFileName = "ITEM_PROPERTY_ANGLED_PANEL_ANIMATION";
	m_ItemPropertyData[ITEM_PROPERTY_ANGLED_PANEL_ANIMATION].m_strExportName = "animation";
	m_ItemPropertyData[ITEM_PROPERTY_ANGLED_PANEL_ANIMATION].m_strDataFileName = "AngledPanelAnimation";
	m_ItemPropertyData[ITEM_PROPERTY_ANGLED_PANEL_ANIMATION].m_strDefaultValue = "ramp_45_deg_open";

	m_ItemPropertyData[ITEM_PROPERTY_BARRIER_HAZARD_TYPE].m_strSaveFileName = "ITEM_PROPERTY_BARRIER_HAZARD_TYPE";
	m_ItemPropertyData[ITEM_PROPERTY_BARRIER_HAZARD_TYPE].m_strExportName = "";
	m_ItemPropertyData[ITEM_PROPERTY_BARRIER_HAZARD_TYPE].m_strDataFileName = "HazardType";
	m_ItemPropertyData[ITEM_PROPERTY_BARRIER_HAZARD_TYPE].m_strDefaultValue = "0";

	m_ItemPropertyData[ITEM_PROPERTY_PISTON_LIFT_BOTTOM_LEVEL].m_strSaveFileName = "ITEM_PROPERTY_PISTON_LIFT_BOTTOM_LEVEL";
	m_ItemPropertyData[ITEM_PROPERTY_PISTON_LIFT_BOTTOM_LEVEL].m_strExportName = "bottom_level";
	m_ItemPropertyData[ITEM_PROPERTY_PISTON_LIFT_BOTTOM_LEVEL].m_strDataFileName = "BottomLevel";
	m_ItemPropertyData[ITEM_PROPERTY_PISTON_LIFT_BOTTOM_LEVEL].m_strDefaultValue = "0";

	m_ItemPropertyData[ITEM_PROPERTY_PISTON_LIFT_TOP_LEVEL].m_strSaveFileName = "ITEM_PROPERTY_PISTON_LIFT_TOP_LEVEL";
	m_ItemPropertyData[ITEM_PROPERTY_PISTON_LIFT_TOP_LEVEL].m_strExportName = "top_level";
	m_ItemPropertyData[ITEM_PROPERTY_PISTON_LIFT_TOP_LEVEL].m_strDataFileName = "TopLevel";
	m_ItemPropertyData[ITEM_PROPERTY_PISTON_LIFT_TOP_LEVEL].m_strDefaultValue = "1";

	m_ItemPropertyData[ITEM_PROPERTY_PISTON_LIFT_START_UP].m_strSaveFileName = "ITEM_PROPERTY_PISTON_LIFT_START_UP";
	m_ItemPropertyData[ITEM_PROPERTY_PISTON_LIFT_START_UP].m_strExportName = "start_up";
	m_ItemPropertyData[ITEM_PROPERTY_PISTON_LIFT_START_UP].m_strDataFileName = "StartUp";
	m_ItemPropertyData[ITEM_PROPERTY_PISTON_LIFT_START_UP].m_strDefaultValue = "1";

	m_ItemPropertyData[ITEM_PROPERTY_PISTON_ALLOW_AUTO_TRIGGER].m_strSaveFileName = "ITEM_PROPERTY_PISTON_ALLOW_AUTO_TRIGGER";
	m_ItemPropertyData[ITEM_PROPERTY_PISTON_ALLOW_AUTO_TRIGGER].m_strExportName = "allow_auto_trigger";
	m_ItemPropertyData[ITEM_PROPERTY_PISTON_ALLOW_AUTO_TRIGGER].m_strDataFileName = "AutoTrigger";
	m_ItemPropertyData[ITEM_PROPERTY_PISTON_ALLOW_AUTO_TRIGGER].m_strDefaultValue = "1";

	m_ItemPropertyData[ITEM_PROPERTY_VERTICAL_ALIGNMENT].m_strSaveFileName = "ITEM_PROPERTY_VERTICAL_ALIGNMENT";
	m_ItemPropertyData[ITEM_PROPERTY_VERTICAL_ALIGNMENT].m_strExportName = "";
	m_ItemPropertyData[ITEM_PROPERTY_VERTICAL_ALIGNMENT].m_strDataFileName = "VerticalAlignment";
	m_ItemPropertyData[ITEM_PROPERTY_VERTICAL_ALIGNMENT].m_strDefaultValue = "0";

	m_ItemPropertyData[ITEM_PROPERTY_RAIL_OSCILLATE].m_strSaveFileName = "ITEM_PROPERTY_RAIL_OSCILLATE";
	m_ItemPropertyData[ITEM_PROPERTY_RAIL_OSCILLATE].m_strExportName = "";
	m_ItemPropertyData[ITEM_PROPERTY_RAIL_OSCILLATE].m_strDataFileName = "Oscillate";
	m_ItemPropertyData[ITEM_PROPERTY_RAIL_OSCILLATE].m_strDefaultValue = "1";

	m_ItemPropertyData[ITEM_PROPERTY_RAIL_STARTING_POSITION].m_strSaveFileName = "ITEM_PROPERTY_RAIL_STARTING_POSITION";
	m_ItemPropertyData[ITEM_PROPERTY_RAIL_STARTING_POSITION].m_strExportName = "starting_position";
	m_ItemPropertyData[ITEM_PROPERTY_RAIL_STARTING_POSITION].m_strDataFileName = "StartingPosition";
	m_ItemPropertyData[ITEM_PROPERTY_RAIL_STARTING_POSITION].m_strDefaultValue = "0";

	m_ItemPropertyData[ITEM_PROPERTY_RAIL_TRAVEL_DISTANCE].m_strSaveFileName = "ITEM_PROPERTY_RAIL_TRAVEL_DISTANCE";
	m_ItemPropertyData[ITEM_PROPERTY_RAIL_TRAVEL_DISTANCE].m_strExportName = "travel_distance";
	m_ItemPropertyData[ITEM_PROPERTY_RAIL_TRAVEL_DISTANCE].m_strDataFileName = "TravelDistance";
	m_ItemPropertyData[ITEM_PROPERTY_RAIL_TRAVEL_DISTANCE].m_strDefaultValue = "0";

	m_ItemPropertyData[ITEM_PROPERTY_RAIL_SPEED].m_strSaveFileName = "ITEM_PROPERTY_RAIL_SPEED";
	m_ItemPropertyData[ITEM_PROPERTY_RAIL_SPEED].m_strExportName = "speed";
	m_ItemPropertyData[ITEM_PROPERTY_RAIL_SPEED].m_strDataFileName = "Speed";
	m_ItemPropertyData[ITEM_PROPERTY_RAIL_SPEED].m_strDefaultValue = "100";

	m_ItemPropertyData[ITEM_PROPERTY_RAIL_TRAVEL_DIRECTION].m_strSaveFileName = "ITEM_PROPERTY_RAIL_TRAVEL_DIRECTION";
	m_ItemPropertyData[ITEM_PROPERTY_RAIL_TRAVEL_DIRECTION].m_strExportName = "travel_direction";
	m_ItemPropertyData[ITEM_PROPERTY_RAIL_TRAVEL_DIRECTION].m_strDataFileName = "TravelDirection";
	m_ItemPropertyData[ITEM_PROPERTY_RAIL_TRAVEL_DIRECTION].m_strDefaultValue = "1";

	m_ItemPropertyData[ITEM_PROPERTY_RAIL_START_ACTIVE].m_strSaveFileName = "ITEM_PROPERTY_RAIL_START_ACTIVE";
	m_ItemPropertyData[ITEM_PROPERTY_RAIL_START_ACTIVE].m_strExportName = "start_active";
	m_ItemPropertyData[ITEM_PROPERTY_RAIL_START_ACTIVE].m_strDataFileName = "StartActive";
	m_ItemPropertyData[ITEM_PROPERTY_RAIL_START_ACTIVE].m_strDefaultValue = "0";

	m_ItemPropertyData[ITEM_PROPERTY_IS_PANEL_TIMER].m_strSaveFileName = "ITEM_PROPERTY_IS_PANEL_TIMER";
	m_ItemPropertyData[ITEM_PROPERTY_IS_PANEL_TIMER].m_strExportName = "is_timer";
	m_ItemPropertyData[ITEM_PROPERTY_IS_PANEL_TIMER].m_strDataFileName = "IsTimer";
	m_ItemPropertyData[ITEM_PROPERTY_IS_PANEL_TIMER].m_strDefaultValue = "0";

	m_ItemPropertyData[ITEM_PROPERTY_BARRIER_TYPE].m_strSaveFileName = "ITEM_PROPERTY_BARRIER_TYPE";
	m_ItemPropertyData[ITEM_PROPERTY_BARRIER_TYPE].m_strExportName = "";
	m_ItemPropertyData[ITEM_PROPERTY_BARRIER_TYPE].m_strDataFileName = "BarrierType";
	m_ItemPropertyData[ITEM_PROPERTY_BARRIER_TYPE].m_strDefaultValue = "0";
	m_ItemPropertyData[ITEM_PROPERTY_BARRIER_TYPE].m_fUpdateFlags = PROP_UPDATE_WORLD | PROP_UPDATE_ITEMS;

	m_ItemPropertyData[ITEM_PROPERTY_HELPER_RADIUS].m_strSaveFileName = "ITEM_PROPERTY_HELPER_RADIUS";
	m_ItemPropertyData[ITEM_PROPERTY_HELPER_RADIUS].m_strExportName = "helper_radius";
	m_ItemPropertyData[ITEM_PROPERTY_HELPER_RADIUS].m_strDataFileName = "HelperRadius";
	m_ItemPropertyData[ITEM_PROPERTY_HELPER_RADIUS].m_strDefaultValue = "64";

	m_ItemPropertyData[ITEM_PROPERTY_USE_HELPER_ANGLES].m_strSaveFileName = "ITEM_PROPERTY_USE_HELPER_ANGLES";
	m_ItemPropertyData[ITEM_PROPERTY_USE_HELPER_ANGLES].m_strExportName = "use_helper_angles";
	m_ItemPropertyData[ITEM_PROPERTY_USE_HELPER_ANGLES].m_strDataFileName = "UseHelperAngles";
	m_ItemPropertyData[ITEM_PROPERTY_USE_HELPER_ANGLES].m_strDefaultValue = "0";

	m_ItemPropertyData[ITEM_PROPERTY_FORCE_PLACEMENT].m_strSaveFileName = "ITEM_PROPERTY_FORCE_PLACEMENT";
	m_ItemPropertyData[ITEM_PROPERTY_FORCE_PLACEMENT].m_strExportName = "force_placement";
	m_ItemPropertyData[ITEM_PROPERTY_FORCE_PLACEMENT].m_strDataFileName = "ForcePlacement";
	m_ItemPropertyData[ITEM_PROPERTY_FORCE_PLACEMENT].m_strDefaultValue = "0";

	m_ItemPropertyData[ITEM_PROPERTY_DOOR_INSTANCE_ID].m_strSaveFileName = "ITEM_PROPERTY_DOOR_INSTANCE_ID";
	m_ItemPropertyData[ITEM_PROPERTY_DOOR_INSTANCE_ID].m_strExportName = "door_instance_id";
	m_ItemPropertyData[ITEM_PROPERTY_DOOR_INSTANCE_ID].m_strDataFileName = "DoorInstanceID";
	m_ItemPropertyData[ITEM_PROPERTY_DOOR_INSTANCE_ID].m_strDefaultValue = "-1";

	m_ItemPropertyData[ITEM_PROPERTY_DOOR_IS_COOP].m_strSaveFileName = "ITEM_PROPERTY_DOOR_IS_COOP";
	m_ItemPropertyData[ITEM_PROPERTY_DOOR_IS_COOP].m_strExportName = "";
	m_ItemPropertyData[ITEM_PROPERTY_DOOR_IS_COOP].m_strDataFileName = "CoopDoor";
	m_ItemPropertyData[ITEM_PROPERTY_DOOR_IS_COOP].m_strDefaultValue = "0";

	m_ItemPropertyData[ITEM_PROPERTY_COOP_EXIT_STARTS_LOCKED].m_strSaveFileName = "ITEM_PROPERTY_COOP_EXIT_STARTS_LOCKED";
	m_ItemPropertyData[ITEM_PROPERTY_COOP_EXIT_STARTS_LOCKED].m_strExportName = "start_locked";
	m_ItemPropertyData[ITEM_PROPERTY_COOP_EXIT_STARTS_LOCKED].m_strDataFileName = "StartLocked";
	m_ItemPropertyData[ITEM_PROPERTY_COOP_EXIT_STARTS_LOCKED].m_strDefaultValue = "0";
}

//-----------------------------------------------------------------------------
// Purpose: Look up ItemPropertyType_t from its editoritems.txt data file name
//-----------------------------------------------------------------------------
ItemPropertyType_t CEditorItemFactory::GetPropertyTypeFromName( const QString &strPropertyName )
{
	for ( int i = 0; i < ITEM_PROPERTY_COUNT; ++i )
	{
		if ( strPropertyName == m_ItemPropertyData[i].m_strDataFileName )
		{
			return (ItemPropertyType_t)i;
		}
	}

	qDebug() << "Unrecognised property type:" << strPropertyName;
	return INVALID_ITEM_PROPERTY;
}

//-----------------------------------------------------------------------------
// Purpose: Populate connection type string table for save/load and editoritems.txt
//-----------------------------------------------------------------------------
void CEditorItemFactory::SetUpConnectionNames( void )
{
	m_ConnectionSaveNames[CONNECTION_STANDARD] = "CONNECTION_STANDARD";
	m_ConnectionSaveNames[CONNECTION_CATAPULT_TARGET] = "CONNECTION_CATAPULT_TARGET";
	m_ConnectionSaveNames[CONNECTION_BOX_DROPPER] = "CONNECTION_BOX_DROPPER";
	m_ConnectionSaveNames[CONNECTION_PAINT_DROPPER] = "CONNECTION_PAINT_DROPPER";
	m_ConnectionSaveNames[CONNECTION_HAZARD] = "CONNECTION_HAZARD";
	m_ConnectionSaveNames[CONNECTION_HAZARD_MODEL] = "CONNECTION_HAZARD_MODEL";
	m_ConnectionSaveNames[CONNECTION_HAZARD_BRUSH] = "CONNECTION_HAZARD_BRUSH";
	m_ConnectionSaveNames[CONNECTION_BARRIER_ANCHOR_TO_EXTENT] = "CONNECTION_BARRIER_ANCHOR_TO_EXTENT";
	m_ConnectionSaveNames[CONNECTION_TBEAM_POLARITY] = "CONNECTION_TBEAM_POLARITY";
}

//-----------------------------------------------------------------------------
// Purpose: Look up ConnectionType_t from its string name
//-----------------------------------------------------------------------------
ConnectionType_t CEditorItemFactory::GetConnectionTypeFromName( const QString &strConnectionName )
{
	for ( int i = 0; i < CONNECTION_TYPE_COUNT; ++i )
	{
		if ( strConnectionName == m_ConnectionSaveNames[i] )
		{
			return (ConnectionType_t)i;
		}
	}

	qDebug() << "Unrecognised connection type:" << strConnectionName;
	return INVALID_CONNECTION_TYPE;
}

//-----------------------------------------------------------------------------
// Purpose: Register a connection point at the given priority level on ItemData
//-----------------------------------------------------------------------------
void CEditorItemFactory::AddConnectionPoint( const QVector3D &vPos, const IntVector3D &ivDir, const QVector3D &vSignageOffset, int nPriority, int nGroupID, ItemData &itemData )
{
	if ( itemData.m_connectionPriorities.size() <= nPriority )
	{
		itemData.m_connectionPriorities.resize( nPriority + 1 );
	}

	itemData.m_connectionPriorities[nPriority].resize( itemData.m_connectionPriorities[nPriority].size() + 1 );
	ItemConnectionPoint_t &point = itemData.m_connectionPriorities[nPriority].last();
	point.m_vPos = vPos;
	point.m_ivDir = ivDir;
	point.m_vSignageOffset = vSignageOffset;
	point.m_nGroupID = nGroupID;
}

//-----------------------------------------------------------------------------
// Purpose: Return property metadata for the given ItemPropertyType_t
//-----------------------------------------------------------------------------
const CEditorItemFactory::ItemPropertyData &CEditorItemFactory::GetItemPropertyData( ItemPropertyType_t propertyType ) const
{
	return m_ItemPropertyData[propertyType];
}

//-----------------------------------------------------------------------------
// Purpose: Register lowercase ItemClass names to item creation factory methods
//-----------------------------------------------------------------------------
void CEditorItemFactory::SetUpItemCreationFunctions( void )
{
	m_ItemCreateFunctions.insert( QString( "itembase" ), &CEditorItemFactory::CreateBaseItem );
	m_ItemCreateFunctions.insert( QString( "itemangledpanel" ), &CEditorItemFactory::CreateAngledPanel );
	m_ItemCreateFunctions.insert( QString( "itemcatapult" ), &CEditorItemFactory::CreateCatapult );
	m_ItemCreateFunctions.insert( QString( "itemcatapulttarget" ), &CEditorItemFactory::CreateCatapultTarget );
	m_ItemCreateFunctions.insert( QString( "itemcube" ), &CEditorItemFactory::CreateCube );
	m_ItemCreateFunctions.insert( QString( "itemcubedropper" ), &CEditorItemFactory::CreateCubeDropper );
	m_ItemCreateFunctions.insert( QString( "itemexitdoor" ), &CEditorItemFactory::CreateExitDoor );
	m_ItemCreateFunctions.insert( QString( "itementrancedoor" ), &CEditorItemFactory::CreateEntranceDoor );
	m_ItemCreateFunctions.insert( QString( "itembarrierhazard" ), &CEditorItemFactory::CreateBarrierHazard );
	m_ItemCreateFunctions.insert( QString( "itemgoo" ), &CEditorItemFactory::CreateGoo );
	m_ItemCreateFunctions.insert( QString( "itemlaseremitter" ), &CEditorItemFactory::CreateLaserEmitter );
	m_ItemCreateFunctions.insert( QString( "itemlightbridge" ), &CEditorItemFactory::CreateLightBridge );
	m_ItemCreateFunctions.insert( QString( "itemlightstrip" ), &CEditorItemFactory::CreateLightStrip );
	m_ItemCreateFunctions.insert( QString( "itempaintsplat" ), &CEditorItemFactory::CreatePaintSplat );
	m_ItemCreateFunctions.insert( QString( "itempaintdropper" ), &CEditorItemFactory::CreatePaintDropper );
	m_ItemCreateFunctions.insert( QString( "itempedestalbutton" ), &CEditorItemFactory::CreatePedestalButton );
	m_ItemCreateFunctions.insert( QString( "itemstairs" ), &CEditorItemFactory::CreateStairs );
	m_ItemCreateFunctions.insert( QString( "itemtbeam" ), &CEditorItemFactory::CreateTBeam );
	m_ItemCreateFunctions.insert( QString( "itembarrier" ), &CEditorItemFactory::CreateBarrier );
	m_ItemCreateFunctions.insert( QString( "itembarrierextent" ), &CEditorItemFactory::CreateBarrierExtent );
	m_ItemCreateFunctions.insert( QString( "itembarrierhazardextent" ), &CEditorItemFactory::CreateBarrierHazardExtent );
	m_ItemCreateFunctions.insert( QString( "itempistonplatform" ), &CEditorItemFactory::CreatePistonPlatform );
	m_ItemCreateFunctions.insert( QString( "itempistonplatformextent" ), &CEditorItemFactory::CreatePistonPlatformExtent );
	m_ItemCreateFunctions.insert( QString( "itemrailplatform" ), &CEditorItemFactory::CreateRailPlatform );
	m_ItemCreateFunctions.insert( QString( "itemrailplatformextent" ), &CEditorItemFactory::CreateRailPlatformExtent );
	m_ItemCreateFunctions.insert( QString( "itempanelflip" ), &CEditorItemFactory::CreatePanelFlip );
	m_ItemCreateFunctions.insert( QString( "itembuttonfloor" ), &CEditorItemFactory::CreateButtonFloor );
	m_ItemCreateFunctions.insert( QString( "itemturret" ), &CEditorItemFactory::CreateTurret );
	m_ItemCreateFunctions.insert( QString( "itemcoopexitdoor" ), &CEditorItemFactory::CreateCoopExitDoor );
	m_ItemCreateFunctions.insert( QString( "itemcoopentrancedoor" ), &CEditorItemFactory::CreateCoopEntranceDoor );
}

//-----------------------------------------------------------------------------
// Concrete item factory methods
//-----------------------------------------------------------------------------
CEditorItemBase *CEditorItemFactory::CreateBaseItem( void )
{
	return new CEditorItemBase();
}

CEditorItemBase *CEditorItemFactory::CreateAngledPanel( void )
{
	return new CItemAngledPanel();
}

CEditorItemBase *CEditorItemFactory::CreateCatapult( void )
{
	return new CItemCatapult();
}

CEditorItemBase *CEditorItemFactory::CreateCatapultTarget( void )
{
	return new CItemCatapultTarget();
}

CEditorItemBase *CEditorItemFactory::CreateCube( void )
{
	return new CItemCube();
}

CEditorItemBase *CEditorItemFactory::CreateCubeDropper( void )
{
	return new CItemCubeDropper();
}

CEditorItemBase *CEditorItemFactory::CreateExitDoor( void )
{
	return new CItemExitDoor();
}

CEditorItemBase *CEditorItemFactory::CreateCoopExitDoor( void )
{
	return new CItemCoopExitDoor();
}

CEditorItemBase *CEditorItemFactory::CreateEntranceDoor( void )
{
	return new CItemEntranceDoor();
}

CEditorItemBase *CEditorItemFactory::CreateCoopEntranceDoor( void )
{
	return new CItemCoopEntranceDoor();
}

CEditorItemBase *CEditorItemFactory::CreateBarrierHazard( void )
{
	return new CItemBarrierHazard();
}

CEditorItemBase *CEditorItemFactory::CreateGoo( void )
{
	return new CItemGoo();
}

CEditorItemBase *CEditorItemFactory::CreateLaserEmitter( void )
{
	return new CItemLaserEmitter();
}

CEditorItemBase *CEditorItemFactory::CreateLightBridge( void )
{
	return new CItemLightBridge();
}

CEditorItemBase *CEditorItemFactory::CreateLightStrip( void )
{
	return new CItemLightStrip();
}

CEditorItemBase *CEditorItemFactory::CreatePaintSplat( void )
{
	return new CItemPaintSplat();
}

CEditorItemBase *CEditorItemFactory::CreatePaintDropper( void )
{
	return new CItemPaintDropper();
}

CEditorItemBase *CEditorItemFactory::CreatePedestalButton( void )
{
	return new CItemPedestalButton();
}

CEditorItemBase *CEditorItemFactory::CreateStairs( void )
{
	return new CItemStairs();
}

CEditorItemBase *CEditorItemFactory::CreateTBeam( void )
{
	return new CItemTBeam();
}

CEditorItemBase *CEditorItemFactory::CreateBarrier( void )
{
	return new CItemBarrierAnchor();
}

CEditorItemBase *CEditorItemFactory::CreateBarrierExtent( void )
{
	return new CItemBarrierExtent();
}

CEditorItemBase *CEditorItemFactory::CreateBarrierHazardExtent( void )
{
	return new CItemBarrierHazardExtent();
}

CEditorItemBase *CEditorItemFactory::CreatePistonPlatform( void )
{
	return new CItemPistonPlatform();
}

CEditorItemBase *CEditorItemFactory::CreatePistonPlatformExtent( void )
{
	return new CItemPistonPlatformExtent();
}

CEditorItemBase *CEditorItemFactory::CreateRailPlatform( void )
{
	return new CItemRailPlatform();
}

CEditorItemBase *CEditorItemFactory::CreateRailPlatformExtent( void )
{
	return new CItemRailPlatformExtent();
}

CEditorItemBase *CEditorItemFactory::CreatePanelFlip( void )
{
	return new CItemPanelFlip();
}

CEditorItemBase *CEditorItemFactory::CreateButtonFloor( void )
{
	return new CItemButtonFloor();
}

CEditorItemBase *CEditorItemFactory::CreateTurret( void )
{
	return new CItemTurret();
}

//-----------------------------------------------------------------------------
// Purpose: Invalidate connection points on all items and update all connections
//-----------------------------------------------------------------------------
void CEditorItemFactory::UpdateConnections( void )
{
	for ( int i = 0; i < m_EditorItems.size(); ++i )
	{
		m_EditorItems[i]->InvalidateConnectionPoints();
	}

	for ( int i = 0; i < m_EditorConnections.size(); ++i )
	{
		m_EditorConnections[i]->OnUpdate();
	}
}

//-----------------------------------------------------------------------------
// Purpose: Rebuild collision data, update all items, and flush queued sounds
//-----------------------------------------------------------------------------
void CEditorItemFactory::UpdateItems( void )
{
	g_TestChamber.ClearAllCollisioEntries();

	for ( int i = 0; i < m_EditorItems.size(); ++i )
	{
		m_EditorItems[i]->UpdateCollisionTransforms();
	}

	for ( int i = 0; i < m_EditorItems.size(); ++i )
	{
		m_EditorItems[i]->OnUpdate();
	}

	if ( m_bErrorSoundQueued )
	{
		EmitSound( SOUND_ERROR );
		m_bErrorSoundQueued = false;
	}

	if ( m_bErrorCorrectedSoundQueued )
	{
		EmitSound( SOUND_ERROR_CORRECTED );
		m_bErrorCorrectedSoundQueued = false;
	}
}

//-----------------------------------------------------------------------------
// Purpose: Notify all active items that chamber world geometry changed
//-----------------------------------------------------------------------------
void CEditorItemFactory::ItemsOnWorldChanged( void )
{
	for ( int i = 0; i < m_EditorItems.size(); ++i )
	{
		m_EditorItems[i]->OnWorldChanged();
	}
}

//-----------------------------------------------------------------------------
// Purpose: Return currently selected item
//-----------------------------------------------------------------------------
CEditorItemBase *CEditorItemFactory::GetSelectedItem( void )
{
	return m_pSelectedItem;
}

//-----------------------------------------------------------------------------
// Purpose: Select a single item via undoable CSelectItem actions
//-----------------------------------------------------------------------------
void CEditorItemFactory::SetSelectedItem( CEditorItemBase *pItem )
{
	if ( m_pSelectedItem != pItem )
	{
		for ( int i = 0; i < m_EditorItems.size(); ++i )
		{
			CEditorItemBase *pCurrentItem = GetItemAtIndex( i );
			if ( pCurrentItem->GetSelectState() != SELECT_STATE_UNSELECTED )
			{
				CSelectItem *pSelectItem = new CSelectItem( pCurrentItem, SELECT_STATE_UNSELECTED );
				CActionFactory::Get()->AddAction( pSelectItem );
			}
		}

		if ( pItem != NULL )
		{
			CSelectItem *pSelectItem = new CSelectItem( pItem, SELECT_STATE_SOLE_SELECTION );
			CActionFactory::Get()->AddAction( pSelectItem );
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Set a property on the currently selected item via undoable action
//-----------------------------------------------------------------------------
void CEditorItemFactory::SetSelectedItemProperty( ItemPropertyType_t propertyType, const QString &strValue )
{
	CEditorItemBase *pSelectedItem = GetSelectedItem();
	if ( pSelectedItem != NULL )
	{
		SetItemProperty( g_ItemManager.GetSelectedItem(), propertyType, strValue );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Set a property on an item via undoable CSetItemProperty action
//-----------------------------------------------------------------------------
void CEditorItemFactory::SetItemProperty( CEditorItemBase *pItem, ItemPropertyType_t propertyType, const QString &strValue )
{
	CSetItemProperty *pSetProperty = new CSetItemProperty( pItem, propertyType, strValue );
	CActionFactory::Get()->AddAction( pSetProperty );
}

//-----------------------------------------------------------------------------
// Purpose: Per-frame update of world changes, items, connections, and animations
//-----------------------------------------------------------------------------
void CEditorItemFactory::FrameUpdate( void )
{
	if ( m_bWorldChanged )
	{
		m_bWorldChanged = false;
		ItemsOnWorldChanged();
		g_TestChamber.AntLineNeedsUpdate();
	}

	if ( m_bItemsNeedUpdating )
	{
		m_bItemsNeedUpdating = false;
		UpdateItems();
	}

	if ( m_bConnectionsNeedUpdating )
	{
		m_bConnectionsNeedUpdating = false;
		UpdateConnections();
	}

	for ( int i = 0; i < m_EditorConnections.size(); ++i )
	{
		if ( m_EditorConnections[i]->ShouldFrameUpdate() )
		{
			m_EditorConnections[i]->FrameUpdate();
			break;
		}
	}

	for ( int i = 0; i < m_EditorItems.size(); ++i )
	{
		m_EditorItems[i]->UpdateAnimations();
	}
}

//-----------------------------------------------------------------------------
// Purpose: Load OpenGL models for all helper renderable definitions
//-----------------------------------------------------------------------------
void CEditorItemFactory::LoadRenderableModels( void )
{
	int nCount = m_RenderableData.size();
	for ( int i = 0; i < nCount; ++i )
	{
		m_RenderableData[i].m_model.m_modelHandle.nRenderModel = GetViewport()->LoadOpenGLModel( m_RenderableData[i].m_model.m_strModelName );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Instantiate a CBaseRenderable by type name
//-----------------------------------------------------------------------------
CBaseRenderable *CEditorItemFactory::CreateRenderable( const QString &strType )
{
	return new CBaseRenderable( GetRenderableData( strType ) );
}

//-----------------------------------------------------------------------------
// Purpose: Find RenderableData_t definition by type name
//-----------------------------------------------------------------------------
CEditorItemFactory::RenderableData_t *CEditorItemFactory::GetRenderableData( QString strType )
{
	int nCount = m_RenderableData.size();
	for ( int i = 0; i < nCount; ++i )
	{
		if ( strType == m_RenderableData[i].m_strType )
		{
			return &m_RenderableData[i];
		}
	}

	return NULL;
}

//-----------------------------------------------------------------------------
// Purpose: Return the primary model handle for an item type and subtype
//-----------------------------------------------------------------------------
ModelHandle_t CEditorItemFactory::GetModelHandleFromIndex( int nItemDataIndex, int nItemSubType )
{
	if ( m_ItemData[nItemDataIndex].m_SubTypes[nItemSubType].m_Models.size() > 0 )
	{
		return m_ItemData[nItemDataIndex].m_SubTypes[nItemSubType].m_Models[0].m_modelHandle;
	}

	return NullModelHandle;
}

//-----------------------------------------------------------------------------
// Purpose: Populate editor UI sound script names and precache sounds
//-----------------------------------------------------------------------------
void CEditorItemFactory::PrecacheSounds( void )
{
	m_strEditorSounds[SOUND_STARTUP] = "P2Editor.OnEditorStartup";
	m_strEditorSounds[SOUND_CREATE_CONNECTION] = "P2Editor.ConnectItems";
	m_strEditorSounds[SOUND_DELETE_CONNECTION] = "P2Editor.DisconnectItems";
	m_strEditorSounds[SOUND_EXTRUDE] = "P2Editor.ExtrudeGeo";
	m_strEditorSounds[SOUND_CARVE] = "P2Editor.CarveGeo";
	m_strEditorSounds[SOUND_ERROR] = "P2Editor.Error";
	m_strEditorSounds[SOUND_MENU_FOCUS] = "P2Editor.MenuFocus";
	m_strEditorSounds[SOUND_MENU_SELECT] = "P2Editor.MenuSelect";
	m_strEditorSounds[SOUND_MENU_INCREMENT] = "P2Editor.MenuIncrement";
	m_strEditorSounds[SOUND_MENU_DECREMENT] = "P2Editor.MenuDecrement";
	m_strEditorSounds[SOUND_MENU_PANEL_RAISE] = "P2Editor.RaisePanel";
	m_strEditorSounds[SOUND_MENU_PANEL_LOWER] = "P2Editor.LowerPanel";
	m_strEditorSounds[SOUND_CONFIG_4_WAY_CHANGED] = "P2Editor.Config4WayChanged";
	m_strEditorSounds[SOUND_CONFIG_5_WAY_CHANGED] = "P2Editor.Config5WayChanged";
	m_strEditorSounds[SOUND_CONFIG_8_WAY_CHANGED] = "P2Editor.Config8WayChanged";
	m_strEditorSounds[SOUND_CONFIG_36_WAY_CHANGED] = "P2Editor.Config36WayChanged";
	m_strEditorSounds[SOUND_CONFIG_PSEUDO_HANDLE_CHANGED] = "P2Editor.ConfigPseudoHandleChanged";
	m_strEditorSounds[SOUND_ERROR_CORRECTED] = "P2Editor.correction";
	m_strEditorSounds[SOUND_SELECTION_PICKED] = "P2Editor.tilepick";
	m_strEditorSounds[SOUND_SELECTION_DOUBLE_CLICKED] = "P2Editor.TileDoubleClick";
	m_strEditorSounds[SOUND_DROPPER_ENABLED] = "P2Editor.DropperEnabled";
	m_strEditorSounds[SOUND_DROPPER_DISABLED] = "P2Editor.DropperDisabled";

	g_PuzzleMaker.PrecacheSounds();
}

//-----------------------------------------------------------------------------
// Purpose: Play an editor sound by name if audio is enabled
//-----------------------------------------------------------------------------
void CEditorItemFactory::EmitSound( const QString &strSound )
{
	if ( GetMainWindow() != NULL && GetMainWindow()->CanPlaySounds() )
	{
		QSound::play( strSound );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Play an editor sound event if non-empty and audio is enabled
//-----------------------------------------------------------------------------
void CEditorItemFactory::EmitSound( EditorSoundEvent_t soundEvent )
{
	if ( !m_strEditorSounds[soundEvent].isEmpty() )
	{
		EmitSound( m_strEditorSounds[soundEvent] );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Queue the error sound for the next UpdateItems pass
//-----------------------------------------------------------------------------
void CEditorItemFactory::QueueErrorSound( void )
{
	m_bErrorSoundQueued = true;
}

//-----------------------------------------------------------------------------
// Purpose: Queue the error-corrected sound for the next UpdateItems pass
//-----------------------------------------------------------------------------
void CEditorItemFactory::QueueErrorCorrectedSound( void )
{
	m_bErrorCorrectedSoundQueued = true;
}

//-----------------------------------------------------------------------------
// Purpose: Return true if any paint splat item exists in the chamber
//-----------------------------------------------------------------------------
bool CEditorItemFactory::HasPaintItems( void ) const
{
	unsigned int uiDataIndex = GetItemDataIndexFromType( QString( "ITEM_PAINT_SPLAT" ) );
	if ( uiDataIndex == (unsigned int)-1 )
	{
		return false;
	}

	for ( int i = 0; i < m_EditorItems.size(); ++i )
	{
		if ( (unsigned int)m_EditorItems[i]->m_pItemData->m_nItemDataIndex == uiDataIndex )
		{
			return true;
		}
	}

	return false;
}

//-----------------------------------------------------------------------------
// Purpose: Shift all antline connections when the chamber world moves
//-----------------------------------------------------------------------------
void CEditorItemFactory::OnWorldMoved( const IntVector3D &ivDirection )
{
	for ( int i = 0; i < m_EditorConnections.size(); ++i )
	{
		if ( m_EditorConnections[i]->GetType() == CONNECTION_STANDARD || m_EditorConnections[i]->GetType() == CONNECTION_TBEAM_POLARITY )
		{
			CEditorItemConnectionAntLine *pAntLine = static_cast< CEditorItemConnectionAntLine * >( m_EditorConnections[i] );
			CMoveAntLine *pMoveAntLine = new CMoveAntLine( pAntLine, ivDirection );
			CActionFactory::Get()->AddAction( pMoveAntLine );
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Check whether both start and offset points are valid antline positions
//-----------------------------------------------------------------------------
bool CEditorItemFactory::ItemTransformedOffsetConnectionPoints_t::IsValidPosition( void ) const
{
	return g_TestChamber.IsValidAntLinePosition( m_start.m_ivVoxelPos, m_start.m_planeSide, m_start.m_vPos ) &&
		   g_TestChamber.IsValidAntLinePosition( m_offset.m_ivVoxelPos, m_offset.m_planeSide, m_offset.m_vPos );
}
