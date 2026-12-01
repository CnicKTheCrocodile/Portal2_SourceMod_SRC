//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: VMF item export utilities, budget tracking, and workshop tag mapping
//
//==========================================================================//

#include "puzzlemaker_pch.h"
#include "itemvmfexport.h"
#include "datamodel.h"
#include "editoritembase.h"
#include "editoritemconnection.h"
#include "brushcreation.h"
#include "utils.h"
#include "mainwindow.h"

//-----------------------------------------------------------------------------
// Global export limit tracker
//-----------------------------------------------------------------------------
ExportLimitDetailedData_t g_ExportLimitDetailedData;

//-----------------------------------------------------------------------------
// Purpose: Reset per-item, world, and antline budget counters
//-----------------------------------------------------------------------------
void ExportLimitDetailedData_t::Reset( void )
{
	m_items.clear();
	m_items.resize( (int)g_ItemManager.GetItemDataCount() );
	m_world = ExportLimitData_t();
	m_antlines = ExportLimitData_t();
}

//-----------------------------------------------------------------------------
// Purpose: Get export limit slot by item data index
//-----------------------------------------------------------------------------
ExportLimitData_t &ExportLimitDetailedData_t::GetItemExportLimit( unsigned int unItemDataIndex )
{
	return m_items[(int)unItemDataIndex];
}

//-----------------------------------------------------------------------------
// Purpose: Get export limit slot by item type string
//-----------------------------------------------------------------------------
ExportLimitData_t &ExportLimitDetailedData_t::GetItemExportLimit( const QString &strDataType )
{
	return GetItemExportLimit( g_ItemManager.GetItemDataIndexFromType( strDataType ) );
}

//-----------------------------------------------------------------------------
// Purpose: Format a 3D vector key/value pair into VMF text
//-----------------------------------------------------------------------------
template < class T >
QString VMFVector( const QString &strKey, const T &vec, int nIndents = 1 )
{
	QString strExport;
	for ( int i = 0; i < nIndents; ++i )
	{
		strExport += "\t";
	}

	strExport += "\"" + strKey + "\" \"" + QString::number( vec.x() ) + " " + QString::number( vec.y() ) + " " + QString::number( vec.z() ) + "\"\n";
	return strExport;
}

//-----------------------------------------------------------------------------
// Purpose: Emit generic VMF entity header with id, classname, and optional targetname
//-----------------------------------------------------------------------------
void VMFEntityGenericHeader( const QString &strClassName, const QString &strTargetName, ExportLimitData_t &exportLimit, QString *pOutput )
{
	if ( pOutput )
	{
		*pOutput += "entity\n{\n\t\"id\" \"" + QString::number( g_TestChamber.GetNextExportID() ) + "\"\n\t\"classname\" \"" + strClassName + "\"\n";
		if ( !( strTargetName == "" ) )
		{
			*pOutput += "\t\"targetname\" \"" + strTargetName + "\"\n";
		}
	}

	exportLimit.m_nEntityCount++;
}

//-----------------------------------------------------------------------------
// Purpose: Emit func_instance entity header and accumulate its export limits
//-----------------------------------------------------------------------------
void VMFEntityInstanceHeader( const CEditorItemBase *pItem, int nInstanceIndex, const QString &strTargetName, unsigned int nID, ExportLimitData_t &exportLimit, QString *pOutput )
{
	QString strTargetNameWithID = ( strTargetName == "" ) ? QString( "" ) : ( strTargetName + QString::number( nID ) );
	VMFEntityGenericHeader( QString( "func_instance" ), strTargetNameWithID, exportLimit, pOutput );

	if ( pOutput )
	{
		*pOutput += "\t\"file\" \"" + pItem->m_pItemData->m_instances[nInstanceIndex].m_strName + "\"\n";
	}

	exportLimit.AddLimit( pItem->m_pItemData->m_instances[nInstanceIndex].m_exportLimit );
}

