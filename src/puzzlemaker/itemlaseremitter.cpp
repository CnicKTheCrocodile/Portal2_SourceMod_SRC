//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Thermal Discouragement Beam (laser emitter) editor item
//
//==========================================================================//

#include "puzzlemaker_pch.h"
#include "itemlaseremitter.h"
#include "datamodel.h"
#include "viewport.h"
#include "render_utils.h"

//-----------------------------------------------------------------------------
// Purpose: Constructor
//-----------------------------------------------------------------------------
CItemLaserEmitter::CItemLaserEmitter( void )
{
	m_nConfig = 11;
}

//-----------------------------------------------------------------------------
// Purpose: Destructor
//-----------------------------------------------------------------------------
CItemLaserEmitter::~CItemLaserEmitter( void )
{
}

//-----------------------------------------------------------------------------
// Purpose: Render the laser beam preview line and endpoint impact cross
//-----------------------------------------------------------------------------
void CItemLaserEmitter::RenderTranslucent( void )
{
	CQP2EditorViewport *pViewport = GetViewport();
	if ( !pViewport->IsGeometryEnabled( GEOMETRY_DECORATOR ) )
	{
		return;
	}

	float flSelectScale = 1.0f;
	bool bEnabled = true;

	if ( GetPropertyValue( ITEM_PROPERTY_START_ENABLED ) == "0" )
	{
		bEnabled = false;
	}

	if ( GetSelectState() == SELECT_STATE_UNSELECTED )
	{
		flSelectScale = 0.5f;
	}

	QVector3D vStartOffset = m_ivUp.ToQVector3D() * -0.5f;
	QVector3D vEndOffset = m_ivUp.ToQVector3D() * 0.5f;

	if ( m_pItemData->m_strType == "ITEM_LASER_EMITTER_OFFSET" )
	{
		vStartOffset -= m_ivForward.ToQVector3D() * 0.25f;
		vEndOffset -= m_ivForward.ToQVector3D() * 0.25f;
	}

	QVector3D vCenter( 0.5f, 0.5f, 0.5f );
	QVector3D vStartPos = GetPos() + vCenter + vStartOffset;

	IntVector3D ivOppositePos;
	g_TestChamber.PieceAcrossFrom( this, &ivOppositePos, COLLIDE_NOTHING, false );
	QVector3D vEndPos = ivOppositePos.ToQVector3D() + vCenter + vEndOffset;

	glDepthMask( false );
	glPushMatrix();

	for ( int pass = 0; pass < 2; ++pass )
	{
		QColor renderColor = ( pass == 0 )
			? QColor( 255, 173, 163, (int)( flSelectScale * 145.0f ) )
			: QColor( 206, 42, 42, (int)( flSelectScale * 205.0f ) );

		int nLineWidth = (int)( ( pass == 0 ? 5 : 2 ) * flSelectScale );

		if ( bEnabled )
		{
			glBeginLines( 1, nLineWidth );
			DrawLine( vStartPos, vEndPos, renderColor );
			glEnd();
		}
		else
		{
			DrawDottedLine_NumSegments( vStartPos, vEndPos, renderColor, nLineWidth, qRound( ( vEndPos - vStartPos ).length() * 5.0f ) );
		}
	}

	glBeginLines( 2, 5 );
	QColor impactColor( 255, 69, 39, (int)( flSelectScale * 255.0f ) );
	DrawLine( vEndPos + QVector3D( -0.02f, -0.02f, -0.02f ), vEndPos + QVector3D( 0.02f, 0.02f, 0.02f ), impactColor );
	DrawLine( vEndPos + QVector3D( -0.02f, 0.02f, 0.02f ), vEndPos + QVector3D( 0.02f, -0.02f, -0.02f ), impactColor );
	glEnd();

	glDepthMask( true );
	glPopMatrix();
}

//-----------------------------------------------------------------------------
// Purpose: Disable start-enabled when the first input connection is added
//-----------------------------------------------------------------------------
void CItemLaserEmitter::AddInput( CEditorItemConnection *pInput, bool bDuringLoad )
{
	CEditorItemBase::AddInput( pInput, bDuringLoad );
	if ( !bDuringLoad && GetInputCount() == 1 )
	{
		g_ItemManager.SetItemProperty( this, ITEM_PROPERTY_START_ENABLED, QString( "0" ) );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Re-enable start-enabled when the last input connection is removed
//-----------------------------------------------------------------------------
void CItemLaserEmitter::RemoveInput( CEditorItemConnection *pInput )
{
	CEditorItemBase::RemoveInput( pInput );
	if ( GetInputCount() == 0 )
	{
		g_ItemManager.SetItemProperty( this, ITEM_PROPERTY_START_ENABLED, QString( "1" ) );
	}
}
