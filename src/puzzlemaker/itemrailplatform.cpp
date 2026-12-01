//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Track (rail) platform editor item
//
//==========================================================================//

#include "puzzlemaker_pch.h"
#include "itemrailplatform.h"
#include "itemrailplatformextent.h"
#include "actionfactory.h"
#include "actions.h"
#include "datamodel.h"
#include "editoritemconnection.h"
#include "editoritemfactory.h"
#include "itemvmfexport.h"
#include "render_utils.h"
#include "utils.h"
#include "viewport.h"


//-----------------------------------------------------------------------------
// Purpose: Constructor
//-----------------------------------------------------------------------------
CItemRailPlatform::CItemRailPlatform( void )
	: m_bIsMoving( false )
{
	for ( int i = 0; i < 4; ++i )
	{
		m_pHandles[i] = NULL;
		m_nOffsets[i] = 0;
	}
}


//-----------------------------------------------------------------------------
// Purpose: Destructor
//-----------------------------------------------------------------------------
CItemRailPlatform::~CItemRailPlatform( void )
{
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemRailPlatform::CopyItemData( const CEditorItemBase *pOther )
{
	CEditorItemBase::CopyItemData( pOther );

	const CItemRailPlatform *pOtherPlatform = static_cast< const CItemRailPlatform * >( pOther );
	pOtherPlatform->UpdateExtentDistances( m_nOffsets, pOtherPlatform->GetVoxelPos() );
	UpdateExtentPosition( m_nOffsets, false );
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemRailPlatform::CreateSubItems( void )
{
	for ( int nAngle = 0; nAngle < 360; nAngle += 90 )
	{
		CEditorItemBase *pExtent = g_ItemManager.CreateItem( QString( "ITEM_RAIL_PLATFORM_EXTENT" ), m_ivVoxelPos, IntVector3D( 0, 0, 0 ) );
		pExtent->SetAngles( m_ivAng );
		pExtent->Rotate( nAngle );

		CAddObject *pAddObject = new CAddObject( true, pExtent );
		CEditorItemConnection *pConnection = g_ItemManager.CreateConnection( this, pExtent, CONNECTION_BARRIER_ANCHOR_TO_EXTENT, false, true );
		CPlaceConnection *pPlaceConnection = new CPlaceConnection( pConnection, true );

		CActionFactory::Get()->AddAction( pAddObject );
		CActionFactory::Get()->AddAction( pPlaceConnection );
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
bool CItemRailPlatform::IsFullyFormed( void ) const
{
	for ( int i = 0; i < 4; ++i )
	{
		if ( m_pHandles[i] == NULL )
		{
			return false;
		}
	}

	return true;
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemRailPlatform::OnDeleted( void )
{
	CEditorItemBase::OnDeleted();

	for ( int i = 0; i < 4; ++i )
	{
		if ( m_pHandles[i] != NULL )
		{
			CAddObject *pRemoveObject = new CAddObject( false, m_pHandles[i] );
			CActionFactory::Get()->AddAction( pRemoveObject );
		}
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemRailPlatform::AddOutput( CEditorItemConnection *pOutput )
{
	CEditorItemBase::AddOutput( pOutput );

	if ( pOutput->GetType() == CONNECTION_BARRIER_ANCHOR_TO_EXTENT )
	{
		CItemRailPlatformExtent *pReceiver = static_cast< CItemRailPlatformExtent * >( pOutput->GetReceiver() );
		for ( int i = 0; i < 4; ++i )
		{
			if ( m_pHandles[i] == NULL )
			{
				m_pHandles[i] = pReceiver;
				break;
			}
		}

		if ( HasExtents() )
		{
			UpdateExtentDistances( m_nOffsets, m_ivVoxelPos );
		}

		InvalidateTransforms();
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemRailPlatform::OnPropertyChanged( ItemPropertyType_t propertyType, const QString &strOldValue, const QString &strNewValue )
{
	if ( propertyType == ITEM_PROPERTY_RAIL_OSCILLATE &&
		 strOldValue == "1" &&
		 strNewValue == "0" )
	{
		m_nOffsets[0] = 0;
		m_nOffsets[1] = 0;
		m_nOffsets[2] = 0;
		m_nOffsets[3] = 0;
		UpdateExtentPosition( m_nOffsets, true );
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemRailPlatform::SetConfig( int nConfig )
{
	int nRotSteps = nConfig / 9;
	if ( nConfig % 9 == 0 )
	{
		UpdateExtentDistances( m_nOffsets, m_ivVoxelPos );
		CEditorItemBase::SetConfig( nConfig );

		int nNewVals[4];
		nNewVals[0] = m_nOffsets[nRotSteps % 4];
		nNewVals[1] = m_nOffsets[( nRotSteps + 1 ) % 4];
		nNewVals[2] = m_nOffsets[( nRotSteps + 2 ) % 4];
		nNewVals[3] = m_nOffsets[( nRotSteps + 3 ) % 4];

		m_nOffsets[0] = nNewVals[0];
		m_nOffsets[1] = nNewVals[1];
		m_nOffsets[2] = nNewVals[2];
		m_nOffsets[3] = nNewVals[3];

		if ( !CActionFactory::Get()->IsUndoingOrRedoing() )
		{
			UpdateExtentPosition( m_nOffsets, true );
		}
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemRailPlatform::OnMoveStart( void )
{
	CEditorItemBase::OnMoveStart();
	m_bIsMoving = true;
	UpdateExtentDistances( m_nOffsets, m_ivVoxelPos );
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemRailPlatform::OnMoved( const IntVector3D &ivStartPos, const QVector3D &vStartLocalPos, const IntVector3D &ivStartAngles, const IntVector3D &ivEndPos, const QVector3D &vEndLocalPos, const IntVector3D &ivEndAngles )
{
	int nOffsets[4];
	nOffsets[0] = m_nOffsets[0];
	nOffsets[1] = m_nOffsets[1];
	nOffsets[2] = m_nOffsets[2];
	nOffsets[3] = m_nOffsets[3];

	if ( !m_bIsMoving )
	{
		UpdateExtentDistances( nOffsets, ivStartPos );
	}

	CEditorItemBase::OnMoved( ivStartPos, vStartLocalPos, ivStartAngles, ivEndPos, vEndLocalPos, ivEndAngles );

	if ( !CActionFactory::Get()->IsUndoingOrRedoing() )
	{
		UpdateExtentPosition( nOffsets, true );
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemRailPlatform::OnMoveEnd( void )
{
	CEditorItemBase::OnMoveEnd();
	m_bIsMoving = false;
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemRailPlatform::RecomputeCollisionVoxels( void )
{
	CEditorItemFactory::OccupiedVoxelVector vOccupiedVoxels;
	CEditorItemFactory::OccupiedVoxel occupiedVox;
	CEditorItemFactory::OccupiedVoxel embedVox;
	CEditorItemFactory::OccupiedVoxel antlineVox;

	occupiedVox.Init( m_ivVoxelPos, COLLIDE_EVERYTHING & ~COLLIDE_ANTLINES, COLLIDE_EVERYTHING & ~COLLIDE_ANTLINES, true, false );
	embedVox.Init( m_ivVoxelPos - m_ivUp, COLLIDE_EVERYTHING, COLLIDE_EVERYTHING, false, true );
	antlineVox.Init( m_ivVoxelPos, COLLIDE_NOTHING, COLLIDE_ANTLINES, false, false );
	antlineVox.MarkEntireSurface( m_ivUp );

	vOccupiedVoxels.push_back( occupiedVox );
	vOccupiedVoxels.push_back( embedVox );
	vOccupiedVoxels.push_back( antlineVox );

	if ( HasExtents() )
	{
		for ( int i = 0; i < 4; ++i )
		{
			const IntVector3D &ivForward = m_pHandles[i]->GetForward();
			IntVector3D ivTraversePos( m_pHandles[i]->GetVoxelPos() );
			IntVector3D ivOffset = ivTraversePos - m_ivVoxelPos;

			if ( IntVector3D::dotProduct( m_pHandles[i]->GetUp(), ivOffset ) == 0 &&
				 IntVector3D::dotProduct( m_pHandles[i]->GetRight(), ivOffset ) == 0 &&
				 IntVector3D::dotProduct( m_pHandles[i]->GetForward(), ivOffset ) >= 0 )
			{
				while ( ivTraversePos != m_ivVoxelPos )
				{
					occupiedVox.Init( ivTraversePos, COLLIDE_EVERYTHING & ~COLLIDE_ANTLINES, COLLIDE_EVERYTHING & ~COLLIDE_ANTLINES, false, false );
					embedVox.Init( ivTraversePos - m_ivUp, COLLIDE_EVERYTHING, COLLIDE_EVERYTHING, false, true );
					antlineVox.Init( ivTraversePos, COLLIDE_NOTHING, COLLIDE_ANTLINES, false, false );
					antlineVox.MarkEntireSurface( m_ivUp );

					vOccupiedVoxels.push_back( occupiedVox );
					vOccupiedVoxels.push_back( embedVox );
					vOccupiedVoxels.push_back( antlineVox );

					ivTraversePos -= ivForward;
				}
			}
		}
	}

	SetTransformedCollisionVoxels( vOccupiedVoxels );
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemRailPlatform::AddTransformedConnectionPoints( QVector< CEditorItemFactory::ItemTransformedOffsetConnectionPoints_t > &transformedPoints, const IntVector3D &ivVoxelPos, const QVector3D &vTravelDir, const QVector3D &vUp, const IntVector3D &ivOutwardDir )
{
	QVector3D vCenterOnPlane = GetCenterOnPlane( ivVoxelPos, m_ivUp );
	QVector3D vOutwardDir = ivOutwardDir.ToQVector3D();
	QVector3D vStart = vCenterOnPlane + vOutwardDir * 0.5625f - vTravelDir * 0.4375f;
	Orientation_t planeSide = NormalSurface( m_ivUp );

	int nStartSize = transformedPoints.size();
	transformedPoints.InsertMultipleBefore( nStartSize, 4 );
	for ( int i = 0; i < 4; ++i )
	{
		CEditorItemFactory::ItemTransformedOffsetConnectionPoints_t &topPoint = transformedPoints[nStartSize + i];
		QVector3D vOffset = vTravelDir * ( (float)i * 0.25f );

		topPoint.m_start.m_ivDir = -ivOutwardDir;
		topPoint.m_start.m_ivVoxelPos = ivVoxelPos + ivOutwardDir;
		topPoint.m_start.m_vPos = vStart + vOffset;
		topPoint.m_start.m_vSignageOffset = topPoint.m_start.m_vPos + ( vTravelDir + vOutwardDir ) * 0.125f;
		topPoint.m_start.m_planeSide = planeSide;
	}

	for ( int i = nStartSize; i < transformedPoints.size(); ++i )
	{
		CEditorItemFactory::ItemTransformedOffsetConnectionPoints_t &point = transformedPoints[i];
		point.m_nGroupID = 0;
		point.m_pConnectedItem = NULL;

		IntVector3D ivOldDir( point.m_start.m_ivDir );
		if ( g_TestChamber.IsSolid( point.m_start.m_ivVoxelPos ) )
		{
			point.m_start.m_vPos += ( point.m_start.m_ivDir.ToQVector3D() + vUp ) * 0.0625f;
			point.m_start.m_vSignageOffset = point.m_start.m_vPos + ( vTravelDir + vUp ) * 0.125f;
			point.m_start.m_ivDir = -m_ivUp;
			point.m_start.m_ivVoxelPos = ivVoxelPos;
			point.m_start.m_planeSide = NormalSurface( ivOldDir );
		}
		else if ( !g_TestChamber.IsSolid( point.m_start.m_ivVoxelPos - m_ivUp ) )
		{
			point.m_start.m_vPos += ( point.m_start.m_ivDir.ToQVector3D() - vUp ) * 0.0625f;
			point.m_start.m_vSignageOffset = point.m_start.m_vPos + ( vTravelDir - vUp ) * 0.125f;
			point.m_start.m_ivDir = m_ivUp;
			point.m_start.m_ivVoxelPos -= m_ivUp;
			point.m_start.m_planeSide = NormalSurface( -ivOldDir );
		}

		point.m_offset.m_ivDir = point.m_start.m_ivDir;
		point.m_offset.m_ivVoxelPos = point.m_start.m_ivVoxelPos;
		point.m_offset.m_planeSide = point.m_start.m_planeSide;
		point.m_offset.m_vPos = point.m_start.m_vPos - point.m_start.m_ivDir.ToQVector3D() * 0.375f;
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemRailPlatform::RecomputeConnectionPoints( void )
{
	QVector< CEditorItemFactory::ItemTransformedOffsetConnectionPoints_t > transformedPoints;

	if ( HasExtents() )
	{
		for ( int i = 0; i < 4; ++i )
		{
			const IntVector3D &ivForward = m_pHandles[i]->GetForward();
			IntVector3D ivTraversePos( m_pHandles[i]->GetVoxelPos() );
			IntVector3D ivOffset = ivTraversePos - m_ivVoxelPos;

			if ( IntVector3D::dotProduct( m_pHandles[i]->GetUp(), ivOffset ) == 0 &&
				 IntVector3D::dotProduct( m_pHandles[i]->GetRight(), ivOffset ) == 0 &&
				 IntVector3D::dotProduct( m_pHandles[i]->GetForward(), ivOffset ) >= 0 )
			{
				QVector3D vUp = m_ivUp.ToQVector3D();
				IntVector3D ivTravelDir = IntVector3D::crossProduct( ivForward, m_ivUp );
				QVector3D vForward = ivForward.ToQVector3D();
				QVector3D vTravelDir = ivTravelDir.ToQVector3D();

				AddTransformedConnectionPoints( transformedPoints, ivTraversePos, vTravelDir, vUp, ivForward );

				while ( ivTraversePos != m_ivVoxelPos )
				{
					AddTransformedConnectionPoints( transformedPoints, ivTraversePos, vForward, vUp, ivTravelDir );
					AddTransformedConnectionPoints( transformedPoints, ivTraversePos, vForward, vUp, -ivTravelDir );
					ivTraversePos -= ivForward;
				}
			}
		}
	}

	SetTransformedConnectionPoints( transformedPoints, 0 );
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
bool CItemRailPlatform::AnyPartOfPlatformSelected( void ) const
{
	if ( !HasExtents() )
	{
		return ( m_selectState == SELECT_STATE_SOLE_SELECTION );
	}

	return ( m_pHandles[0]->GetSelectState() == SELECT_STATE_SOLE_SELECTION ||
			 m_pHandles[1]->GetSelectState() == SELECT_STATE_SOLE_SELECTION ||
			 m_pHandles[2]->GetSelectState() == SELECT_STATE_SOLE_SELECTION ||
			 m_pHandles[3]->GetSelectState() == SELECT_STATE_SOLE_SELECTION ||
			 m_selectState == SELECT_STATE_SOLE_SELECTION );
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
IntVector3D CItemRailPlatform::GetExtendedAxis( void ) const
{
	if ( !HasExtents() )
	{
		return IntVector3D( 0, 0, 0 );
	}

	for ( int i = 0; i < 4; ++i )
	{
		if ( m_pHandles[i]->GetVoxelPos() != m_ivVoxelPos )
		{
			IntVector3D ivAxis = m_pHandles[i]->GetVoxelPos() - m_ivVoxelPos;
			if ( ivAxis.x() != 0 )
			{
				ivAxis.setX( ivAxis.x() / qAbs( ivAxis.x() ) );
			}
			if ( ivAxis.y() != 0 )
			{
				ivAxis.setY( ivAxis.y() / qAbs( ivAxis.y() ) );
			}
			if ( ivAxis.z() != 0 )
			{
				ivAxis.setZ( ivAxis.z() / qAbs( ivAxis.z() ) );
			}
			return ivAxis;
		}
	}

	return IntVector3D( 0, 0, 0 );
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemRailPlatform::Validate( void )
{
	CEditorItemBase::Validate();

	if ( GetInputCountForType( CONNECTION_STANDARD ) == 0 )
	{
		if ( GetPropertyValue( ITEM_PROPERTY_RAIL_OSCILLATE ) == "0" ||
			 GetPropertyValue( ITEM_PROPERTY_RAIL_START_ACTIVE ) == "0" )
		{
			SetInvalidFlag( INVALID_NO_CONNECTIONS, true );
		}
	}

	const CEditorItemFactory::OccupiedVoxelVector *pVoxels = GetTransformedCollisionVoxels();
	bool bInGoo = true;
	for ( int i = 0; i < pVoxels->size() && bInGoo; ++i )
	{
		if ( !pVoxels->at( i ).IsEmbedded() )
		{
			if ( !g_TestChamber.IsGoo( pVoxels->at( i ).m_ivPos + IntVector3D( 0, 0, 1 ) ) )
			{
				bInGoo = false;
			}
		}
	}

	SetInvalidFlag( INVALID_SUBMERGED_IN_GOO, bInGoo );
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
bool CItemRailPlatform::HasExtents( void ) const
{
	bool bAnyDeleted = false;
	for ( int i = 0; i < 4; ++i )
	{
		if ( m_pHandles[i] == NULL )
		{
			return false;
		}
		bAnyDeleted = bAnyDeleted || m_pHandles[i]->IsMarkedAsDeleted();
	}

	return !bAnyDeleted;
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemRailPlatform::UpdateExtentDistances( int *nOffsets, const IntVector3D &ivVoxelPos ) const
{
	if ( HasExtents() )
	{
		for ( int i = 0; i < 4; ++i )
		{
			nOffsets[i] = IntVector3D::dotProduct( m_pHandles[i]->GetVoxelPos() - ivVoxelPos, m_pHandles[i]->GetForward() );
		}
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemRailPlatform::UpdateExtentPosition( int *nOffsets, bool bCreateActions )
{
	if ( HasExtents() )
	{
		for ( int i = 0; i < 4; ++i )
		{
			CMoveObject *pNewMove = NULL;
			if ( bCreateActions )
			{
				pNewMove = new CMoveObject( m_pHandles[i], false );
			}

			m_pHandles[i]->SetAngles( m_ivAng );
			m_pHandles[i]->Rotate( i * 90 );
			m_pHandles[i]->SetValidPos( m_ivVoxelPos + m_pHandles[i]->GetForward() * nOffsets[i], m_ivUp );

			if ( bCreateActions )
			{
				pNewMove->SetEndData();
				CActionFactory::Get()->AddAction( pNewMove );
			}
		}
	}

	InvalidateTransforms();
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemRailPlatform::GetMinsMaxs( IntVector3D &ivMins, IntVector3D &ivMaxs ) const
{
	for ( int i = 0; i < 4; ++i )
	{
		if ( m_nOffsets[i] != 0 )
		{
			const IntVector3D &ivPosA = m_pHandles[i]->GetVoxelPos();
			const IntVector3D &ivPosB = m_pHandles[( i + 2 ) % 4]->GetVoxelPos();
			ivMins = GetMins( ivPosA, ivPosB );
			ivMaxs = GetMaxs( ivPosA, ivPosB );
			return;
		}
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
bool CItemRailPlatform::ShouldHighlight( void ) const
{
	if ( !HasExtents() )
	{
		return false;
	}

	return AnyPartOfPlatformSelected();
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemRailPlatform::RenderOpaque( void )
{
	CEditorItemBase::RenderOpaque();

	CQP2EditorViewport *pViewport = GetViewport();
	if ( !pViewport->IsGeometryEnabled( GEOMETRY_HIGHLIGHT ) && HasExtents() )
	{
		IntVector3D ivRailAngles;
		IntVector3D ivExtendedAxis = GetExtendedAxis();
		IntVector3D ivAxis = ivExtendedAxis.isNull() ? m_ivForward : IntVector3D::crossProduct( ivExtendedAxis, m_ivUp );
		if ( IntVector3D::dotProduct( ivAxis, IntVector3D( -1, -1, -1 ) ) > 0 )
		{
			ivAxis = -ivAxis;
		}

		VectorAngles( ivAxis, m_ivUp, ivRailAngles );

		QVector3D vecPos = GetPos();
		QColor renderColor = GetRenderColor();

		ModelHandle_t modelHandle = g_TestChamber.IsGoo( m_ivVoxelPos ) ? GetModel( 2 ) : GetModel( 1 );
		pViewport->DrawDisplayListModel( modelHandle, renderColor, vecPos, ivRailAngles, RENDER_NAME_NO_MOVE_MODEL, m_ID );

		for ( int i = 0; i < 4; ++i )
		{
			const IntVector3D &ivForward = m_pHandles[i]->GetForward();
			IntVector3D ivRenderPos( m_pHandles[i]->GetVoxelPos() );
			while ( ivRenderPos != m_ivVoxelPos )
			{
				modelHandle = g_TestChamber.IsGoo( ivRenderPos ) ? GetModel( 2 ) : GetModel( 1 );
				pViewport->DrawDisplayListModel( modelHandle, renderColor, ivRenderPos.ToQVector3D(), ivRailAngles, RENDER_NAME_NO_MOVE_MODEL, m_ID );
				ivRenderPos -= ivForward;
			}
		}
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemRailPlatform::RenderPickingHelpers( void )
{
	CEditorItemBase *pSelectedItem = g_ItemManager.GetSelectedItem();
	if ( pSelectedItem != NULL && pSelectedItem->m_pItemData->m_bCanAnchorOnBarriers && m_ivForward.z() == -1 )
	{
		IntVector3D ivPlatPos( m_ivVoxelPos );
		IntVector3D ivVoxelAbovePos = ivPlatPos + IntVector3D( 0, 0, 1 );

		QVector3D vHalfRight = GetRight().ToQVector3D() * 0.5f;
		QVector3D vHalfUp = m_ivUp.ToQVector3D() * 0.5f;
		QVector3D vSurfaceCenter = QVector3D( (float)ivPlatPos.x() + 0.5f, (float)ivPlatPos.y() + 0.5f, (float)ivPlatPos.z() + 1.0f ) + m_ivUp.ToQVector3D() * 0.2f;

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
		glVertex3f( v0.x(), v0.y(), v0.z() );
		glVertex3f( v1.x(), v1.y(), v1.z() );
		glVertex3f( v2.x(), v2.y(), v2.z() );
		glVertex3f( v3.x(), v3.y(), v3.z() );
		glEnd();

		glPopName();
		glPopName();
		glPopName();
		glPopName();
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
bool CItemRailPlatform::ItemSurfaceBetweenVoxels( const IntVector3D &ivPos1, const IntVector3D &ivPos2, float &flOffset, int fCollisionFlags ) const
{
	if ( m_ivVoxelPos != ivPos2 )
	{
		return false;
	}

	return ( ( fCollisionFlags & COLLIDE_SOLID ) != 0 && m_ivForward.z() == -1 );
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemRailPlatform::Export( ExportLimitData_t &limit, QString *pStrExport )
{
	IntVector3D ivRailAngles;
	IntVector3D ivAxis = GetExtendedAxis();
	if ( IntVector3D::dotProduct( ivAxis, IntVector3D( -1, -1, -1 ) ) > 0 )
	{
		ivAxis = -ivAxis;
	}
	VectorAngles( ivAxis, m_ivUp, ivRailAngles );

	IntVector3D ivMins;
	IntVector3D ivMaxs;
	GetMinsMaxs( ivMins, ivMaxs );

	IntVector3D ivDir = ivMaxs - ivMins;
	if ( ivDir.lengthSquared() != 0 )
	{
		ivDir.normalizeInPlace();
		IntVector3D ivTraverse( ivMins );
		while ( ivTraverse != ( ivMaxs + ivDir ) )
		{
			bool bSurroundedVoxel = true;
			for ( int i = 0; i < ORIENTATION_COUNT && bSurroundedVoxel; ++i )
			{
				if ( !g_TestChamber.IsSolid( ivTraverse + g_ivSurfaceNormals[i] ) && g_ivSurfaceNormals[i] != -m_ivForward )
				{
					bSurroundedVoxel = false;
				}
			}

			if ( ivTraverse == ivMins )
			{
				if ( IntVector3D::dotProduct( ivMaxs - ivMins, m_ivForward ) <= 0 && bSurroundedVoxel )
				{
					ExportRail( 0, QString( "" ), ivTraverse, m_ivAng, limit, pStrExport, false );
				}
				ExportRail( 1, QString( "" ), ivTraverse, ivRailAngles, limit, pStrExport, false );
			}
			else if ( ivTraverse == ivMaxs )
			{
				if ( IntVector3D::dotProduct( ivMins - ivMaxs, m_ivForward ) <= 0 && bSurroundedVoxel )
				{
					ExportRail( 0, QString( "" ), ivTraverse, m_ivAng, limit, pStrExport, false );
				}
				ExportRail( 3, QString( "" ), ivTraverse, ivRailAngles, limit, pStrExport, false );
			}
			else
			{
				ExportRail( 2, QString( "" ), ivTraverse, ivRailAngles, limit, pStrExport, false );
			}

			if ( ivTraverse == m_ivVoxelPos )
			{
				int nInstanceID = ( GetPropertyValue( ITEM_PROPERTY_RAIL_OSCILLATE ) == "1" ) ? 5 : 4;
				ExportRail( nInstanceID, QString( "raillift" ), m_ivVoxelPos, m_ivAng, limit, pStrExport, true );
			}

			ivTraverse += ivDir;
		}
	}
	else
	{
		int nInstanceID = ( GetPropertyValue( ITEM_PROPERTY_RAIL_OSCILLATE ) == "1" ) ? 5 : 4;
		ExportRail( nInstanceID, QString( "raillift" ), m_ivVoxelPos, m_ivAng, limit, pStrExport, false );
		ExportRail( 6, QString( "" ), m_ivVoxelPos, m_ivAng, limit, pStrExport, false );
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemRailPlatform::ExportRail( int nInstanceID, const QString &strTargetName, const IntVector3D &ivPos, const IntVector3D &ivAngles, ExportLimitData_t &limit, QString *pStrExport, bool bShouldExportProperties ) const
{
	VMFEntityInstanceHeader( this, nInstanceID, strTargetName, GetID(), limit, pStrExport );
	if ( pStrExport != NULL )
	{
		QVector3D vecPos = ivPos.ToQVector3D() * 128.0f + m_pItemData->m_ivExportOffset.ToQVector3D();
		*pStrExport += VMFQVector3D( QString( "origin" ), vecPos, 1 );
		*pStrExport += VMFIntVector3D( QString( "angles" ), ivAngles, 1 );
		if ( bShouldExportProperties )
		{
			*pStrExport += VMFEntityProperties( this );
		}
		*pStrExport += VMFEntityFooter();
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemRailPlatform::OnPreExport( void )
{
	UpdateExtentDistances( m_nOffsets, m_ivVoxelPos );

	IntVector3D ivMins;
	IntVector3D ivMaxs;
	GetMinsMaxs( ivMins, ivMaxs );

	IntVector3D ivDir = ivMaxs - ivMins;
	if ( ivDir.lengthSquared() != 0 )
	{
		ivDir.normalizeInPlace();
		IntVector3D ivTraverse( ivMins );
		int nPlatDist = 0;
		int nTotalDist = 0;

		while ( ivTraverse != ( ivMaxs + ivDir ) )
		{
			if ( m_ivVoxelPos == ivTraverse )
			{
				nPlatDist = nTotalDist;
			}
			++nTotalDist;
			ivTraverse += ivDir;
		}

		float flStartDist = (float)nPlatDist / (float)( nTotalDist - 1 );
		bool bTravelOppositeDirection = false;
		if ( flStartDist >= 0.5f )
		{
			bTravelOppositeDirection = true;
			flStartDist = 1.0f - flStartDist;
		}

		SetPropertyValue( ITEM_PROPERTY_RAIL_STARTING_POSITION, QString::number( flStartDist ), true );
		SetPropertyValue( ITEM_PROPERTY_RAIL_TRAVEL_DISTANCE, QString::number( (float)( nTotalDist - 1 ) * 128.0f ), true );

		IntVector3D ivTravelDir = bTravelOppositeDirection ? ( ivMins - ivMaxs ) : ( ivMaxs - ivMins );
		ivTravelDir.normalizeInPlace();

		int nForwardDot = IntVector3D::dotProduct( m_ivForward, ivTravelDir );
		int nRightDot = IntVector3D::dotProduct( GetRight(), ivTravelDir );
		if ( nForwardDot == 1 )
		{
			SetPropertyValue( ITEM_PROPERTY_RAIL_TRAVEL_DIRECTION, QString( "0 0 0" ), true );
		}
		else if ( nForwardDot == -1 )
		{
			SetPropertyValue( ITEM_PROPERTY_RAIL_TRAVEL_DIRECTION, QString( "0 180 0" ), true );
		}
		else if ( nRightDot == 1 )
		{
			SetPropertyValue( ITEM_PROPERTY_RAIL_TRAVEL_DIRECTION, QString( "0 270 0" ), true );
		}
		else
		{
			SetPropertyValue( ITEM_PROPERTY_RAIL_TRAVEL_DIRECTION, QString( "0 90 0" ), true );
		}
	}
}