//-----------------------------------------------------------------------------
// Purpose: Format an item's VMF origin keyvalue
//-----------------------------------------------------------------------------
QString VMFEntityOrigin( const CEditorItemBase *pItem )
{
	QString strExport;
	QVector3D vecPos = ( pItem->GetPos() * 128.0f ) + pItem->m_pItemData->m_ivExportOffset.ToQVector3D();
	strExport += VMFVector( QString( "origin" ), vecPos );
	return strExport;
}

//-----------------------------------------------------------------------------
// Purpose: Format an item's VMF angles keyvalue
//-----------------------------------------------------------------------------
QString VMFEntityAngles( const CEditorItemBase *pItem )
{
	QString strExport;
	QVector3D vAngles = pItem->GetAngles().ToQVector3D() + pItem->GetFacingOffset();
	strExport += VMFVector( QString( "angles" ), vAngles );
	return strExport;
}

//-----------------------------------------------------------------------------
// Purpose: Format an item's VMF connections block from its outgoing connections
//-----------------------------------------------------------------------------
QString VMFEntityOutputs( const CEditorItemBase *pSender )
{
	QString strExport;
	strExport += "\tconnections\n";
	strExport += "\t{\n";

	const QVector< CEditorItemConnection * > &outputs = pSender->GetOutputs();
	for ( int i = 0; i < outputs.size(); ++i )
	{
		CEditorItemBase *pReceiver = outputs[i]->GetReceiver();
		QString strReceiverName = pReceiver->m_pItemData->m_strTargetName + QString::number( pReceiver->GetID() );

		ConnectionType_t outputStringType = outputs[i]->GetType();
		if ( outputStringType == CONNECTION_TBEAM_POLARITY )
		{
			outputStringType = CONNECTION_STANDARD;
		}

		QString strOutputActivated = pSender->m_pItemData->m_outputStrings[outputStringType].m_strActivate;
		QString strInputActivated = pReceiver->m_pItemData->m_inputStrings[outputs[i]->GetType()].m_strActivate;
		if ( !( strOutputActivated == "" ) && !( strInputActivated == "" ) )
		{
			strExport += "\t\t" + CreateConnectionString( strOutputActivated, strReceiverName, strInputActivated ) + "\n";
		}

		QString strOutputDeactivated = pSender->m_pItemData->m_outputStrings[outputStringType].m_strDeactivate;
		QString strInputDeactivated = pReceiver->m_pItemData->m_inputStrings[outputs[i]->GetType()].m_strDeactivate;
		if ( !( strOutputDeactivated == "" ) && !( strInputDeactivated == "" ) )
		{
			strExport += "\t\t" + CreateConnectionString( strOutputDeactivated, strReceiverName, strInputDeactivated ) + "\n";
		}
	}

	strExport += "\t}\n";
	return strExport;
}

//-----------------------------------------------------------------------------
// Purpose: Format an item's func_instance replaceNN keyvalues from properties
//-----------------------------------------------------------------------------
QString VMFEntityProperties( const CEditorItemBase *pItem )
{
	QString strExport;
	if ( pItem->GetItemPropertyCount() == 0 )
	{
		return strExport;
	}

	for ( int i = 0; i < ITEM_PROPERTY_COUNT; ++i )
	{
		QString strValue = pItem->GetPropertyValue( (ItemPropertyType_t)i );
		QString strPropName = g_ItemManager.GetItemPropertyData( (ItemPropertyType_t)i ).m_strExportName;
		int iExportIndex = pItem->m_pItemData->m_iPropertyIndex[i];

		if ( strValue.Length() != 0 && strPropName.Length() != 0 && iExportIndex != 0 )
		{
			QString strPropertyNum;
			strPropertyNum.Format( "%02d", iExportIndex );
			strExport += "\t\"replace" + strPropertyNum + "\" \"$" + strPropName + " " + strValue + "\"\n";
		}
	}

	return strExport;
}

