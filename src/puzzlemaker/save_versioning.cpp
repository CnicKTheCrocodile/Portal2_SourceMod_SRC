//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Puzzle save-file format version migration helpers
//
//==========================================================================//

#include "puzzlemaker_pch.h"
#include "save_versioning.h"
#include "datamodel.h"
#include "utils.h"

#define CURRENT_SAVE_FILE_VERSION 14

//-----------------------------------------------------------------------------
// Purpose: Migrate save file KeyValues from version 9 to version 10
//-----------------------------------------------------------------------------
void UpdateVersionFrom9to10( CKeyValues *pKeyValues )
{
	CKeyValues *pItemsBaseKey = pKeyValues->FindKey( "Items" );
	if ( pItemsBaseKey )
	{
		for ( CKeyValues *pItemKey = pItemsBaseKey->GetFirstSubKey(); pItemKey != NULL; pItemKey = pItemKey->GetNextKey() )
		{
			if ( QString( "Item" ) == pItemKey->GetName() )
			{
				QString strItemType( pItemKey->GetString( "Type" ) );

				if ( strItemType == "ITEM_BUTTON_WEIGHTED" ||
					 strItemType == "ITEM_BUTTON_CUBE" ||
					 strItemType == "ITEM_BUTTON_SPHERE" )
				{
					pItemKey->SetString( "Type", "ITEM_BUTTON_FLOOR" );
				}
				else if ( strItemType == "ITEM_CUBE_WEIGHTED" ||
						  strItemType == "ITEM_CUBE_COMPANION" ||
						  strItemType == "ITEM_CUBE_SPHERE" ||
						  strItemType == "ITEM_CUBE_REFLECTOR" )
				{
					pItemKey->SetString( "Type", "ITEM_CUBE" );
				}
				else if ( strItemType == "ITEM_PAINT_BOUNCE" ||
						  strItemType == "ITEM_PAINT_SPEED" ||
						  strItemType == "ITEM_PAINT_PORTAL" ||
						  strItemType == "ITEM_PAINT_WATER" )
				{
					pItemKey->SetString( "Type", "ITEM_PAINT_SPLAT" );
				}
			}
		}
	}

	pKeyValues->SetInt( "Version", 10 );
}

//-----------------------------------------------------------------------------
// Purpose: Migrate save file KeyValues from version 10 to version 11
//-----------------------------------------------------------------------------
void UpdateVersionFrom10to11( CKeyValues *pKeyValues )
{
	CKeyValues *pTimestampKey = pKeyValues->FindKey( "TimeStamp" );
	if ( pTimestampKey )
	{
		pTimestampKey->SetName( "Timestamp_Created" );
	}

	CKeyValues *pUGCHandleKey = pKeyValues->FindKey( "UGCHandle" );
	if ( pUGCHandleKey )
	{
		pUGCHandleKey->SetName( "FileID" );
	}

	pKeyValues->SetInt( "Version", 11 );
}

//-----------------------------------------------------------------------------
// Purpose: Migrate save file KeyValues from version 11 to version 12
//-----------------------------------------------------------------------------
void UpdateVersionFrom11to12( CKeyValues *pKeyValues )
{
	CKeyValues *pItemsBaseKey = pKeyValues->FindKey( "Items" );
	if ( pItemsBaseKey )
	{
		for ( CKeyValues *pItemKey = pItemsBaseKey->GetFirstSubKey(); pItemKey != NULL; pItemKey = pItemKey->GetNextKey() )
		{
			if ( QString( "Item" ) == pItemKey->GetName() )
			{
				QString strItemType( pItemKey->GetString( "Type" ) );
				if ( strItemType == "ITEM_GLASS" )
				{
					pItemKey->SetString( "Type", "ITEM_BARRIER" );
				}
			}
		}
	}

	pKeyValues->SetInt( "Version", 12 );
}

