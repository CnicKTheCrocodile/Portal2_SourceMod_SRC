//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Excursion Funnel (tractor beam) editor item
//
//==========================================================================//

#include "puzzlemaker_pch.h"
#include "itemtbeam.h"
#include "datamodel.h"
#include "editoritemconnection.h"
#include "editoritemfactory.h"
#include "itemvmfexport.h"
#include "render_utils.h"
#include "utils.h"
#include "viewport.h"

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
CItemTBeam::CItemTBeam( void )
{
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
CItemTBeam::~CItemTBeam( void )
{
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
void CItemTBeam::RenderTranslucent( void )
{
	CQP2EditorViewport *pViewport = GetViewport();
	if ( !pViewport->IsGeometryEnabled( GEOMETRY_DECORATOR ) )
		return;

	QColor renderColor = GetRenderColor();
	QColor colorBeamInt( 255, 255, 255, 255 );

	bool bEnabled = ( GetPropertyValue( ITEM_PROPERTY_START_ENABLED ) == "1" );
	bool bReversed = ( GetPropertyValue( ITEM_PROPERTY_START_REVERSED ) == "1" );

	float fMaxWidth = ( m_selectState == SELECT_STATE_UNSELECTED ) ? 5.0f : 7.0f;
	int ibeamalpha = ( m_selectState == SELECT_STATE_UNSELECTED ) ? 120 : 170;

	float fLineWidth;
	if ( bEnabled )
	{
		float magnification = pViewport->GetZoomRatio();
		fLineWidth = fMaxWidth - ( magnification * 3.0f );

		if ( bReversed )
		{
			colorBeamInt.setRgb( 255, 245, 205, ibeamalpha - 20 );
			renderColor.setRgb( 255, 123, 57, ibeamalpha );
		}
		else
		{
			colorBeamInt.setRgb( 206, 220, 242, ibeamalpha - 20 );
			renderColor.setRgb( 38, 131, 255, ibeamalpha );
		}
	}
	else
	{
		fLineWidth = 2.0f;
		if ( bReversed )
		{
			renderColor.setRgb( 194, 118, 80, 80 );
		}
		else
		{
			renderColor.setRgb( 61, 105, 171, 80 );
		}
	}

	IntVector3D ivOppositePos;
	g_TestChamber.PieceAcrossFrom( this, &ivOppositePos, COLLIDE_GLASS, false );

	QVector3D vBeamDirection = m_ivUp.ToQVector3D();
	float flDist = ( ivOppositePos.ToQVector3D() - GetPos() ).length();
	QVector3D vStartPos = AddCenterVoxelOffset( GetPos() ) - ( vBeamDirection * 0.115f );
	AddCenterVoxelOffset( ivOppositePos.ToQVector3D() );

	int segments = qRound( flDist ) * 6 + 3;

	QMatrix4x4 mtxAxisAngle;
	mtxAxisAngle.rotate( 120.0f, vBeamDirection );

	QMatrix4x4 mtxBeamAngle;
	mtxBeamAngle.rotate( 110.0f / 6.0f, vBeamDirection );

	for ( int beam = 0; beam < 3; ++beam )
	{
		QVector3D vArmA = m_ivForward.ToQVector3D() * 0.5f;
		if ( beam == 1 )
		{
			vArmA = mtxAxisAngle * vArmA;
		}
		else if ( beam == 2 )
		{
			vArmA = mtxAxisAngle * ( mtxAxisAngle * vArmA );
		}

		glBeginLines( segments, (int)fLineWidth );
		for ( int a = 0; a < segments; ++a )
		{
			QVector3D vArmB = vArmA;
			vArmA = mtxBeamAngle * vArmA;

			QVector3D vSegStart = vStartPos + ( vBeamDirection * ( 1.0f / 6.0f ) ) * (float)a + vArmB;
			QVector3D vSegEnd = vStartPos + ( vBeamDirection * ( 1.0f / 6.0f ) ) * (float)( a + 1 ) + vArmA;
			DrawLine( vSegStart, vSegEnd, renderColor );
		}
		glEnd();
	}

	if ( bEnabled )
	{
		QMatrix4x4 mtxInnerAxisAngle;
		mtxInnerAxisAngle.rotate( 120.0f, vBeamDirection );

		QMatrix4x4 mtxInnerBeamAngle;
		mtxInnerBeamAngle.rotate( 110.0f / 6.0f, vBeamDirection );

		for ( int beam = 0; beam < 3; ++beam )
		{
			QVector3D vArmA = m_ivForward.ToQVector3D() * 0.502f;
			if ( beam == 1 )
			{
				vArmA = mtxInnerAxisAngle * vArmA;
			}
			else if ( beam == 2 )
			{
				vArmA = mtxInnerAxisAngle * ( mtxInnerAxisAngle * vArmA );
			}

			glBeginLines( segments, 1 );
			for ( int a = 0; a < segments; ++a )
			{
				QVector3D vArmB = vArmA;
				vArmA = mtxInnerBeamAngle * vArmA;

				QVector3D vSegStart = vStartPos + ( vBeamDirection * ( 1.0f / 6.0f ) ) * (float)a + vArmB;
				QVector3D vSegEnd = vStartPos + ( vBeamDirection * ( 1.0f / 6.0f ) ) * (float)( a + 1 ) + vArmA;
				DrawLine( vSegStart, vSegEnd, colorBeamInt );
			}
			glEnd();
		}
	}
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
void CItemTBeam::AddInput( CEditorItemConnection *pInput, bool bDuringLoad )
{
	CEditorItemBase::AddInput( pInput, bDuringLoad );
	if ( !bDuringLoad &&
		 pInput->GetType() == CONNECTION_STANDARD &&
		 GetInputCountForType( CONNECTION_STANDARD ) == 1 )
	{
		g_ItemManager.SetItemProperty( this, ITEM_PROPERTY_START_ENABLED, QString( "0" ) );
	}
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
void CItemTBeam::RemoveInput( CEditorItemConnection *pInput )
{
	CEditorItemBase::RemoveInput( pInput );
	if ( pInput->GetType() == CONNECTION_STANDARD &&
		 GetInputCountForType( CONNECTION_STANDARD ) == 0 )
	{
		g_ItemManager.SetItemProperty( this, ITEM_PROPERTY_START_ENABLED, QString( "1" ) );
	}
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
void CItemTBeam::OnPreExport( void )
{
	if ( m_pItemData->m_Properties.contains( ITEM_PROPERTY_CONNECTION_COUNT_POLARITY ) )
	{
		SetPropertyValue( ITEM_PROPERTY_CONNECTION_COUNT_POLARITY, QString::number( GetInputCountForType( CONNECTION_TBEAM_POLARITY ) ) );
	}
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
void CItemTBeam::Export( ExportLimitData_t &limit, QString *pStrExport )
{
	CEditorItemBase::Export( limit, pStrExport );

	int nInstanceIndex = g_TestChamber.IsPortalableSide( GetVoxelPos(), NormalSurface( m_ivUp ) ) ? 1 : 2;
	VMFInstance( this, limit, pStrExport, nInstanceIndex );
}