//-----------------------------------------------------------------------------
// Purpose: Return standard VMF entity editor footer block
//-----------------------------------------------------------------------------
const QString &VMFEntityFooter( void )
{
	static const QString strFooter(
		"\teditor\n"
		"\t{\n"
		"\t\t\"color\" \"255 255 255\"\n"
		"\t\t\"visgroupshown\" \"1\"\n"
		"\t\t\"visgroupautoshown\" \"1\"\n"
		"\t\t\"logicalpos\" \"[0 0]\"\n"
		"\t}\n"
		"}\n" );
	return strFooter;
}

//-----------------------------------------------------------------------------
// Purpose: Export a full func_instance entity with origin, angles, I/O, properties
//-----------------------------------------------------------------------------
void VMFInstanceDefault( const CEditorItemBase *pItem, ExportLimitData_t &exportLimit, QString *pOutput, int nInstanceIndex )
{
	if ( pItem->m_pItemData->m_instances.size() <= nInstanceIndex )
	{
		return;
	}

	VMFEntityInstanceHeader( pItem, nInstanceIndex, pItem->m_pItemData->m_strTargetName, pItem->GetID(), exportLimit, pOutput );

	if ( pOutput )
	{
		*pOutput += VMFEntityOrigin( pItem );
		*pOutput += VMFEntityAngles( pItem );

		if ( pItem->GetOutputs().size() != 0 )
		{
			*pOutput += VMFEntityOutputs( pItem );
		}

		*pOutput += VMFEntityProperties( pItem );
		*pOutput += VMFEntityFooter();
	}
}

//-----------------------------------------------------------------------------
// Purpose: Export a simple voxel-centered func_instance entity without I/O
//-----------------------------------------------------------------------------
void VMFInstance( const CEditorItemBase *pItem, ExportLimitData_t &exportLimit, QString *pOutput, int nInstanceIndex )
{
	if ( pItem->m_pItemData->m_instances.size() <= nInstanceIndex )
	{
		return;
	}

	VMFEntityInstanceHeader( pItem, nInstanceIndex, QString( "" ), pItem->GetID(), exportLimit, pOutput );

	if ( pOutput )
	{
		QVector3D vecPos = ( pItem->GetVoxelPos().ToQVector3D() * 128.0f ) + QVector3D( 64.0f, 64.0f, 64.0f );
		*pOutput += VMFVector( QString( "origin" ), vecPos );

		QVector3D vAngles = pItem->GetAngles().ToQVector3D();
		*pOutput += VMFVector( QString( "angles" ), vAngles );

		*pOutput += VMFEntityFooter();
	}
}

//-----------------------------------------------------------------------------
// Purpose: Explicit wrappers for formatting QVector3D and IntVector3D VMF keys
//-----------------------------------------------------------------------------
QString VMFQVector3D( const QString &strKey, const QVector3D &vec, int nTabs )
{
	return VMFVector< QVector3D >( strKey, vec, nTabs );
}

QString VMFIntVector3D( const QString &strKey, const IntVector3D &vec, int nTabs )
{
	return VMFVector< IntVector3D >( strKey, vec, nTabs );
}

