//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Floor button editor item
//
//==========================================================================//

#include "puzzlemaker_pch.h"
#include "itembuttonfloor.h"
#include "datamodel.h"
#include "utils.h"
#include "itemvmfexport.h"

int g_PortalableButtonInstanceIndex[BUTTON_TYPE_COUNT] = { 0, 2, 4 };
int g_NonPortalableButtonInstanceIndex[BUTTON_TYPE_COUNT] = { 1, 3, 5 };

//-----------------------------------------------------------------------------
// Purpose: Constructor
//-----------------------------------------------------------------------------
CItemButtonFloor::CItemButtonFloor( void )
{
}

//-----------------------------------------------------------------------------
// Purpose: Destructor
//-----------------------------------------------------------------------------
CItemButtonFloor::~CItemButtonFloor( void )
{
}

//-----------------------------------------------------------------------------
// Purpose: Export the floor button instance based on button type and surface portalability
//-----------------------------------------------------------------------------
void CItemButtonFloor::Export( ExportLimitData_t &limit, QString *pStrExport )
{
	if ( m_pItemData->m_instances.size() != 0 )
	{
		ButtonType_t buttonType = (ButtonType_t)GetPropertyValue( ITEM_PROPERTY_BUTTON_TYPE ).toInt();

		int iPortalable = IsButtonOnPortalableSurface() ? g_PortalableButtonInstanceIndex[buttonType] : g_NonPortalableButtonInstanceIndex[buttonType];

		VMFEntityInstanceHeader( this, iPortalable, m_pItemData->m_strTargetName, GetID(), limit, pStrExport );

		if ( pStrExport )
		{
			*pStrExport += VMFEntityOrigin( this );
			*pStrExport += VMFEntityAngles( this );

			if ( GetOutputs().size() != 0 )
			{
				*pStrExport += VMFEntityOutputs( this );
			}

			*pStrExport += VMFEntityProperties( this );
			*pStrExport += VMFEntityFooter();
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Check whether the surface underneath this floor button is portalable
//-----------------------------------------------------------------------------
bool CItemButtonFloor::IsButtonOnPortalableSurface( void )
{
	return g_TestChamber.IsPortalableSide( GetVoxelPos(), NormalSurface( m_ivUp ) );
}
