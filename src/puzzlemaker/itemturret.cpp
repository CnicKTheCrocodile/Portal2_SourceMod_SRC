//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Turret editor item
//
//==========================================================================//

#include "puzzlemaker_pch.h"
#include "itemturret.h"
#include "viewport.h"
#include "render_utils.h"

//-----------------------------------------------------------------------------
// Purpose: Constructor
//-----------------------------------------------------------------------------
CItemTurret::CItemTurret( void )
{
}

//-----------------------------------------------------------------------------
// Purpose: Destructor
//-----------------------------------------------------------------------------
CItemTurret::~CItemTurret( void )
{
}

//-----------------------------------------------------------------------------
// Purpose: Render the turret's translucent sight cone and boundary beams
//-----------------------------------------------------------------------------
void CItemTurret::RenderTranslucent( void )
{
	CQP2EditorViewport *pViewport = GetViewport();
	if ( !pViewport->IsGeometryEnabled( GEOMETRY_DECORATOR ) )
	{
		return;
	}

	bool bThisTurretIsTheOnlyItemSelected = false;
	bool bIsInSelection = ( m_selectState != SELECT_STATE_UNSELECTED );
	bool bAnyTurretSelected = false;

	CEditorItemBase *item = g_ItemManager.GetSelectedItem();
	if ( item != NULL )
	{
		if ( item == this )
		{
			bThisTurretIsTheOnlyItemSelected = true;
		}
		else
		{
			bAnyTurretSelected = ( item->m_pItemData->m_strType == m_pItemData->m_strType );
		}
	}

	if ( !bThisTurretIsTheOnlyItemSelected && !bAnyTurretSelected && !bIsInSelection )
	{
		return;
	}

	float fLineWidth = 1.0f;
	int ibeamalpha = 130;
	int idangerzonealphastart = 30;
	int idangerzonealphaend = 10;

	if ( bThisTurretIsTheOnlyItemSelected )
	{
		fLineWidth = 2.0f;
		idangerzonealphastart = 95;
		idangerzonealphaend = 30;
	}
	else if ( bAnyTurretSelected )
	{
		fLineWidth = 1.5f;
		ibeamalpha = 100;
	}
	else if ( bIsInSelection )
	{
		return;
	}

	QColor colorBeam( 255, 24, 24, ibeamalpha );
	QColor colorDangerStart( 255, 54, 44, idangerzonealphastart );
	QColor colorDangerEnd( 215, 54, 44, idangerzonealphaend );

	QVector3D vStartPos;
	QVector3D vEndPos;
	QVector3D v0;
	QVector3D v1;
	QVector3D v2;
	QVector3D v3;

	glDepthMask( false );

	SweepLine( -60, 7, v0, v1 );
	glBegin( GL_QUADS, 48 );
	for ( int beamAngle = -55; beamAngle <= 60; beamAngle += 5 )
	{
		SweepLine( beamAngle, 7, v3, v2 );

		qglColor( colorDangerStart );
		qglVertex( v3 );
		qglVertex( v0 );
		qglColor( colorDangerEnd );
		qglVertex( v1 );
		qglVertex( v2 );

		qglColor( colorDangerStart );
		qglVertex( v0 );
		qglVertex( v3 );
		qglColor( colorDangerEnd );
		qglVertex( v2 );
		qglVertex( v1 );

		v0 = v3;
		v1 = v2;
	}
	glEnd();

	for ( int beamAngle = -60; beamAngle <= 60; beamAngle += 120 )
	{
		SweepLine( beamAngle, 7, vStartPos, vEndPos );

		glBeginLines( 1, (int)fLineWidth );
		DrawLine( vStartPos, vEndPos, colorBeam );
		glEnd();
	}

	glDepthMask( true );
}

//-----------------------------------------------------------------------------
// Purpose: Compute a sight ray at the given angle offset and range
//-----------------------------------------------------------------------------
void CItemTurret::SweepLine( int angle, int range, QVector3D &start, QVector3D &end )
{
	QMatrix4x4 mtxAxisAngle;
	mtxAxisAngle.rotate( (float)angle + GetFacingOffset().y(), QVector3D( 0.0f, 0.0f, 1.0f ) );

	QVector3D vBeam = mtxAxisAngle * QVector3D( (float)-range, 0.0f, 0.0f );
	QVector3D vStartOffset = vBeam * 0.128f;

	start = GetPos() + QVector3D( 0.5f, 0.5f, 0.1825f ) + vStartOffset;
	end = GetPos() + QVector3D( 0.5f, 0.5f, 0.1825f ) + vBeam;
}