//-----------------------------------------------------------------------------
// Purpose: Export an info_overlay entity projected onto chamber surface faces
//-----------------------------------------------------------------------------
void VMFOverlay( const OverlayData_t &overlay, const IntVector3D &ivCenter, const IntVector3D &ivNormal, const IntVector3D &ivForward, const QVector2D &vecUV, ExportLimitData_t &exportLimit, QString *pOutput )
{
	VMFEntityGenericHeader( QString( "info_overlay" ), overlay.m_strTargetName, exportLimit, pOutput );

	if ( pOutput )
	{
		*pOutput += "\t\"fademindist\" \"-1\"\n\t\"material\" \"" + overlay.m_strMaterial + "\"\n";
		*pOutput += VMFVector( QString( "origin" ), ivCenter );
		*pOutput += VMFVector( QString( "BasisOrigin" ), ivCenter );

		IntVector3D ivBasisU = IntVector3D::crossProduct( ivForward, ivNormal );
		IntVector3D ivBasisV = ivForward;

		QMatrix4x4 matrix;
		matrix.setToIdentity();
		matrix.rotate( (float)overlay.m_nRotation, ivNormal.ToQVector3D() );

		ivBasisU = matrix * ivBasisU;
		ivBasisV = matrix * ivBasisV;

		*pOutput += VMFVector( QString( "BasisNormal" ), ivNormal );
		*pOutput += VMFVector( QString( "BasisU" ), ivBasisU );
		*pOutput += VMFVector( QString( "BasisV" ), ivBasisV );

		IntVector3D ivOverlayAngles;
		VectorAngles( ivBasisU, ivNormal, ivOverlayAngles );
		*pOutput += VMFVector( QString( "angles" ), ivOverlayAngles );

		*pOutput += "\t\"StartU\" \"0\"\n\t\"EndU\" \"" + QString::number( vecUV.x() ) + "\"\n\t\"StartV\" \"" + QString::number( vecUV.y() ) + "\"\n\t\"EndV\" \"0\"\n";

		float flHalfWidth = (float)overlay.m_ivDimensions.x() * 0.5f;
		float flHalfHeight = (float)overlay.m_ivDimensions.y() * 0.5f;

		QVector3D vecMins = ivCenter.ToQVector3D() - ( ivBasisU.ToQVector3D() * flHalfWidth ) - ( ivBasisV.ToQVector3D() * flHalfHeight );
		QVector3D vecMaxs = ivCenter.ToQVector3D() + ( ivBasisU.ToQVector3D() * flHalfWidth ) + ( ivBasisV.ToQVector3D() * flHalfHeight );

		QVector3D vEditorMins = GetMins( vecMins, vecMaxs ) / 128.0f;
		QVector3D vEditorMaxs = GetMaxs( vecMins, vecMaxs ) / 128.0f;

		QVector< IntVector3D > surfaceVoxels;
		Orientation_t side = NormalSurface( ivNormal );
		UTIL_GetSolidVoxelsBehindSurfaceBounds( vEditorMins, vEditorMaxs, side, surfaceVoxels );

		QVector< unsigned int > vFaceIDs;
		for ( int i = 0; i < surfaceVoxels.size(); ++i )
		{
			g_TestChamber.GetAllFaceIDsForSurface( surfaceVoxels[i], side, vFaceIDs );
		}

		QString strFaces;
		for ( int i = 0; i < vFaceIDs.size(); ++i )
		{
			strFaces += QString::number( vFaceIDs[i] );
			if ( i < vFaceIDs.size() - 1 )
			{
				strFaces += " ";
			}
		}

		*pOutput += "\t\"sides\" \"" + strFaces + "\"\n"
					"\t\"uv0\" \"" + QString::number( -flHalfWidth ) + " " + QString::number( -flHalfHeight ) + " 0\"\n"
					"\t\"uv1\" \"" + QString::number( -flHalfWidth ) + " " + QString::number( flHalfHeight ) + " 0\"\n"
					"\t\"uv2\" \"" + QString::number( flHalfWidth ) + " " + QString::number( flHalfHeight ) + " 0\"\n"
					"\t\"uv3\" \"" + QString::number( flHalfWidth ) + " " + QString::number( -flHalfHeight ) + " 0\"\n";

		*pOutput += VMFEntityFooter();
	}

	exportLimit.m_nOverlayCount++;
}

//-----------------------------------------------------------------------------
// Steam Workshop tag mapping table
//-----------------------------------------------------------------------------
struct ItemTypeToTag_t
{
	QString				strItemType;
	QString				strTag;
	ItemPropertyType_t	propertyType;
	QString				strPropertyValue;
};

