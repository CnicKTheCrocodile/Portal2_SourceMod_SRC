//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Batched geometry submission implementations
//
//==========================================================================//

#include "puzzlemaker_pch.h"
#include "render_batch.h"
#include "viewport.h"

//-----------------------------------------------------------------------------
// CBatchGeometryQuadPrivate
//-----------------------------------------------------------------------------
CBatchGeometryQuadPrivate::CBatchGeometryQuadPrivate( void )
{
	m_nVertsPerItem = 6;
}

void CBatchGeometryQuadPrivate::Submit( int nTextureIndex )
{
	GeometryList_t &geometryList = m_geometryListPerTexture[nTextureIndex];
	CQP2EditorViewport *pViewport = GetViewport();

	glBegin( GL_QUADS, geometryList.size() );
	for ( int i = 0; i < geometryList.size(); ++i )
	{
		for ( int j = 0; j < 4; ++j )
		{
			pViewport->qglColor( geometryList[i].m_colors[j] );
			qglVertex( geometryList[i].m_vPositions[j] );
		}
	}
	glEnd();

	geometryList.clear();
}

//-----------------------------------------------------------------------------
// CBatchGeometrySurfaceTexturePrivate
//-----------------------------------------------------------------------------
CBatchGeometrySurfaceTexturePrivate::CBatchGeometrySurfaceTexturePrivate( void )
{
	m_nVertsPerItem = 12;
	SetTextureCount( GetViewport()->GetTextureCount() );
}

void CBatchGeometrySurfaceTexturePrivate::Submit( int nTextureIndex )
{
	GeometryList_t &geometryList = m_geometryListPerTexture[nTextureIndex];
	CQP2EditorViewport *pViewport = GetViewport();

	glEnable( GL_TEXTURE_2D );
	glBindTexture( GL_TEXTURE_2D, nTextureIndex );

	const int nTriangles = geometryList.size() * 4;
	glBegin( GL_TRIANGLES, nTriangles );
	for ( int i = 0; i < geometryList.size(); ++i )
	{
		const Geometry_t &geo = geometryList[i];
		const QVector3D *corners = geo.m_vPositions;
		QVector3D vMidPoint = ( corners[0] + corners[2] ) * 0.5f;
		const QColor &average = geo.m_colors[4];

		// Triangle 0-1-center
		pViewport->qglColor( geo.m_colors[0] );
		glTexCoord2f( geo.m_UVs[0][0], geo.m_UVs[0][1] );
		qglVertex( corners[0] );

		pViewport->qglColor( geo.m_colors[1] );
		glTexCoord2f( geo.m_UVs[1][0], geo.m_UVs[1][1] );
		qglVertex( corners[1] );

		pViewport->qglColor( average );
		glTexCoord2f( 0.5f, 0.5f );
		qglVertex( vMidPoint );

		// Triangle 1-2-center
		pViewport->qglColor( geo.m_colors[1] );
		glTexCoord2f( geo.m_UVs[1][0], geo.m_UVs[1][1] );
		qglVertex( corners[1] );

		pViewport->qglColor( geo.m_colors[2] );
		glTexCoord2f( geo.m_UVs[2][0], geo.m_UVs[2][1] );
		qglVertex( corners[2] );

		pViewport->qglColor( average );
		glTexCoord2f( 0.5f, 0.5f );
		qglVertex( vMidPoint );

		// Triangle 2-3-center
		pViewport->qglColor( geo.m_colors[2] );
		glTexCoord2f( geo.m_UVs[2][0], geo.m_UVs[2][1] );
		qglVertex( corners[2] );

		pViewport->qglColor( geo.m_colors[3] );
		glTexCoord2f( geo.m_UVs[3][0], geo.m_UVs[3][1] );
		qglVertex( corners[3] );

		pViewport->qglColor( average );
		glTexCoord2f( 0.5f, 0.5f );
		qglVertex( vMidPoint );

		// Triangle 3-0-center
		pViewport->qglColor( geo.m_colors[3] );
		glTexCoord2f( geo.m_UVs[3][0], geo.m_UVs[3][1] );
		qglVertex( corners[3] );

		pViewport->qglColor( geo.m_colors[0] );
		glTexCoord2f( geo.m_UVs[0][0], geo.m_UVs[0][1] );
		qglVertex( corners[0] );

		pViewport->qglColor( average );
		glTexCoord2f( 0.5f, 0.5f );
		qglVertex( vMidPoint );
	}
	glEnd();
	glDisable( GL_TEXTURE_2D );

	geometryList.clear();
}

//-----------------------------------------------------------------------------
// CBatchGeometryTrianglePrivate
//-----------------------------------------------------------------------------
CBatchGeometryTrianglePrivate::CBatchGeometryTrianglePrivate( void )
{
	m_nVertsPerItem = 3;
}

void CBatchGeometryTrianglePrivate::Submit( int nTextureIndex )
{
	GeometryList_t &geometryList = m_geometryListPerTexture[nTextureIndex];
	CQP2EditorViewport *pViewport = GetViewport();

	glBegin( GL_TRIANGLES, geometryList.size() );
	for ( int i = 0; i < geometryList.size(); ++i )
	{
		for ( int j = 0; j < 3; ++j )
		{
			pViewport->qglColor( geometryList[i].m_colors[j] );
			qglVertex( geometryList[i].m_vPositions[j] );
		}
	}
	glEnd();

	geometryList.clear();
}