//-----------------------------------------------------------------------------
// Purpose: Migrate save file KeyValues from version 12 to version 13
//-----------------------------------------------------------------------------
void UpdateVersionFrom12to13( CKeyValues *pKeyValues )
{
	struct VoxelData12_t
	{
		VoxelData12_t( void )
			: m_bSolid( false )
			, m_bPortal0( false )
			, m_bPortal1( false )
			, m_bPortal2( false )
		{
		}

		bool m_bSolid;
		bool m_bPortal0;
		bool m_bPortal1;
		bool m_bPortal2;
	};

	IntVector3D ivChamberSize = pKeyValues->GetIntVector( "ChamberSize" );
	VoxelData12_t voxels[MAX_VOXEL_DIM][MAX_VOXEL_DIM][MAX_VOXEL_DIM];

	CKeyValues *pItemsBaseKey = pKeyValues->FindKey( "Voxels" );
	if ( pItemsBaseKey )
	{
		CKeyValues *pItemKey = pItemsBaseKey->GetFirstSubKey();
		while ( pItemKey )
		{
			CKeyValues *pKeyToRemove = NULL;

			if ( QString( "Voxel" ) == pItemKey->GetName() )
			{
				IntVector3D ivPos = pItemKey->GetIntVector( "Position" );
				VoxelData12_t &currentVoxel = voxels[ivPos.x()][ivPos.y()][ivPos.z()];

				currentVoxel.m_bSolid = ( pItemKey->GetInt( "Solid", 0 ) != 0 );
				currentVoxel.m_bPortal0 = ( pItemKey->GetInt( "Portal0", 0 ) != 0 );
				currentVoxel.m_bPortal1 = ( pItemKey->GetInt( "Portal1", 0 ) != 0 );
				currentVoxel.m_bPortal2 = ( pItemKey->GetInt( "Portal2", 0 ) != 0 );

				pKeyToRemove = pItemKey;
			}

			pItemKey = pItemKey->GetNextKey();

			if ( pKeyToRemove )
			{
				pItemsBaseKey->RemoveSubKey( pKeyToRemove );
			}
		}

		CKeyValues *pSolid = pItemsBaseKey->CreateKey( "Solid" );
		CKeyValues *pPortal0 = pItemsBaseKey->CreateKey( "Portal0" );
		CKeyValues *pPortal1 = pItemsBaseKey->CreateKey( "Portal1" );
		CKeyValues *pPortal2 = pItemsBaseKey->CreateKey( "Portal2" );

		for ( int z = 0; z <= ivChamberSize.z(); ++z )
		{
			QString strKeyNameZ = QString( "Z" ) + QString::number( z );

			CKeyValues *pSolidZ = pSolid->CreateKey( strKeyNameZ );
			CKeyValues *pPortal0Z = pPortal0->CreateKey( strKeyNameZ );
			CKeyValues *pPortal1Z = pPortal1->CreateKey( strKeyNameZ );
			CKeyValues *pPortal2Z = pPortal2->CreateKey( strKeyNameZ );

			for ( int y = ivChamberSize.y(); y >= 0; --y )
			{
				QString strSolid( VOXEL_PREFIX );
				QString strPortal0( VOXEL_PREFIX );
				QString strPortal1( VOXEL_PREFIX );
				QString strPortal2( VOXEL_PREFIX );

				for ( int x = 0; x <= ivChamberSize.x(); ++x )
				{
					strSolid += voxels[x][y][z].m_bSolid ? "1" : "0";
					strPortal0 += voxels[x][y][z].m_bPortal0 ? "1" : "0";
					strPortal1 += voxels[x][y][z].m_bPortal1 ? "1" : "0";
					strPortal2 += voxels[x][y][z].m_bPortal2 ? "1" : "0";
				}

				QString strKeyNameY = QString( "Y" ) + QString::number( y );
				pSolidZ->SetString( strKeyNameY, strSolid );
				pPortal0Z->SetString( strKeyNameY, strPortal0 );
				pPortal1Z->SetString( strKeyNameY, strPortal1 );
				pPortal2Z->SetString( strKeyNameY, strPortal2 );
			}
		}
	}

	pKeyValues->SetInt( "Version", 13 );
}