ItemTypeToTag_t g_ItemsToTags[] =
{
	{ "ITEM_BUTTON_PEDESTAL",		"Pedestal Button",				INVALID_ITEM_PROPERTY,				"" },
	{ "ITEM_BUTTON_FLOOR",			"Button",						ITEM_PROPERTY_BUTTON_TYPE,			"0" },
	{ "ITEM_BUTTON_FLOOR",			"Cube Button",					ITEM_PROPERTY_BUTTON_TYPE,			"1" },
	{ "ITEM_BUTTON_FLOOR",			"Sphere Button",				ITEM_PROPERTY_BUTTON_TYPE,			"2" },
	{ "ITEM_CUBE",					"Weighted Cube",				ITEM_PROPERTY_CUBE_TYPE,			"0" },
	{ "ITEM_CUBE",					"Companion Cube",				ITEM_PROPERTY_CUBE_TYPE,			"1" },
	{ "ITEM_CUBE",					"Reflector Cube",				ITEM_PROPERTY_CUBE_TYPE,			"2" },
	{ "ITEM_CUBE",					"Edgeless Safety Cube",			ITEM_PROPERTY_CUBE_TYPE,			"3" },
	{ "ITEM_CUBE",					"Franken Cube",					ITEM_PROPERTY_CUBE_TYPE,			"4" },
	{ "ITEM_TBEAM",					"Tractor Beam",					INVALID_ITEM_PROPERTY,				"" },
	{ "ITEM_CATAPULT",				"Faith Plate",					INVALID_ITEM_PROPERTY,				"" },
	{ "ITEM_LIGHT_BRIDGE",			"Light Bridge",					INVALID_ITEM_PROPERTY,				"" },
	{ "ITEM_BARRIER_HAZARD",		"Fizzler",						ITEM_PROPERTY_BARRIER_HAZARD_TYPE,	"0" },
	{ "ITEM_BARRIER_HAZARD",		"Laser Field",					ITEM_PROPERTY_BARRIER_HAZARD_TYPE,	"1" },
	{ "ITEM_BARRIER",				"Glass",						ITEM_PROPERTY_BARRIER_TYPE,			"0" },
	{ "ITEM_BARRIER",				"Grating",						ITEM_PROPERTY_BARRIER_TYPE,			"1" },
	{ "ITEM_PISTON_PLATFORM",		"Piston Platform",				INVALID_ITEM_PROPERTY,				"" },
	{ "ITEM_RAIL_PLATFORM",			"Rail Platform",				INVALID_ITEM_PROPERTY,				"" },
	{ "ITEM_LASER_EMITTER_CENTER",	"Laser Emitter",				INVALID_ITEM_PROPERTY,				"" },
	{ "ITEM_LASER_EMITTER_OFFSET",	"Laser Emitter",				INVALID_ITEM_PROPERTY,				"" },
	{ "ITEM_LASER_CATCHER_CENTER",	"Laser Catcher",				INVALID_ITEM_PROPERTY,				"" },
	{ "ITEM_LASER_CATCHER_OFFSET",	"Laser Catcher",				INVALID_ITEM_PROPERTY,				"" },
	{ "ITEM_LASER_RELAY_CENTER",	"Laser Relay",					INVALID_ITEM_PROPERTY,				"" },
	{ "ITEM_LASER_RELAY_OFFSET",	"Laser Relay",					INVALID_ITEM_PROPERTY,				"" },
	{ "ITEM_PANEL_CLEAR",			"Glass Panel",					INVALID_ITEM_PROPERTY,				"" },
	{ "ITEM_PANEL_ANGLED",			"Angled Panel",					INVALID_ITEM_PROPERTY,				"" },
	{ "ITEM_PANEL_FLIP",			"Flip Panel",					INVALID_ITEM_PROPERTY,				"" },
	{ "ITEM_PANEL_STAIRS",			"Stairs",						INVALID_ITEM_PROPERTY,				"" },
	{ "ITEM_TURRET",				"Turret",						INVALID_ITEM_PROPERTY,				"" },
	{ "ITEM_GOO",					"Goo",							INVALID_ITEM_PROPERTY,				"" },
	{ "ITEM_PAINT_SPLAT",			"Bounce Gel",					ITEM_PROPERTY_PAINT_TYPE,			"0" },
	{ "ITEM_PAINT_SPLAT",			"Speed Gel",					ITEM_PROPERTY_PAINT_TYPE,			"1" },
	{ "ITEM_PAINT_SPLAT",			"Conversion Gel",				ITEM_PROPERTY_PAINT_TYPE,			"2" },
	{ "ITEM_PAINT_SPLAT",			"Cleansing Gel",				ITEM_PROPERTY_PAINT_TYPE,			"3" },
	{ "ITEM_DROPPER_CUBE",			"Weighted Cube Dropper",		ITEM_PROPERTY_CUBE_TYPE,			"0" },
	{ "ITEM_DROPPER_CUBE",			"Companion Cube Dropper",		ITEM_PROPERTY_CUBE_TYPE,			"1" },
	{ "ITEM_DROPPER_CUBE",			"Reflector Cube Dropper",		ITEM_PROPERTY_CUBE_TYPE,			"2" },
	{ "ITEM_DROPPER_CUBE",			"Edgeless Safety Cube Dropper",	ITEM_PROPERTY_CUBE_TYPE,			"3" },
	{ "ITEM_DROPPER_CUBE",			"Franken Cube Dropper",			ITEM_PROPERTY_CUBE_TYPE,			"4" },
};

