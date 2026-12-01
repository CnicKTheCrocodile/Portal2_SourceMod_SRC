//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Angled panel editor item
//
//==========================================================================//

#include "puzzlemaker_pch.h"
#include "itemangledpanel.h"
#include "datamodel.h"
#include "viewport.h"
#include "utils.h"
#include "brushcreation.h"
#include "exportsolid.h"
#include "itemvmfexport.h"

int g_PortalablePanelModelIndex[ANGLED_PANEL_TYPE_COUNT] = { 0, 1, 2, 3 };
int g_NonPortalablePanelModelIndex[ANGLED_PANEL_TYPE_COUNT] = { 4, 5, 6, 7 };
int g_GhostedPanelModelIndex[ANGLED_PANEL_TYPE_COUNT] = { 8, 9, 10, 11 };

//-----------------------------------------------------------------------------
// Purpose: Constructor
//-----------------------------------------------------------------------------
CItemAngledPanel::CItemAngledPanel( void )
{
}

//-----------------------------------------------------------------------------
// Purpose: Destructor
//-----------------------------------------------------------------------------
CItemAngledPanel::~CItemAngledPanel( void )
{
}

//-----------------------------------------------------------------------------
// Purpose: Initialize panel portalability from the underlying surface
//-----------------------------------------------------------------------------
void CItemAngledPanel::OnCreated( void )
{
	SetPortalable( IsPanelOnPortableSurface() );
}

//-----------------------------------------------------------------------------
// Purpose: Update panel portalability when the chamber surface changes
//-----------------------------------------------------------------------------
void CItemAngledPanel::OnPortalabilityChanged( void )
{
	SetPortalable( IsPanelOnPortableSurface() );
}

//-----------------------------------------------------------------------------
// Purpose: Update panel portalability when moved to a new surface
//-----------------------------------------------------------------------------
void CItemAngledPanel::OnMoved( const IntVector3D &ivOldVoxelPos, const QVector3D &vOldLocalPos, const IntVector3D &ivOldAngles, const IntVector3D &ivNewVoxelPos, const QVector3D &vNewLocalPos, const IntVector3D &ivNewAngles )
{
	SetPortalable( IsPanelOnPortableSurface() );
}

//-----------------------------------------------------------------------------
// Purpose: Store the panel's portalable property without triggering events
//-----------------------------------------------------------------------------
void CItemAngledPanel::SetPortalable( bool bPortalable )
{
	QString strValue = bPortalable ? "1" : "0";
	SetPropertyValue( ITEM_PROPERTY_PORTALABLE, strValue, false );
}

//-----------------------------------------------------------------------------
// Purpose: Check whether the surface underneath this panel is portalable
//-----------------------------------------------------------------------------
bool CItemAngledPanel::IsPanelOnPortableSurface( void )
{
	return g_TestChamber.IsPortalableSide( GetVoxelPos(), NormalSurface( m_ivUp ) );
}

//-----------------------------------------------------------------------------
// Purpose: Angled panels inherit surface portalability rather than changing it
//-----------------------------------------------------------------------------
bool CItemAngledPanel::CanSurfaceChangePortalability( void ) const
{
	return false;
}