//-----------------------------------------------------------------------------
// Purpose: Migrate save file KeyValues from version 13 to version 14
//-----------------------------------------------------------------------------
void UpdateVersionFrom13to14( CKeyValues *pKeyValues )
{
	int nEntryIndex = -1;
	int nExitIndex = -1;
	int nCoopEntryIndex = -1;
	int nCoopExitIndex = -1;

	CKeyValues *pItemsBaseKey = pKeyValues->FindKey( "Items" );
	if ( pItemsBaseKey )
	{
		int nLastItemIndex = 0;
		for ( CKeyValues *pItemKey = pItemsBaseKey->GetFirstSubKey(); pItemKey != NULL; pItemKey = pItemKey->GetNextKey() )
		{
			if ( QString( "Item" ) == pItemKey->GetName() )
			{
				QString strItemType( pItemKey->GetString( "Type" ) );
				if ( strItemType == "ITEM_ENTRY_DOOR" )
				{
					nEntryIndex = pItemKey->GetInt( "Index", -1 );
				}
				else if ( strItemType == "ITEM_EXIT_DOOR" )
				{
					nExitIndex = pItemKey->GetInt( "Index", -1 );
				}

				if ( nLastItemIndex <= pItemKey->GetInt( "Index", 0 ) )
				{
					nLastItemIndex = pItemKey->GetInt( "Index", 0 );
				}
			}
		}

		nCoopEntryIndex = nLastItemIndex + 1;
		nCoopExitIndex = nLastItemIndex + 2;

		CKeyValues *pCoopEntryDoor = pItemsBaseKey->CreateKey( "Item" );
		pCoopEntryDoor->SetInt( "Index", nCoopEntryIndex );
		pCoopEntryDoor->SetString( "Type", "ITEM_COOP_ENTRY_DOOR" );
		pCoopEntryDoor->SetInt( "Deletable", 0 );
		pCoopEntryDoor->SetIntVector( "VoxelPos", IntVector3D( 0, 0, 0 ) );
		pCoopEntryDoor->SetIntVector( "LocalPos", IntVector3D( 0, 0, 0 ) );
		pCoopEntryDoor->SetIntVector( "Angles", IntVector3D( 0, 0, 0 ) );
		pCoopEntryDoor->SetInt( "ITEM_PROPERTY_CONNECTION_COUNT", 0 );
		pCoopEntryDoor->SetInt( "ITEM_PROPERTY_START_OPEN", 1 );
		pCoopEntryDoor->SetIntVector( "Facing", IntVector3D( 0, 0, 0 ) );
		pCoopEntryDoor->SetInt( "DoorInstanceID", 0 );
		pCoopEntryDoor->SetInt( "Enabled", 0 );

		CKeyValues *pCoopExitDoor = pItemsBaseKey->CreateKey( "Item" );
		pCoopExitDoor->SetInt( "Index", nCoopExitIndex );
		pCoopExitDoor->SetString( "Type", "ITEM_COOP_EXIT_DOOR" );
		pCoopExitDoor->SetInt( "Deletable", 0 );
		pCoopExitDoor->SetIntVector( "VoxelPos", IntVector3D( 0, 0, 0 ) );
		pCoopExitDoor->SetIntVector( "LocalPos", IntVector3D( 0, 0, 0 ) );
		pCoopExitDoor->SetIntVector( "Angles", IntVector3D( 0, 0, 0 ) );
		pCoopExitDoor->SetInt( "ITEM_PROPERTY_CONNECTION_COUNT", 0 );
		pCoopExitDoor->SetInt( "ITEM_PROPERTY_START_OPEN", 1 );
		pCoopExitDoor->SetIntVector( "Facing", IntVector3D( 0, 0, 0 ) );
		pCoopExitDoor->SetInt( "DoorInstanceID", 0 );
		pCoopExitDoor->SetInt( "Enabled", 0 );
	}

	CKeyValues *pConnectionsKey = pKeyValues->FindKey( "Connections" );
	if ( !pConnectionsKey )
	{
		pConnectionsKey = pKeyValues->CreateKey( "Connections" );
	}

	if ( pConnectionsKey )
	{
		CKeyValues *pEntryConnection = pConnectionsKey->CreateKey( "Connection" );
		pEntryConnection->SetInt( "Sender", nEntryIndex );
		pEntryConnection->SetInt( "Receiver", nCoopEntryIndex );
		pEntryConnection->SetString( "Type", "CONNECTION_BARRIER_ANCHOR_TO_EXTENT" );

		CKeyValues *pExitConnection = pConnectionsKey->CreateKey( "Connection" );
		pExitConnection->SetInt( "Sender", nExitIndex );
		pExitConnection->SetInt( "Receiver", nCoopExitIndex );
		pExitConnection->SetString( "Type", "CONNECTION_BARRIER_ANCHOR_TO_EXTENT" );
	}

	pKeyValues->SetInt( "Version", 14 );
}

//-----------------------------------------------------------------------------
// Purpose: Incrementally migrate save file KeyValues to the current version
//-----------------------------------------------------------------------------
void UpdateSaveFileVersionInternal( CKeyValues *pKeyValues, const QString &strFileName )
{
	int nVersion = pKeyValues->GetInt( "Version", 0 );
	bool bNeedsResave = ( nVersion != CURRENT_SAVE_FILE_VERSION );

	void ( *pt2UpdateVersionFunc[CURRENT_SAVE_FILE_VERSION] )( CKeyValues * );
	memset( pt2UpdateVersionFunc, 0, sizeof( pt2UpdateVersionFunc ) );

	pt2UpdateVersionFunc[9] = UpdateVersionFrom9to10;
	pt2UpdateVersionFunc[10] = UpdateVersionFrom10to11;
	pt2UpdateVersionFunc[11] = UpdateVersionFrom11to12;
	pt2UpdateVersionFunc[12] = UpdateVersionFrom12to13;
	pt2UpdateVersionFunc[13] = UpdateVersionFrom13to14;

	while ( nVersion < CURRENT_SAVE_FILE_VERSION )
	{
		pKeyValues->SaveToFile( strFileName + "_" + QString::number( nVersion ) );

		if ( nVersion < 0 || !pt2UpdateVersionFunc[nVersion] )
		{
			Assert( !"Unsupported save file version!" );
			break;
		}

		pt2UpdateVersionFunc[nVersion]( pKeyValues );
		nVersion = pKeyValues->GetInt( "Version", 0 );
	}

	if ( bNeedsResave )
	{
		pKeyValues->SaveToFile( strFileName );
	}
}