//-----------------------------------------------------------------------------
// Purpose: Add a tag to the vector if it is not already present
//-----------------------------------------------------------------------------
void AddTag( CUtlVector< const char * > &vecTags, const char *pszTag )
{
	QString strTag( pszTag );
	for ( int i = 0; i < vecTags.Count(); ++i )
	{
		if ( QString( vecTags[i] ) == strTag )
		{
			return;
		}
	}

	vecTags.AddToTail( pszTag );
}

//-----------------------------------------------------------------------------
// Purpose: Populate the Workshop tag list for all items in the current puzzle
//-----------------------------------------------------------------------------
void EnumerateTagsForCurrentPuzzle( CUtlVector< const char * > &tags )
{
	if ( GetMainWindow()->IsCoop() )
	{
		tags.AddToTail( "Cooperative" );
	}
	else
	{
		tags.AddToTail( "Singleplayer" );
	}

	int nCount = g_ItemManager.ItemCount();
	for ( int i = 0; i < nCount; ++i )
	{
		CEditorItemBase *pItem = g_ItemManager.GetItemAtIndex( i );
		QString strItemType = pItem->m_pItemData->m_strType;

		for ( int j = 0; j < (int)ARRAYSIZE( g_ItemsToTags ); ++j )
		{
			if ( g_ItemsToTags[j].strItemType == strItemType )
			{
				if ( strItemType == "ITEM_DROPPER_CUBE" )
				{
					if ( !( pItem->GetPropertyValue( ITEM_PROPERTY_DROPPER_ENABLED ) == "1" ) )
					{
						continue;
					}
				}
				else if ( strItemType == "ITEM_TBEAM" )
				{
					if ( pItem->GetInputCountForType( CONNECTION_TBEAM_POLARITY ) > 0 )
					{
						AddTag( tags, "Tractor Beam Polarity" );
					}
				}

				if ( g_ItemsToTags[j].propertyType == INVALID_ITEM_PROPERTY ||
					 g_ItemsToTags[j].strPropertyValue == pItem->GetPropertyValue( g_ItemsToTags[j].propertyType ) )
				{
					AddTag( tags, g_ItemsToTags[j].strTag.Get() );
				}
			}
		}
	}
}