//-----------------------------------------------------------------------------
// Purpose: Retract panel by default when its first input connection is added
//-----------------------------------------------------------------------------
void CItemAngledPanel::AddInput( CEditorItemConnection *pInput, bool bDuringLoad )
{
	CEditorItemBase::AddInput( pInput, bDuringLoad );
	if ( !bDuringLoad && GetInputCount() == 1 )
	{
		g_ItemManager.SetItemProperty( this, ITEM_PROPERTY_START_DEPLOYED, QString( "0" ) );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Deploy panel by default when its last input connection is removed
//-----------------------------------------------------------------------------
void CItemAngledPanel::RemoveInput( CEditorItemConnection *pInput )
{
	CEditorItemBase::RemoveInput( pInput );
	if ( GetInputCount() == 0 )
	{
		g_ItemManager.SetItemProperty( this, ITEM_PROPERTY_START_DEPLOYED, QString( "1" ) );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Choose model index based on angle type, deployed state, and portalability
//-----------------------------------------------------------------------------
int CItemAngledPanel::GetModelIndex( void )
{
	AngledPanelType_t panelType = (AngledPanelType_t)GetPropertyValue( ITEM_PROPERTY_ANGLED_PANEL_TYPE ).toInt();

	if ( GetPropertyValue( ITEM_PROPERTY_START_DEPLOYED ) == "0" )
	{
		return g_GhostedPanelModelIndex[panelType];
	}

	if ( GetPropertyValue( ITEM_PROPERTY_PORTALABLE ) == "1" )
	{
		return g_PortalablePanelModelIndex[panelType];
	}
	else
	{
		return g_NonPortalablePanelModelIndex[panelType];
	}
}

//-----------------------------------------------------------------------------
// Purpose: Render the opaque angled panel model
//-----------------------------------------------------------------------------
void CItemAngledPanel::RenderOpaque( void )
{
	QColor renderColor = GetRenderColor();
	GetViewport()->DrawDisplayListModel( GetModel( GetModelIndex() ), renderColor, GetPos(), m_ivAng, RENDER_NAME_MODEL, m_ID );
}

//-----------------------------------------------------------------------------
// Purpose: Render a pickable top surface quad when a barrier-anchoring item is selected
//-----------------------------------------------------------------------------
void CItemAngledPanel::RenderPickingHelpers( void )
{
	CEditorItemBase *pSelectedItem = g_ItemManager.GetSelectedItem();
	if ( pSelectedItem != NULL && pSelectedItem->m_pItemData->m_bCanAnchorOnBarriers && ValidSurface() )
	{
		QVector3D vHalfRight = GetRight().ToQVector3D() * 0.5f;
		QVector3D vHalfUp = m_ivUp.ToQVector3D() * 0.5f;

		IntVector3D ivVoxelAbovePos = m_ivVoxelPos + IntVector3D( 0, 0, 1 );
		QVector3D vSurfaceCenter( (float)m_ivVoxelPos.x() + 0.5f, (float)m_ivVoxelPos.y() + 0.5f, (float)m_ivVoxelPos.z() + 1.0f );

		QVector3D v0 = vSurfaceCenter + vHalfUp + vHalfRight;
		QVector3D v1 = vSurfaceCenter + vHalfUp - vHalfRight;
		QVector3D v2 = vSurfaceCenter - vHalfUp - vHalfRight;
		QVector3D v3 = vSurfaceCenter - vHalfUp + vHalfRight;

		glLoadName( RENDER_NAME_ITEM_SURFACE );
		glPushName( ORIENTATION_Z_POS );
		glPushName( ivVoxelAbovePos.x() );
		glPushName( ivVoxelAbovePos.y() );
		glPushName( ivVoxelAbovePos.z() );

		glBegin( GL_QUADS, 1 );
		qglVertex( v0 );
		qglVertex( v1 );
		qglVertex( v2 );
		qglVertex( v3 );
		glEnd();

		glPopName();
		glPopName();
		glPopName();
		glPopName();
	}
}

//-----------------------------------------------------------------------------
// Purpose: Check whether this angled panel forms a horizontal top surface
//-----------------------------------------------------------------------------
bool CItemAngledPanel::ValidSurface( void ) const
{
	AngledPanelType_t panelType = (AngledPanelType_t)GetPropertyValue( ITEM_PROPERTY_ANGLED_PANEL_TYPE ).toInt();
	return ( m_ivForward.z() == -1 && !g_TestChamber.IsSolid( m_ivVoxelPos + IntVector3D( 0, 0, 1 ) ) && panelType == ANGLED_PANEL_90 );
}

//-----------------------------------------------------------------------------
// Purpose: Report whether a solid panel surface sits between two voxels
//-----------------------------------------------------------------------------
bool CItemAngledPanel::ItemSurfaceBetweenVoxels( const IntVector3D &ivPos1, const IntVector3D &ivPos2, float &flOffset, int fCollisionFlags ) const
{
	return ValidSurface() && ( m_ivVoxelPos == ivPos2 ) && ( ( fCollisionFlags & COLLIDE_SOLID ) != 0 );
}

//-----------------------------------------------------------------------------
// Purpose: Recompute collision voxels, clearing physics collision when retracted
//-----------------------------------------------------------------------------
void CItemAngledPanel::RecomputeCollisionVoxels( void )
{
	CEditorItemFactory::OccupiedVoxelVector voxels;
	TransformCollisionVoxelStandard( voxels );

	bool bDeployed = ( GetPropertyValue( ITEM_PROPERTY_START_DEPLOYED ) == "1" );
	for ( int i = 0; i < voxels.size(); ++i )
	{
		int nCollision = voxels[i].GetCollisionFlags();
		if ( !bDeployed )
		{
			nCollision &= ~COLLIDE_PHYSICS;
		}

		voxels[i].Init( voxels[i].m_ivPos, voxels[i].GetCollisionTypeFlags(), nCollision, voxels[i].IsAnchorPoint(), voxels[i].IsEmbedded() );
	}

	SetTransformedCollisionVoxels( voxels );
}

//-----------------------------------------------------------------------------
// Purpose: Export the angled panel instance and its dynamic top brush
//-----------------------------------------------------------------------------
void CItemAngledPanel::Export( ExportLimitData_t &exportLimit, QString *pOutput )
{
	VMFInstanceDefault( this, exportLimit, pOutput );
	if ( m_pItemData->m_strType == "ITEM_PANEL_ANGLED" )
	{
		CreateAngledPanelBrush( exportLimit, pOutput );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Validate angled panel placement (allow top goo surfaces)
//-----------------------------------------------------------------------------
void CItemAngledPanel::Validate( void )
{
	CEditorItemBase::Validate();

	if ( g_TestChamber.GetVoxel( GetVoxelPos() ).m_gooState != GOO_FILLED )
	{
		SetInvalidFlag( INVALID_SUBMERGED_IN_GOO, false );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Update animation name whenever the panel angle type changes
//-----------------------------------------------------------------------------
void CItemAngledPanel::OnPropertyChanged( ItemPropertyType_t propertyType, const QString &strOldValue, const QString &strNewValue )
{
	if ( propertyType == ITEM_PROPERTY_ANGLED_PANEL_TYPE )
	{
		SetAnimationName();
	}
}

//-----------------------------------------------------------------------------
// Purpose: Set the export animation sequence name matching the panel angle
//-----------------------------------------------------------------------------
void CItemAngledPanel::SetAnimationName( void )
{
	AngledPanelType_t panelType = (AngledPanelType_t)GetPropertyValue( ITEM_PROPERTY_ANGLED_PANEL_TYPE ).toInt();
	QString strAnimationName;

	switch ( panelType )
	{
	case ANGLED_PANEL_90:
		strAnimationName = "ramp_90_deg_open";
		break;

	case ANGLED_PANEL_60:
		strAnimationName = "ramp_60_deg_open";
		break;

	case ANGLED_PANEL_30:
		strAnimationName = "ramp_30_deg_open";
		break;

	case ANGLED_PANEL_45:
	default:
		strAnimationName = "ramp_45_deg_open";
		break;
	}

	SetPropertyValue( ITEM_PROPERTY_ANGLED_PANEL_ANIMATION, strAnimationName, false );
}

//-----------------------------------------------------------------------------
// Purpose: Export the parented func_brush top panel and logic_auto attachment entity
//-----------------------------------------------------------------------------
void CItemAngledPanel::CreateAngledPanelBrush( ExportLimitData_t &exportLimit, QString *pOutput )
{
	static const IntVector3D ivSolidDimensions( 128, 128, 2 );

	Orientation_t solidOrientation = NormalSurface( m_ivUp );
	IntVector3D ivBrushVoxelPos = m_ivVoxelPos - m_ivUp;
	IntVector3D ivCenter = ( ivBrushVoxelPos * 128 ) + ( m_ivUp * 64 ) + IntVector3D( 64, 64, 64 );

	QString strMaterial = g_TestChamber.GetSurfaceMaterial(
		solidOrientation,
		g_TestChamber.IsPortalableSide( ivBrushVoxelPos + m_ivUp, solidOrientation ),
		GRID_DEFAULT );

	const IntVector3D &ivForward = GetForwardForEmbeddingHullPlane( m_ivUp );

	CExportSolid funcBrushSolid;
	GenerateEmbeddingHullSolid( ivCenter, m_ivUp, ivForward, ivSolidDimensions, strMaterial, ivBrushVoxelPos, funcBrushSolid );

	QString strBrushName = m_pItemData->m_strTargetName + QString::number( GetID() ) + "_panel_top";
	QString strParentName = m_pItemData->m_strTargetName + QString::number( GetID() ) + "-model_arms";

	VMFEntityGenericHeader( QString( "func_brush" ), strBrushName, exportLimit, pOutput );

	if ( pOutput )
	{
		*pOutput += QString(
			"\t\"_minlight\" \"0\"\n"
			"\t\"disableshadowdepth\" \"0\"\n"
			"\t\"drawinfastreflection\" \"0\"\n"
			"\t\"shadowdepthnocache\" \"0\"\n"
			"\t\"disablereceiveshadows\" \"0\"\n"
			"\t\"disableshadows\" \"0\"\n"
			"\t\"InputFilter\" \"0\"\n"
			"\t\"invert_exclusion\" \"0\"\n"
			"\t\"renderamt\" \"255\"\n"
			"\t\"rendercolor\" \"255 255 255\"\n"
			"\t\"renderfx\" \"0\"\n"
			"\t\"rendermode\" \"0\"\n"
			"\t\"solidbsp\" \"1\"\n"
			"\t\"Solidity\" \"0\"\n"
			"\t\"spawnflags\" \"2\"\n"
			"\t\"StartDisabled\" \"0\"\n"
			"\t\"vrad_brush_cast_shadows\" \"0\"\n"
			"\t\"parentname\" \"" ) + strParentName + "\"\n";

		*pOutput += VMFIntVector3D( QString( "origin" ), ivCenter, 1 );
	}

	funcBrushSolid.Export( exportLimit, pOutput );

	if ( pOutput )
	{
		*pOutput += "}\n";
	}

	VMFEntityGenericHeader( QString( "logic_auto" ), QString( "" ), exportLimit, pOutput );

	if ( pOutput )
	{
		const QString &strSpecial = GetSpecialHammerCharacter();
		QString strConnection = QString( "\"OnMapSpawn\" \"" ) + strBrushName + strSpecial +
			"SetParentAttachmentMaintainOffset" + strSpecial + "panel_attach" + strSpecial + "0.1" + strSpecial + "-1\"";

		*pOutput += "\t\"spawnflags\" \"1\"\n";
		*pOutput += VMFIntVector3D( QString( "origin" ), ivCenter, 1 );
		*pOutput += QString( "\tconnections\n{\n\t\t" ) + strConnection + "\n}\n}\n";
	}
}
