//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Pedestal button editor item
//
//==========================================================================//

#include "puzzlemaker_pch.h"
#include "itempedestalbutton.h"
#include "brushcreation.h"
#include "datamodel.h"
#include "editoritemconnectionantline.h"
#include "editoritemfactory.h"
#include "exportsolid.h"
#include "itemvmfexport.h"
#include "utils.h"

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
CItemPedestalButton::CItemPedestalButton( void )
{
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
CItemPedestalButton::~CItemPedestalButton( void )
{
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
void CItemPedestalButton::OnPreExport( void )
{
	const QVector< CEditorItemConnection * > &connections = GetOutputs();
	bool bPlaySound = false;
	for ( int i = 0; i < connections.size(); ++i )
	{
		CEditorItemConnectionAntLine *pAntLine = static_cast< CEditorItemConnectionAntLine * >( connections[i] );
		if ( pAntLine->GetEndPanelIndicatorType() == INDICATOR_PANEL_TIMER )
		{
			bPlaySound = true;
		}
	}

	SetPropertyValue( ITEM_PROPERTY_TIMER_SOUND, QString( bPlaySound ? "1" : "0" ), false );
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
void CItemPedestalButton::ExportPedestal( ExportLimitData_t &limit, QString *pStrExport )
{
	IntVector3D ivDimensions( 32, 96, 8 );
	IntVector3D ivVoxelCenter( m_ivVoxelPos );
	ivVoxelCenter *= 128;
	IntVector3D vecOffset( 64.0f, 64.0f, 64.0f );

	QMatrix4x4 matrix;
	VectorMatrix( m_ivForward, m_ivUp, matrix );

	IntVector3D ivForward( 0, 1, 0 );
	ivForward = matrix * ivForward;

	IntVector3D ivGameCenter( 16, 64, 8 );
	ivGameCenter -= vecOffset;
	ivGameCenter = matrix * ivGameCenter;
	ivGameCenter += vecOffset;
	ivGameCenter += ivVoxelCenter;

	CExportSolid pedestalSolid;
	GeneratePedestalSolid( ivGameCenter, m_ivUp, ivForward, ivDimensions, pedestalSolid );

	VMFEntityGenericHeader( QString( "func_detail" ), QString( "" ), limit, pStrExport );
	pedestalSolid.Export( limit, pStrExport );
	if ( pStrExport )
	{
		*pStrExport += "}\n";
	}

	m_nOverlayFace = pedestalSolid.planes[0].m_uiFaceID;
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
void CItemPedestalButton::Export( ExportLimitData_t &limit, QString *pStrExport )
{
	if ( m_pItemData->m_instances.size() == 0 )
		return;

	VMFEntityInstanceHeader( this, 0, m_pItemData->m_strTargetName, GetID(), limit, pStrExport );

	if ( pStrExport )
	{
		*pStrExport += VMFEntityOrigin( this );
		*pStrExport += VMFEntityAngles( this );

		if ( GetOutputs().size() != 0 )
		{
			*pStrExport += VMFEntityOutputs( this );
		}

		if ( GetItemPropertyCount() != 0 )
		{
			for ( int i = 0; i < ITEM_PROPERTY_COUNT; ++i )
			{
				QString strValue = GetPropertyValue( (ItemPropertyType_t)i );
				QString strPropName = g_ItemManager.GetItemPropertyData( (ItemPropertyType_t)i ).m_strExportName;
				int iExportIndex = m_pItemData->m_iPropertyIndex[i];

				if ( strValue.length() != 0 && strPropName.length() != 0 && iExportIndex != 0 )
				{
					if ( i == ITEM_PROPERTY_TIMER_DELAY && strValue == "0" )
					{
						strValue = QString( "99999999999" );
					}

					QString strPropertyNum;
					strPropertyNum.Format( "%02d", iExportIndex );
					*pStrExport += QString( "\t\"replace" ) + strPropertyNum + "\" \"$" + strPropName + " " + strValue + "\"\n";
				}
			}
		}

		*pStrExport += VMFEntityFooter();
	}

	ExportPedestal( limit, pStrExport );
}
